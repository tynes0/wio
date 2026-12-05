#pragma once

// CLI implementation adapter, not a language/SDK path conversion contract.
// GNU Windows tools receive short ASCII directory aliases; user destinations
// and file contents are never renamed or transliterated.
#include "std_hash.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winioctl.h>
#undef CopyFile
#undef MoveFile
#undef SetCurrentDirectory
#undef interface
#undef Yield
#endif

namespace wio::build_paths
{
    inline std::string DirectoryAlias(const std::string& source, bool enabled = true)
    {
        if (!enabled)
            return source;
#if defined(_WIN32)
        const auto requested = std::filesystem::absolute(std::filesystem::u8path(source)).lexically_normal();
        const auto target = std::filesystem::canonical(requested);
        if (!std::filesystem::is_directory(target))
            throw std::runtime_error("Build path alias requires an existing directory");
        const auto& wide = target.native();
        const auto ascii = [](const std::wstring& text)
        { return std::all_of(text.begin(), text.end(), [](wchar_t c) { return c > 0 && c < 128; }); };
        if (wide.size() < 110 && ascii(wide))
            return source;
        const char* configured = std::getenv("WIO_BUILD_SCRATCH");
        const auto scratch =
            configured && *configured ? std::filesystem::u8path(configured) : std::filesystem::temp_directory_path();
        const auto base = std::filesystem::absolute(scratch).lexically_normal();
        if (base.native().size() > 80 || !ascii(base.native()))
            throw std::runtime_error("GNU Windows builds need a short ASCII scratch directory; set WIO_BUILD_SCRATCH");
        const auto encoded = target.u8string();
        const auto key = runtime::std_hash::Sha256(std::string(encoded.begin(), encoded.end()));
        const auto owner = base / "wio-build-paths-v1" / key.substr(0, 24);
        std::filesystem::create_directories(owner);
        const auto lockPath = owner / "alias.lock";
        HANDLE lock = INVALID_HANDLE_VALUE;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        do
        {
            lock = CreateFileW(lockPath.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                               FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            if (lock != INVALID_HANDLE_VALUE)
                break;
            if (GetLastError() != ERROR_SHARING_VIOLATION || std::chrono::steady_clock::now() >= deadline)
                throw std::runtime_error("Could not acquire build directory alias lock");
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        } while (true);
        struct CloseLock
        {
            HANDLE handle;
            ~CloseLock()
            {
                CloseHandle(handle);
            }
        } closeLock{lock};
        const auto alias = owner / "root";
        const auto attributes = GetFileAttributesW(alias.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES)
        {
            if (!CreateDirectoryW(alias.c_str(), nullptr))
                throw std::runtime_error("Could not create build directory alias");
            HANDLE handle = CreateFileW(alias.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                                        FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, nullptr);
            if (handle == INVALID_HANDLE_VALUE)
            {
                RemoveDirectoryW(alias.c_str());
                throw std::runtime_error("Could not open build directory alias");
            }
            const auto substitute = L"\\??\\" + wide;
            const auto names = substitute + L'\0' + wide + L'\0';
            struct MountPoint
            {
                DWORD tag;
                USHORT length, reserved;
                USHORT substituteOffset, substituteLength, printOffset, printLength;
            };
            if (names.size() * sizeof(wchar_t) + sizeof(MountPoint) > MAXIMUM_REPARSE_DATA_BUFFER_SIZE)
            {
                CloseHandle(handle);
                RemoveDirectoryW(alias.c_str());
                throw std::runtime_error("Build directory alias target is too long");
            }
            std::vector<unsigned char> bytes(sizeof(MountPoint) + names.size() * sizeof(wchar_t));
            auto* point = reinterpret_cast<MountPoint*>(bytes.data());
            point->tag = IO_REPARSE_TAG_MOUNT_POINT;
            point->length = static_cast<USHORT>(bytes.size() - 8);
            point->substituteOffset = 0;
            point->substituteLength = static_cast<USHORT>(substitute.size() * sizeof(wchar_t));
            point->printOffset = static_cast<USHORT>((substitute.size() + 1) * sizeof(wchar_t));
            point->printLength = static_cast<USHORT>(wide.size() * sizeof(wchar_t));
            std::memcpy(bytes.data() + sizeof(MountPoint), names.data(), names.size() * sizeof(wchar_t));
            DWORD returned = 0;
            const bool created = DeviceIoControl(handle, FSCTL_SET_REPARSE_POINT, bytes.data(),
                                                 static_cast<DWORD>(bytes.size()), nullptr, 0, &returned, nullptr);
            CloseHandle(handle);
            if (!created)
            {
                RemoveDirectoryW(alias.c_str());
                throw std::runtime_error("Could not create GNU build directory junction");
            }
        }
        else if (!(attributes & FILE_ATTRIBUTE_REPARSE_POINT))
            throw std::runtime_error("Refusing an existing non-junction build directory alias");
        const auto identity = [](const std::filesystem::path& path)
        {
            const auto handle =
                CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
            BY_HANDLE_FILE_INFORMATION information{};
            if (handle == INVALID_HANDLE_VALUE)
                throw std::runtime_error("Could not open build alias identity");
            const bool read = GetFileInformationByHandle(handle, &information);
            CloseHandle(handle);
            if (!read)
                throw std::runtime_error("Could not read build alias identity");
            return information;
        };
        const auto actual = identity(alias);
        const auto expected = identity(target);
        if (actual.dwVolumeSerialNumber != expected.dwVolumeSerialNumber ||
            actual.nFileIndexHigh != expected.nFileIndexHigh || actual.nFileIndexLow != expected.nFileIndexLow)
            throw std::runtime_error("Build directory alias points to a different target");
        return alias.generic_string();
#else
        return source;
#endif
    }
} // namespace wio::build_paths
