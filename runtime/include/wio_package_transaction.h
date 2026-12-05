#pragma once

#include "detail/owned_process.h"
#include "std_fs.h"
#include <filesystem>
#include <stdexcept>
#include <string>
#include <memory>
#if !defined(_WIN32)
#include <sys/file.h>
#endif

namespace wio::package_transaction
{
    class OutputLease final
    {
    public:
        explicit OutputLease(std::filesystem::path path)
        {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(10);
#if defined(_WIN32)
            auto native = std::filesystem::absolute(path).lexically_normal().native();
            std::replace(native.begin(), native.end(), L'/', L'\\');
            if (!native.starts_with(L"\\\\?\\"))
                path = std::filesystem::path(native.starts_with(L"\\\\") ? L"\\\\?\\UNC\\" + native.substr(2)
                                                                         : L"\\\\?\\" + native);
            for (;;)
            {
                handle_ = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                                      FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
                if (handle_ != INVALID_HANDLE_VALUE)
                    break;
                if (GetLastError() != ERROR_SHARING_VIOLATION || process_control::cancelled() ||
                    std::chrono::steady_clock::now() >= deadline)
                    throw std::runtime_error("Could not acquire package output lock");
                std::this_thread::sleep_for(std::chrono::milliseconds(25));
            }
#else
            descriptor_ = open(path.c_str(), O_CREAT | O_RDWR | O_NOFOLLOW | O_CLOEXEC, 0600);
            if (descriptor_ < 0)
                throw std::runtime_error("Could not open package output lock");
            while (flock(descriptor_, LOCK_EX | LOCK_NB) != 0)
            {
                if ((errno != EWOULDBLOCK && errno != EAGAIN && errno != EINTR) || process_control::cancelled() ||
                    std::chrono::steady_clock::now() >= deadline)
                {
                    close(descriptor_);
                    throw std::runtime_error("Could not acquire package output lock");
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(25));
            }
#endif
        }

        ~OutputLease()
        {
#if defined(_WIN32)
            CloseHandle(handle_);
#else
            close(descriptor_);
#endif
        }

    private:
#if defined(_WIN32)
        HANDLE handle_ = INVALID_HANDLE_VALUE;
#else
        int descriptor_ = -1;
#endif
    };

    inline std::string utf8(const std::filesystem::path& path)
    {
        const auto bytes = path.u8string();
        return std::string(bytes.begin(), bytes.end());
    }

    struct Transaction final
    {
        std::filesystem::path finalRoot, workRoot;
        bool preserve = false;
        std::unique_ptr<OutputLease> lease;

        Transaction(const std::string& directory, const std::string& name, bool clean)
        {
            if (name.empty() || name == "." || name == ".." ||
                name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.+-") !=
                    std::string::npos)
                throw std::runtime_error("Unsafe package filename");
            const auto parent = std::filesystem::absolute(std::filesystem::u8path(directory)).lexically_normal();
            std::filesystem::create_directories(parent);
            finalRoot = parent / name;
            lease = std::make_unique<OutputLease>(parent / (name + ".package-lock"));
            const auto status = std::filesystem::symlink_status(finalRoot);
            if (std::filesystem::exists(status))
            {
                if (!clean)
                    throw std::runtime_error("Package already exists; pass --clean to replace it");
                bool link = std::filesystem::is_symlink(status);
#if defined(_WIN32)
                link = link || (GetFileAttributesW(finalRoot.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT);
#endif
                if (link || !std::filesystem::is_directory(status) ||
                    !std::filesystem::is_regular_file(finalRoot / "WIO_PACKAGE_INFO.json"))
                    throw std::runtime_error("Refusing to replace an unowned package directory");
            }
            const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
            for (unsigned attempt = 0; attempt < 64; ++attempt)
            {
                workRoot = parent / (".wio-package-" + std::to_string(nonce) + "-" + std::to_string(attempt));
                if (std::filesystem::create_directory(workRoot))
                    return;
            }
            throw std::runtime_error("Could not reserve package transaction directory");
        }

        ~Transaction()
        {
            if (!preserve)
                runtime::std_fs::RemoveAll(utf8(workRoot));
        }

        void commit(bool zip)
        {
            if (process_control::cancelled())
                throw std::runtime_error("Package cancelled before publication");
            std::vector<std::filesystem::path> names{finalRoot.filename()};
            const auto name = utf8(finalRoot.filename());
            if (zip)
                names.emplace_back(name + ".zip");
#if defined(_WIN32)
            names.emplace_back(name + "-installer.ps1");
#endif
            for (const auto& item : names)
                if (!std::filesystem::exists(workRoot / item))
                    throw std::runtime_error("Incomplete package transaction: " + utf8(item));
            std::filesystem::create_directory(workRoot / "previous");
            std::vector<std::filesystem::path> backedUp, published;
            try
            {
                for (const auto& item : names)
                {
                    const auto destination = finalRoot.parent_path() / item;
                    if (std::filesystem::exists(destination))
                    {
                        std::filesystem::rename(destination, workRoot / "previous" / item);
                        backedUp.push_back(item);
                    }
                    std::filesystem::rename(workRoot / item, destination);
                    published.push_back(item);
                }
            }
            catch (...)
            {
                // Preserve recovery material if rollback itself fails. Never
                // recursively erase the previous good package in that case.
                preserve = true;
                for (auto it = published.rbegin(); it != published.rend(); ++it)
                    std::filesystem::rename(finalRoot.parent_path() / *it, workRoot / *it);
                for (auto it = backedUp.rbegin(); it != backedUp.rend(); ++it)
                    std::filesystem::rename(workRoot / "previous" / *it, finalRoot.parent_path() / *it);
                preserve = false;
                throw;
            }
        }
    };

    inline void* Begin(const std::string& directory, const std::string& name, bool clean)
    {
        return new Transaction(directory, name, clean);
    }

    inline std::string Workspace(void* handle)
    {
        return utf8(static_cast<Transaction*>(handle)->workRoot);
    }

    inline void Commit(void* handle, bool zip)
    {
        static_cast<Transaction*>(handle)->commit(zip);
    }

    inline void End(void* handle)
    {
        delete static_cast<Transaction*>(handle);
    }
    inline void* AcquireOutputLease(const std::string& path)
    {
        const auto file = std::filesystem::u8path(path);
        std::filesystem::create_directories(file.parent_path());
        return new OutputLease(file);
    }

    inline void ReleaseOutputLease(void* handle)
    {
        delete static_cast<OutputLease*>(handle);
    }
} // namespace wio::package_transaction
