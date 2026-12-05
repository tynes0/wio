#include "wio/codegen/native_adapter_cache.h"

#include "std_hash.h"
#include "detail/owned_process.h"
#include "std_serialization.h"
#include "wio/common/filesystem/backend_workspace.h"
#include "wio/common/filesystem/filesystem.h"

#include <chrono>
#include <fstream>
#include <stdexcept>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace wio::codegen
{
    namespace
    {
        constexpr auto Marker = "wio-native-adapter-cache-v1\n";
        constexpr std::uintmax_t BlobLimit = 512ull * 1024 * 1024;

        bool digest(std::string_view value)
        {
            return value.size() == 64 && value.find_first_not_of("0123456789abcdef") == std::string_view::npos;
        }

        bool read(const std::filesystem::path& path, std::string& bytes, std::uintmax_t limit)
        {
            std::error_code error;
            if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(path, error)) || error)
                return false;
            const auto size = std::filesystem::file_size(common::filesystem::operationPath(path), error);
            if (error || size > limit)
                return false;
            std::ifstream file(common::filesystem::operationPath(path), std::ios::binary);
            bytes.resize(static_cast<std::size_t>(size));
            return file && file.read(bytes.data(), static_cast<std::streamsize>(size)) &&
                   file.peek() == std::char_traits<char>::eof();
        }

        void publish(const std::filesystem::path& staged, const std::filesystem::path& destination)
        {
#ifdef _WIN32
            for (unsigned attempt = 0; attempt < 20; ++attempt)
            {
                if (MoveFileExW(common::filesystem::operationPath(staged).c_str(),
                                common::filesystem::operationPath(destination).c_str(),
                                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                    return;
                const auto error = GetLastError();
                if ((error != ERROR_SHARING_VIOLATION && error != ERROR_LOCK_VIOLATION &&
                     error != ERROR_ACCESS_DENIED) ||
                    attempt == 19)
                    throw std::runtime_error("Native adapter cache publication failed (Windows error " +
                                             std::to_string(error) + ")");
                std::this_thread::sleep_for(std::chrono::milliseconds(25));
            }
#else
            std::filesystem::rename(staged, destination);
#endif
        }
    } // namespace

    NativeBuildLock::NativeBuildLock(const std::filesystem::path& output)
    {
        auto file = std::filesystem::absolute(output);
        file += ".build-lock";
        std::filesystem::create_directories(file.parent_path());
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(10);
#ifdef _WIN32
        const auto operationFile = common::filesystem::operationPath(file);
        const auto attributes = GetFileAttributesW(operationFile.c_str());
        if (attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
            throw std::runtime_error("Native build lock must be an ordinary file");
        auto handle =
            CreateFileW(operationFile.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        nullptr, OPEN_ALWAYS, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (handle == INVALID_HANDLE_VALUE)
            throw std::runtime_error("Native build lock could not be opened");
        BY_HANDLE_FILE_INFORMATION information{};
        if (!GetFileInformationByHandle(handle, &information) ||
            (information.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
        {
            CloseHandle(handle);
            throw std::runtime_error("Native build lock must be an ordinary file");
        }
        OVERLAPPED overlap{};
        while (
            !LockFileEx(handle, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, MAXDWORD, MAXDWORD, &overlap))
        {
            if (process_control::cancelled())
            {
                CloseHandle(handle);
                throw std::runtime_error("Native build cancelled while waiting for output lock");
            }
            if (GetLastError() != ERROR_LOCK_VIOLATION || std::chrono::steady_clock::now() >= deadline)
            {
                CloseHandle(handle);
                throw std::runtime_error("Native build lock could not be acquired");
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        handle_ = handle;
#else
        descriptor_ = ::open(file.c_str(), O_CREAT | O_RDWR | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (descriptor_ < 0)
            throw std::runtime_error("Native build lock could not be opened");
        struct stat information{};
        if (::fstat(descriptor_, &information) != 0 || !S_ISREG(information.st_mode))
        {
            ::close(descriptor_);
            descriptor_ = -1;
            throw std::runtime_error("Native build lock must be an ordinary file");
        }
        while (::flock(descriptor_, LOCK_EX | LOCK_NB) != 0)
        {
            if (process_control::cancelled())
            {
                ::close(descriptor_);
                descriptor_ = -1;
                throw std::runtime_error("Native build cancelled while waiting for output lock");
            }
            if ((errno != EWOULDBLOCK && errno != EAGAIN && errno != EINTR) ||
                std::chrono::steady_clock::now() >= deadline)
            {
                ::close(descriptor_);
                descriptor_ = -1;
                throw std::runtime_error("Native build lock could not be acquired");
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
#endif
    }

    NativeBuildLock::~NativeBuildLock()
    {
#ifdef _WIN32
        if (handle_)
            CloseHandle(handle_);
#else
        if (descriptor_ >= 0)
            ::close(descriptor_);
#endif
    }

    NativeAdapterCache::NativeAdapterCache(const std::filesystem::path& directory)
        : directory_(std::filesystem::absolute(directory).lexically_normal())
    {
        const NativeBuildLock lock(directory_);
        std::error_code error;
        const bool created = std::filesystem::create_directory(directory_, error);
        if (error || !std::filesystem::is_directory(std::filesystem::symlink_status(directory_)))
            throw std::runtime_error("Native adapter cache requires an ordinary owned directory");
        const auto marker = directory_ / "owner-v1";
        if (created)
        {
            common::filesystem::BackendWorkspace workspace(directory_);
            const auto staging = workspace.file("owner");
            std::ofstream stream(common::filesystem::operationPath(staging), std::ios::binary);
            stream << Marker;
            stream.close();
            if (!stream)
                throw std::runtime_error("Native adapter cache ownership marker could not be written");
            std::filesystem::copy_file(common::filesystem::operationPath(staging),
                                       common::filesystem::operationPath(marker));
        }
        std::string bytes;
        if (!read(marker, bytes, 128) || bytes != Marker)
            throw std::runtime_error("Refusing to modify an unowned native adapter cache directory");
    }

    const std::filesystem::path& NativeAdapterCache::directory() const noexcept
    {
        return directory_;
    }

    bool NativeAdapterCache::restore(const std::string& key, const std::filesystem::path& destination) const
    {
        std::string bytes;
        if (!restoreBytes(key, bytes, false))
            return false;
        std::ofstream output(common::filesystem::operationPath(destination), std::ios::binary);
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        output.close();
        std::string copied;
        return output && read(destination, copied, BlobLimit) &&
               runtime::std_hash::Sha256(copied) == runtime::std_hash::Sha256(bytes);
    }

    bool NativeAdapterCache::restoreSource(const std::string& key, std::string& cpp) const
    {
        return restoreBytes(key, cpp, true);
    }

    std::string NativeAdapterCache::sourceKey(std::string_view emissionIdentity, const std::filesystem::path& generator,
                                              std::string_view configuration)
    {
        std::string generatorBytes;
        if (!digest(emissionIdentity) || !read(generator, generatorBytes, BlobLimit))
            return {};
        std::string identity = "wio-native-source-context-v1\n";
        identity += std::string(emissionIdentity) + '\n' + runtime::std_hash::Sha256(generatorBytes) + '\n';
        identity += std::to_string(configuration.size()) + ':';
        identity += configuration;
        return runtime::std_hash::Sha256(identity);
    }

    bool NativeAdapterCache::restoreBytes(const std::string& key, std::string& bytes, bool source) const
    {
        const NativeBuildLock lock(directory_);
        if (!digest(key))
            return false;
        std::string entry;
        if (!read(directory_ / (source ? "source-entry-v1" : "entry-v1"), entry, 256) ||
            entry.size() != 3 + 64 + 1 + 64 + 1 || entry.substr(0, 3) != "v1\n" || entry.substr(3, 64) != key ||
            entry[67] != '\n' || entry.back() != '\n')
            return false;
        const auto expected = entry.substr(68, 64);
        std::string content;
        if (!digest(expected) || !read(directory_ / (source ? "source-v1" : "producer-v1"), content, BlobLimit) ||
            runtime::std_hash::Sha256(content) != expected)
            return false;
        bytes = std::move(content);
        return true;
    }

    void NativeAdapterCache::store(const std::string& key, const std::filesystem::path& artifact) const
    {
        std::string bytes;
        if (!read(artifact, bytes, BlobLimit))
            throw std::runtime_error("Native adapter cache artifact could not be read");
        storeBytes(key, bytes, false);
    }

    void NativeAdapterCache::storeSource(const std::string& key, const std::string& cpp) const
    {
        storeBytes(key, cpp, true);
    }

    void NativeAdapterCache::storeBytes(const std::string& key, const std::string& bytes, bool source) const
    {
        const NativeBuildLock lock(directory_);
        if (!digest(key) || bytes.size() > BlobLimit)
            throw std::runtime_error("Native adapter cache key or content is invalid");
        const auto expected = runtime::std_hash::Sha256(bytes);
        common::filesystem::BackendWorkspace workspace(directory_);
        const auto producer = workspace.file("producer");
        const auto entry = workspace.file("entry");
        {
            std::ofstream output(common::filesystem::operationPath(producer), std::ios::binary);
            output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            output.close();
            if (!output)
                throw std::runtime_error("Native adapter cache artifact could not be staged");
        }
        {
            std::ofstream output(common::filesystem::operationPath(entry), std::ios::binary);
            output << "v1\n" << key << '\n' << expected << '\n';
            output.close();
            if (!output)
                throw std::runtime_error("Native adapter cache entry could not be staged");
        }
        // A crash between these two replaces yields a digest mismatch / miss,
        // never a successful lookup against the wrong producer.
        publish(producer, directory_ / (source ? "source-v1" : "producer-v1"));
        publish(entry, directory_ / (source ? "source-entry-v1" : "entry-v1"));
    }

    NativeBuildCohort::NativeBuildCohort(const std::filesystem::path& directory,
                                         const std::filesystem::path& nativeFilename)
        : directory_(std::filesystem::absolute(directory).lexically_normal()), producer_(directory_ / nativeFilename),
          bytecode_(directory_ / "module.wiob"), receipt_(directory_ / "receipt-v1")
    {
        if (nativeFilename.empty() || nativeFilename == "." || nativeFilename == ".." ||
            nativeFilename.has_parent_path() || nativeFilename == "module.wiob" || nativeFilename == "receipt-v1" ||
            !std::filesystem::create_directory(directory_))
            throw std::runtime_error("Native build cohort requires a fresh private directory");
    }

    NativeBuildCohort::~NativeBuildCohort()
    {
        if (!committed_)
        {
            std::error_code ignored;
            for (const auto& path : {receipt_, producer_, bytecode_})
                std::filesystem::remove(path, ignored);
            std::filesystem::remove(directory_, ignored);
        }
    }

    void NativeBuildCohort::stage(const std::filesystem::path& producer, const std::filesystem::path& bytecode)
    {
        std::filesystem::copy_file(common::filesystem::operationPath(producer),
                                   common::filesystem::operationPath(producer_));
        std::filesystem::copy_file(common::filesystem::operationPath(bytecode),
                                   common::filesystem::operationPath(bytecode_));
    }

    void NativeBuildCohort::commit()
    {
        using runtime::std_serialization::JsonQuote;
        common::filesystem::BackendWorkspace workspace(directory_);
        const auto staged = workspace.file("receipt");
        std::ofstream output(common::filesystem::operationPath(staged), std::ios::binary);
        output << "wio-native-cohort-v1\n"
               << JsonQuote(common::filesystem::toUtf8(producer_)) << '\n'
               << JsonQuote(common::filesystem::toUtf8(bytecode_)) << '\n';
        output.close();
        if (!output)
            throw std::runtime_error("Native build cohort receipt could not be staged");
        // Exclusive destination; a failed/crashed compiler never returns a
        // successful request receipt to the CLI consumer.
        std::filesystem::copy_file(common::filesystem::operationPath(staged),
                                   common::filesystem::operationPath(receipt_));
        committed_ = true;
    }
} // namespace wio::codegen
