#pragma once

// Header-only host filesystem support shared by frontend package resolution and
// the Wio CLI adapter. No compiler, runtime, AST or backend dependency.
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace wio::paths
{
    inline std::filesystem::path canonicalExisting(const std::filesystem::path& source)
    {
#if defined(_WIN32)
        auto name = std::filesystem::absolute(source).lexically_normal().native();
        std::replace(name.begin(), name.end(), L'/', L'\\');
        if (!name.starts_with(L"\\\\?\\"))
        {
            name = name.starts_with(L"\\\\") ? L"\\\\?\\UNC\\" + name.substr(2) : L"\\\\?\\" + name;
        }

        const auto handle = CreateFileW(name.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (handle == INVALID_HANDLE_VALUE)
        {
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Open package path");
        }

        struct CloseFile
        {
            HANDLE handle;
            ~CloseFile()
            {
                CloseHandle(handle);
            }
        } close{handle};

        std::wstring buffer(256, L'\0');
        for (;;)
        {
            const auto size = GetFinalPathNameByHandleW(handle, buffer.data(), static_cast<DWORD>(buffer.size()),
                                                        FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
            if (size == 0)
            {
                throw std::system_error(static_cast<int>(GetLastError()), std::system_category(),
                                        "Resolve package path");
            }

            if (size < buffer.size())
            {
                buffer.resize(size);
                break;
            }

            buffer.resize(static_cast<std::size_t>(size) + 1);
        }

        if (buffer.starts_with(L"\\\\?\\UNC\\"))
        {
            buffer = L"\\\\" + buffer.substr(8);
        }
        else if (buffer.starts_with(L"\\\\?\\"))
        {
            buffer.erase(0, 4);
        }

        return std::filesystem::path(buffer).lexically_normal();
#else
        return std::filesystem::canonical(source);
#endif
    }

    inline std::filesystem::path canonicalDestination(const std::filesystem::path& source)
    {
        auto existing = std::filesystem::absolute(source).lexically_normal();
        std::filesystem::path suffix;
        for (;;)
        {
            std::error_code error;
            if (std::filesystem::exists(existing, error))
            {
                return (canonicalExisting(existing) / suffix).lexically_normal();
            }

            if (error || existing == existing.root_path())
            {
                throw std::runtime_error("Cannot resolve package output ancestor");
            }

            suffix = existing.filename() / suffix;
            existing = existing.parent_path();
        }
    }
} // namespace wio::paths
