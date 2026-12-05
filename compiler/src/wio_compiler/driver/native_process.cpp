#include "native_support.h"
#include "wio/common/filesystem/filesystem.h"
#include "wio/common/logger.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <optional>
#include <regex>
#include <stdexcept>
#include <system_error>
#include <thread>
#if defined(_WIN32)
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace wio::driver::detail
{
    std::filesystem::path makeBackendStagingPath(const std::filesystem::path& outputPath)
    {
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        std::filesystem::path stagingPath = outputPath;
        stagingPath += ".wio-link-" + std::to_string(nonce) + ".tmp";
        return stagingPath.make_preferred();
    }

    bool replaceBackendOutputWithRetry(const std::filesystem::path& stagingPath,
                                       const std::filesystem::path& outputPath, std::string& errorMessage)
    {
        constexpr int attemptCount = 40;
        constexpr auto retryDelay = std::chrono::milliseconds(25);

        for (int attempt = 0; attempt < attemptCount; ++attempt)
        {
#if defined(_WIN32)
            if (MoveFileExW(stagingPath.c_str(), outputPath.c_str(),
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            {
                return true;
            }
            errorMessage = std::system_category().message(static_cast<int>(GetLastError()));
#else
            std::error_code renameError;
            std::filesystem::rename(stagingPath, outputPath, renameError);
            if (!renameError)
                return true;
            errorMessage = renameError.message();
#endif

            if (attempt + 1 < attemptCount)
                std::this_thread::sleep_for(retryDelay);
        }

        return false;
    }

    std::string normalizeLowercase(std::string value)
    {
        std::ranges::transform(value, value.begin(),
                               [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        return value;
    }

    bool isSourceFilePath(std::string_view value)
    {
        return value.ends_with(".c") || value.ends_with(".cc") || value.ends_with(".cpp") || value.ends_with(".cxx");
    }

    std::string buildTargetToString(BuildTarget target)
    {
        switch (target)
        {
        case BuildTarget::Executable:
            return "exe";
        case BuildTarget::StaticLibrary:
            return "static";
        case BuildTarget::SharedLibrary:
            return "shared";
        }

        return "unknown";
    }

    bool backendCompilerLooksGnuLike(std::string_view compilerText)
    {
        const std::string lower = normalizeLowercase(std::string(compilerText));
        return lower.find("g++") != std::string::npos || lower.find("gcc") != std::string::npos ||
               lower.find("mingw") != std::string::npos;
    }

    std::string quotePath(const std::filesystem::path& path)
    {
        return "\"" + filesystem::toUtf8(path) + "\"";
    }

    std::string pathToDisplayString(const std::filesystem::path& path)
    {
        if (path.empty())
            return "<not-found>";

        return filesystem::toGenericUtf8(path);
    }

    std::string quoteCommand(const std::string& value)
    {
        if (value.find_first_of(" \t") == std::string::npos)
            return value;

        return "\"" + value + "\"";
    }

#if defined(_WIN32)
    std::wstring widenUtf8(const std::string& value)
    {
        if (value.empty())
            return {};
        const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                                             static_cast<int>(value.size()), nullptr, 0);
        if (size <= 0)
            throw std::runtime_error("Compiler process command contains invalid UTF-8");
        std::wstring result(size, L'\0');
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
                                result.data(), size) != size)
            throw std::runtime_error("Compiler process command UTF-8 conversion failed");
        return result;
    }

    std::string quoteRunArgument(const std::string& value)
    {
        if (value.empty())
            return "\"\"";

        bool needsQuotes = false;
        for (const char ch : value)
        {
            if (std::isspace(static_cast<unsigned char>(ch)) != 0 || ch == '"')
            {
                needsQuotes = true;
                break;
            }
        }

        if (!needsQuotes)
            return value;

        std::string result;
        result.reserve(value.size() + 2);
        result.push_back('"');

        size_t backslashCount = 0;
        for (const char ch : value)
        {
            if (ch == '\\')
            {
                ++backslashCount;
                continue;
            }

            if (ch == '"')
            {
                result.append((backslashCount * 2) + 1, '\\');
                result.push_back('"');
                backslashCount = 0;
                continue;
            }

            result.append(backslashCount, '\\');
            backslashCount = 0;
            result.push_back(ch);
        }

        result.append(backslashCount * 2, '\\');
        result.push_back('"');
        return result;
    }
#endif

    int runExecutable(const std::filesystem::path& executablePath, const std::vector<std::string>& arguments)
    {
#if defined(_WIN32)
        std::string commandLineText = quoteRunArgument(filesystem::toUtf8(executablePath));
        for (const auto& argument : arguments)
        {
            commandLineText.push_back(' ');
            commandLineText += quoteRunArgument(argument);
        }

        const auto wideCommand = widenUtf8(commandLineText);
        std::vector<wchar_t> commandLine(wideCommand.begin(), wideCommand.end());
        commandLine.push_back(L'\0');

        STARTUPINFOW startupInfo{};
        startupInfo.cb = sizeof(startupInfo);
        PROCESS_INFORMATION processInfo{};
        const BOOL created = CreateProcessW(executablePath.c_str(), commandLine.data(), nullptr, nullptr, TRUE, 0,
                                            nullptr, nullptr, &startupInfo, &processInfo);

        if (created == FALSE)
        {
            WIO_LOG_ERROR("Could not launch generated executable '{}'. Windows error: {}",
                          filesystem::toUtf8(executablePath), static_cast<unsigned long>(GetLastError()));
            return EXIT_FAILURE;
        }

        WaitForSingleObject(processInfo.hProcess, INFINITE);
        DWORD exitCode = EXIT_FAILURE;
        GetExitCodeProcess(processInfo.hProcess, &exitCode);

        CloseHandle(processInfo.hThread);
        CloseHandle(processInfo.hProcess);
        return static_cast<int>(exitCode);
#else
        const pid_t processId = fork();
        if (processId < 0)
        {
            WIO_LOG_ERROR("Could not fork generated executable '{}': {}", filesystem::toUtf8(executablePath),
                          std::strerror(errno));
            return EXIT_FAILURE;
        }

        if (processId == 0)
        {
            const std::string executable = filesystem::toUtf8(executablePath);
            std::vector<std::string> ownedArguments;
            ownedArguments.reserve(arguments.size() + 1);
            ownedArguments.push_back(executable);
            ownedArguments.insert(ownedArguments.end(), arguments.begin(), arguments.end());

            std::vector<char*> argvView;
            argvView.reserve(ownedArguments.size() + 1);
            for (std::string& argument : ownedArguments)
                argvView.push_back(argument.data());
            argvView.push_back(nullptr);

            execv(executable.c_str(), argvView.data());
            std::fprintf(stderr, "Could not launch generated executable '%s': %s\n", executable.c_str(),
                         std::strerror(errno));
            _exit(errno == ENOENT ? 127 : 126);
        }

        int status = 0;
        while (waitpid(processId, &status, 0) < 0)
        {
            if (errno == EINTR)
                continue;

            WIO_LOG_ERROR("Could not wait for generated executable '{}': {}", filesystem::toUtf8(executablePath),
                          std::strerror(errno));
            return EXIT_FAILURE;
        }

        if (WIFEXITED(status))
            return WEXITSTATUS(status);
        if (WIFSIGNALED(status))
            return 128 + WTERMSIG(status);
        return EXIT_FAILURE;
#endif
    }

    bool isLibraryFilePath(std::string_view libraryValue)
    {
        return libraryValue.find('\\') != std::string_view::npos || libraryValue.find('/') != std::string_view::npos ||
               libraryValue.ends_with(".lib") || libraryValue.ends_with(".a") || libraryValue.ends_with(".so") ||
               libraryValue.ends_with(".dll") || libraryValue.ends_with(".dylib") || libraryValue.ends_with(".o") ||
               libraryValue.ends_with(".obj");
    }

    std::filesystem::path normalizeLinkerPath(const std::filesystem::path& path)
    {
        const auto absolute = std::filesystem::absolute(path).make_preferred();
#ifdef _WIN32
        // Some GNU linkers still consume ANSI argv even when the C++
        // compiler accepts Unicode. A cwd-relative spelling removes the
        // project prefix without relocating inputs or changing search order.
        const auto relative = absolute.lexically_relative(std::filesystem::current_path());
        if (!relative.empty())
            return relative;
#endif
        return absolute;
    }

    std::vector<std::string> normalizeDirectoryArguments(const std::vector<std::string>& rawValues, bool linker)
    {
        std::vector<std::string> normalizedValues;
        normalizedValues.reserve(rawValues.size());

        for (const auto& rawValue : rawValues)
        {
            if (rawValue.empty())
                continue;

            const auto path = filesystem::fromUtf8(rawValue);
            normalizedValues.push_back(filesystem::toUtf8(linker ? normalizeLinkerPath(path)
                                                                 : std::filesystem::absolute(path).make_preferred()));
        }

        return normalizedValues;
    }

    std::vector<std::string> normalizeBackendArguments(const std::vector<std::string>& rawValues)
    {
        std::vector<std::string> normalizedValues;
        normalizedValues.reserve(rawValues.size());

        for (const auto& rawValue : rawValues)
        {
            if (rawValue.empty())
                continue;

            if (isSourceFilePath(rawValue))
                normalizedValues.push_back(
                    filesystem::toUtf8(std::filesystem::absolute(filesystem::fromUtf8(rawValue)).make_preferred()));
            else
                normalizedValues.push_back(rawValue);
        }

        return normalizedValues;
    }

    std::vector<std::string> normalizeLinkLibraries(const std::vector<std::string>& rawValues)
    {
        std::vector<std::string> normalizedValues;
        normalizedValues.reserve(rawValues.size());

        for (const auto& rawValue : rawValues)
        {
            if (rawValue.empty())
                continue;

            if (rawValue.starts_with("-") || !isLibraryFilePath(rawValue))
            {
                normalizedValues.push_back(rawValue);
                continue;
            }

            normalizedValues.push_back(filesystem::toUtf8(normalizeLinkerPath(filesystem::fromUtf8(rawValue))));
        }

        return normalizedValues;
    }

    void appendBackendArguments(std::stringstream& cmd, const std::vector<std::string>& backendArgs)
    {
        for (const auto& backendArg : backendArgs)
        {
            cmd << " " << quoteCommand(backendArg);
        }
    }

    void appendIncludeDirectories(std::stringstream& cmd, const std::vector<std::string>& includeDirs)
    {
        for (const auto& includeDir : includeDirs)
        {
            cmd << " -I" << quotePath(filesystem::fromUtf8(includeDir));
        }
    }

    void appendIncludeDirectories(std::stringstream& cmd, const std::vector<std::filesystem::path>& includeDirs)
    {
        for (const auto& includeDir : includeDirs)
        {
            cmd << " -I" << quotePath(includeDir);
        }
    }

    void appendLinkDirectories(std::stringstream& cmd, const std::vector<std::string>& linkDirs)
    {
        for (const auto& linkDir : linkDirs)
        {
            cmd << " -L" << quotePath(filesystem::fromUtf8(linkDir));
        }
    }

    void appendLinkLibraries(std::stringstream& cmd, const std::vector<std::string>& linkLibraries)
    {
        for (const auto& linkLibrary : linkLibraries)
        {
            cmd << " ";

            if (linkLibrary.starts_with("-"))
            {
                cmd << linkLibrary;
            }
            else if (isLibraryFilePath(linkLibrary))
            {
                cmd << quoteCommand(linkLibrary);
            }
            else
            {
                cmd << "-l" << linkLibrary;
            }
        }
    }

#if defined(_WIN32)
    class ScopedWindowsPathOverride
    {
    public:
        explicit ScopedWindowsPathOverride(const std::vector<std::filesystem::path>& extraPathEntries)
        {
            if (extraPathEntries.empty())
                return;

            std::wstring existingPath;
            DWORD requiredLength = GetEnvironmentVariableW(L"Path", nullptr, 0);
            if (requiredLength > 0)
            {
                existingPath.assign(requiredLength, L'\0');
                const DWORD copiedLength = GetEnvironmentVariableW(L"Path", existingPath.data(), requiredLength);
                if (copiedLength > 0 && copiedLength < requiredLength)
                    existingPath.resize(copiedLength);
                else if (copiedLength == 0)
                    existingPath.clear();
            }

            originalPath_ = existingPath;
            hadOriginalPath_ = requiredLength > 0;

            std::wstring overriddenPath;
            for (const auto& pathEntry : extraPathEntries)
            {
                if (pathEntry.empty())
                    continue;

                if (!overriddenPath.empty())
                    overriddenPath += ';';
                overriddenPath += pathEntry.native();
            }

            if (!existingPath.empty())
            {
                if (!overriddenPath.empty())
                    overriddenPath += ';';
                overriddenPath += existingPath;
            }

            if (!overriddenPath.empty())
            {
                SetEnvironmentVariableW(L"Path", overriddenPath.c_str());
                active_ = true;
            }
        }

        ScopedWindowsPathOverride(const ScopedWindowsPathOverride&) = delete;
        ScopedWindowsPathOverride& operator=(const ScopedWindowsPathOverride&) = delete;

        ~ScopedWindowsPathOverride()
        {
            if (!active_)
                return;

            if (hadOriginalPath_)
                SetEnvironmentVariableW(L"Path", originalPath_.c_str());
            else
                SetEnvironmentVariableW(L"Path", nullptr);
        }

    private:
        bool active_ = false;
        bool hadOriginalPath_ = false;
        std::wstring originalPath_;
    };
#endif

    CommandResult runCommandCaptureOutput(const std::string& command,
                                          const std::vector<std::filesystem::path>& extraPathEntries)
    {
        CommandResult result;
        result.command = command;

#if defined(_WIN32)
        const auto wideCommand = widenUtf8(command);
        SECURITY_ATTRIBUTES securityAttributes{};
        securityAttributes.nLength = sizeof(securityAttributes);
        securityAttributes.bInheritHandle = TRUE;

        HANDLE readPipe = nullptr;
        HANDLE writePipe = nullptr;
        if (CreatePipe(&readPipe, &writePipe, &securityAttributes, 0) == FALSE)
        {
            result.output = "Failed to create backend output pipe.\n"
                            "Command: " +
                            command;
            return result;
        }

        SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOW startupInfo{};
        startupInfo.cb = sizeof(startupInfo);
        startupInfo.dwFlags = STARTF_USESTDHANDLES;
        startupInfo.hStdOutput = writePipe;
        startupInfo.hStdError = writePipe;
        startupInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

        PROCESS_INFORMATION processInfo{};
        std::vector<wchar_t> commandLine(wideCommand.begin(), wideCommand.end());
        commandLine.push_back(L'\0');
        ScopedWindowsPathOverride scopedPathOverride(extraPathEntries);

        const BOOL created = CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                                            nullptr, nullptr, &startupInfo, &processInfo);

        CloseHandle(writePipe);

        if (created == FALSE)
        {
            CloseHandle(readPipe);
            result.output = "Failed to start backend command. Verify that the backend tool exists on PATH or is "
                            "configured correctly.\n"
                            "Command: " +
                            command;
            return result;
        }

        std::array<char, 4096> buffer{};
        DWORD bytesRead = 0;
        while (ReadFile(readPipe, buffer.data(), static_cast<DWORD>(buffer.size()), &bytesRead, nullptr) == TRUE &&
               bytesRead > 0)
            result.output.append(buffer.data(), bytesRead);

        WaitForSingleObject(processInfo.hProcess, INFINITE);
        DWORD exitCode = EXIT_FAILURE;
        GetExitCodeProcess(processInfo.hProcess, &exitCode);
        result.exitCode = static_cast<int>(exitCode);

        CloseHandle(readPipe);
        CloseHandle(processInfo.hThread);
        CloseHandle(processInfo.hProcess);
#else
        const std::string redirectedCommand = command + " 2>&1";
        FILE* pipe = popen(redirectedCommand.c_str(), "r");
        if (pipe == nullptr)
        {
            result.output = "Failed to start backend command. Verify that the backend tool exists on PATH or is "
                            "configured correctly.\n"
                            "Command: " +
                            command;
            return result;
        }

        std::string buffer(4096, '\0');
        while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr)
            result.output += buffer.data();

        const int closeResult = pclose(pipe);
        result.exitCode = closeResult;
        if (closeResult != -1 && WIFEXITED(closeResult))
            result.exitCode = WEXITSTATUS(closeResult);
#endif

        return result;
    }

} // namespace wio::driver::detail
