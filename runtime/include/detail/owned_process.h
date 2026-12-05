#pragma once

// Synchronous build/process ownership. Signal handlers only set a flag; the
// waiting thread terminates its own process tree and unwinds normal RAII state.
#include <algorithm>
#include <atomic>
#include <array>
#include <chrono>
#include <cerrno>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef CopyFile
#undef MoveFile
#undef SetCurrentDirectory
#undef interface
#undef Yield
#else
#include <csignal>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace wio::process_control
{
    namespace detail
    {
        inline std::mutex signalMutex;
        inline unsigned signalUsers = 0;
#if defined(_WIN32)
        inline volatile LONG interrupted = 0;

        inline BOOL WINAPI interruptHandler(DWORD event)
        {
            if (event != CTRL_C_EVENT && event != CTRL_BREAK_EVENT)
                return FALSE;
            InterlockedExchange(&interrupted, 1);
            return TRUE;
        }
#else
        static_assert(std::atomic<bool>::is_always_lock_free);
        inline std::atomic<bool> interrupted{false};
        inline struct sigaction previousInt{}, previousTerm{};

        inline void interruptHandler(int)
        {
            interrupted.store(true, std::memory_order_relaxed);
        }
#endif
    } // namespace detail

    inline bool cancelled() noexcept
    {
#if defined(_WIN32)
        return InterlockedCompareExchange(&detail::interrupted, 0, 0) != 0;
#else
        return detail::interrupted.load(std::memory_order_relaxed);
#endif
    }

    class CancellationScope final
    {
    public:
        CancellationScope()
        {
            std::lock_guard lock(detail::signalMutex);
            if (detail::signalUsers++ != 0)
                return;
            detail::interrupted = 0;
#if defined(_WIN32)
            SetConsoleCtrlHandler(detail::interruptHandler, TRUE);
#else
            struct sigaction action{};
            action.sa_handler = detail::interruptHandler;
            sigemptyset(&action.sa_mask);
            sigaction(SIGINT, &action, &detail::previousInt);
            sigaction(SIGTERM, &action, &detail::previousTerm);
#endif
        }

        ~CancellationScope()
        {
            std::lock_guard lock(detail::signalMutex);
            if (--detail::signalUsers != 0)
                return;
#if defined(_WIN32)
            SetConsoleCtrlHandler(detail::interruptHandler, FALSE);
#else
            sigaction(SIGINT, &detail::previousInt, nullptr);
            sigaction(SIGTERM, &detail::previousTerm, nullptr);
#endif
        }

        CancellationScope(const CancellationScope&) = delete;
        CancellationScope& operator=(const CancellationScope&) = delete;
    };

    struct Result
    {
        bool launched = false;
        int exitCode = -1;
        int nativeError = 0;
        std::string output;
    };

    inline void* beginSession()
    {
        return new CancellationScope;
    }

    inline void endSession(void* handle)
    {
        delete static_cast<CancellationScope*>(handle);
    }

#if defined(_WIN32)
    inline Result runWindows(const std::wstring& application, const std::wstring& command,
                             const std::wstring& directory, bool capture, bool ownDescendants = false)
    {
        CancellationScope cancellation;
        Result result;
        if (cancelled())
        {
            result.launched = true;
            result.exitCode = 130;
            return result;
        }
        HANDLE job = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!job || !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
        {
            result.nativeError = static_cast<int>(GetLastError());
            if (job)
                CloseHandle(job);
            return result;
        }
        SECURITY_ATTRIBUTES attributes{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        HANDLE reader = nullptr, writer = nullptr;
        if (capture &&
            (!CreatePipe(&reader, &writer, &attributes, 0) || !SetHandleInformation(reader, HANDLE_FLAG_INHERIT, 0)))
        {
            result.nativeError = static_cast<int>(GetLastError());
            if (reader)
                CloseHandle(reader);
            if (writer)
                CloseHandle(writer);
            CloseHandle(job);
            return result;
        }
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        startup.hStdOutput = capture ? writer : GetStdHandle(STD_OUTPUT_HANDLE);
        startup.hStdError = capture ? writer : GetStdHandle(STD_ERROR_HANDLE);
        std::vector<wchar_t> line(command.begin(), command.end());
        line.push_back(L'\0');
        PROCESS_INFORMATION child{};
        const DWORD flags = CREATE_SUSPENDED | CREATE_NEW_PROCESS_GROUP | (capture ? CREATE_NO_WINDOW : 0);
        const bool created =
            CreateProcessW(application.empty() ? nullptr : application.c_str(), line.data(), nullptr, nullptr, TRUE,
                           flags, nullptr, directory.empty() ? nullptr : directory.c_str(), &startup, &child);
        const auto launchError = created ? ERROR_SUCCESS : GetLastError();
        if (writer)
            CloseHandle(writer);
        if (!created)
        {
            result.nativeError = static_cast<int>(launchError);
            if (reader)
                CloseHandle(reader);
            CloseHandle(job);
            return result;
        }
        if (!AssignProcessToJobObject(job, child.hProcess) || ResumeThread(child.hThread) == DWORD(-1))
        {
            result.nativeError = static_cast<int>(GetLastError());
            TerminateProcess(child.hProcess, 1);
            WaitForSingleObject(child.hProcess, INFINITE);
        }
        else
        {
            result.launched = true;
            bool stopping = false;
            auto deadline = std::chrono::steady_clock::time_point::max();
            std::array<char, 16384> buffer{};
            for (;;)
            {
                // Bounded nonblocking drains keep cancellation responsive even
                // while a noisy compiler continuously fills the output pipe.
                for (unsigned chunk = 0; reader && chunk < 16; ++chunk)
                {
                    DWORD available = 0, count = 0;
                    if (!PeekNamedPipe(reader, nullptr, 0, nullptr, &available, nullptr) || available == 0)
                        break;
                    if (!ReadFile(reader, buffer.data(), (std::min)(available, DWORD(buffer.size())), &count, nullptr))
                        break;
                    result.output.append(buffer.data(), count);
                }
                if (cancelled() && !stopping)
                {
                    stopping = true;
                    // Cooperative Wio children unwind first; foreign tools are
                    // bounded by the job fallback. No process-name-wide kill.
                    GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, child.dwProcessId);
                    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
                }
                if (stopping && std::chrono::steady_clock::now() >= deadline)
                    TerminateJobObject(job, 130);
                const auto waited = WaitForSingleObject(child.hProcess, 1);
                if (waited == WAIT_FAILED)
                {
                    result.nativeError = static_cast<int>(GetLastError());
                    result.exitCode = 1;
                    TerminateJobObject(job, 1);
                    break;
                }
                if (waited == WAIT_OBJECT_0)
                {
                    DWORD code = 1;
                    if (!GetExitCodeProcess(child.hProcess, &code))
                        result.nativeError = static_cast<int>(GetLastError());
                    result.exitCode = stopping ? 130 : static_cast<int>(code);
                    if (stopping || ownDescendants)
                        TerminateJobObject(job, static_cast<UINT>(result.exitCode));
                    else
                    {
                        // Ordinary Run may deliberately launch a detached
                        // application. Own cancellation, not successful handoff.
                        limits.BasicLimitInformation.LimitFlags = 0;
                        if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
                            result.nativeError = static_cast<int>(GetLastError());
                    }
                    while (reader)
                    {
                        DWORD available = 0, count = 0;
                        if (!PeekNamedPipe(reader, nullptr, 0, nullptr, &available, nullptr) || available == 0 ||
                            !ReadFile(reader, buffer.data(), (std::min)(available, DWORD(buffer.size())), &count,
                                      nullptr))
                            break;
                        result.output.append(buffer.data(), count);
                    }
                    break;
                }
            }
        }
        if (reader)
            CloseHandle(reader);
        CloseHandle(child.hThread);
        CloseHandle(child.hProcess);
        CloseHandle(job);
        return result;
    }
#else
    inline Result runPosix(const std::string& program, const std::vector<std::string>& arguments,
                           const std::string& directory, bool capture, bool ownDescendants = false)
    {
        CancellationScope cancellation;
        Result result;
        if (cancelled())
        {
            result.launched = true;
            result.exitCode = 130;
            return result;
        }
        int descriptors[2] = {-1, -1};
        if (capture && pipe(descriptors) != 0)
        {
            result.nativeError = errno;
            return result;
        }
        std::vector<char*> argv;
        argv.push_back(const_cast<char*>(program.c_str()));
        for (const auto& argument : arguments)
            argv.push_back(const_cast<char*>(argument.c_str()));
        argv.push_back(nullptr);
        const auto parentGroup = getpgrp();
        const auto foreground = isatty(STDIN_FILENO) ? tcgetpgrp(STDIN_FILENO) : pid_t(-1);
        const pid_t child = fork();
        if (child == 0)
        {
            setpgid(0, 0);
            if (foreground == parentGroup)
            {
                signal(SIGTTOU, SIG_IGN);
                tcsetpgrp(STDIN_FILENO, getpgrp());
                signal(SIGTTOU, SIG_DFL);
            }
            signal(SIGINT, SIG_DFL);
            signal(SIGTERM, SIG_DFL);
            if (capture)
            {
                close(descriptors[0]);
                if (dup2(descriptors[1], STDOUT_FILENO) < 0 || dup2(descriptors[1], STDERR_FILENO) < 0)
                    _exit(126);
                close(descriptors[1]);
            }
            if (!directory.empty() && chdir(directory.c_str()) != 0)
                _exit(126);
            execvp(program.c_str(), argv.data());
            _exit(127);
        }
        if (capture)
            close(descriptors[1]);
        if (child < 0)
        {
            result.nativeError = errno;
            if (capture)
                close(descriptors[0]);
            return result;
        }
        result.launched = true;
        setpgid(child, child);
        // A synchronously run interactive program must retain access to the
        // foreground terminal even though it has its own cancellation group.
        const auto foregroundGroup = [&](pid_t group)
        {
            struct sigaction ignore{}, previous{};
            ignore.sa_handler = SIG_IGN;
            sigemptyset(&ignore.sa_mask);
            sigaction(SIGTTOU, &ignore, &previous);
            tcsetpgrp(STDIN_FILENO, group);
            sigaction(SIGTTOU, &previous, nullptr);
        };
        if (foreground == getpgrp())
            foregroundGroup(child);
        if (capture)
        {
            const auto flags = fcntl(descriptors[0], F_GETFL);
            if (flags < 0 || fcntl(descriptors[0], F_SETFL, flags | O_NONBLOCK) < 0)
            {
                result.nativeError = errno;
                result.exitCode = 1;
                kill(-child, SIGKILL);
                while (waitpid(child, nullptr, 0) < 0 && errno == EINTR)
                {
                }
                close(descriptors[0]);
                if (foreground == getpgrp())
                    foregroundGroup(foreground);
                return result;
            }
        }
        bool stopping = false;
        auto deadline = std::chrono::steady_clock::time_point::max();
        std::array<char, 16384> buffer{};
        for (;;)
        {
            for (unsigned chunk = 0; capture && chunk < 16; ++chunk)
            {
                const auto count = read(descriptors[0], buffer.data(), buffer.size());
                if (count <= 0)
                    break;
                result.output.append(buffer.data(), static_cast<std::size_t>(count));
            }
            if (cancelled() && !stopping)
            {
                stopping = true;
                kill(-child, SIGTERM);
                deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
            }
            if (stopping && std::chrono::steady_clock::now() >= deadline)
                kill(-child, SIGKILL);
            int status = 0;
            const auto waited = waitpid(child, &status, WNOHANG);
            if (waited == child || (waited < 0 && errno != EINTR))
            {
                if (waited < 0)
                    result.nativeError = errno;
                result.exitCode = stopping            ? 130
                                  : waited < 0        ? 1
                                  : WIFEXITED(status) ? WEXITSTATUS(status)
                                                      : 128 + WTERMSIG(status);
                if (stopping || ownDescendants)
                    kill(-child, SIGKILL);
                while (capture)
                {
                    const auto count = read(descriptors[0], buffer.data(), buffer.size());
                    if (count <= 0)
                        break;
                    result.output.append(buffer.data(), static_cast<std::size_t>(count));
                }
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if (capture)
            close(descriptors[0]);
        if (foreground == getpgrp())
            foregroundGroup(foreground);
        return result;
    }
#endif
} // namespace wio::process_control
