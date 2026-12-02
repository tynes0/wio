#pragma once

#include <filesystem>
#include <string>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef interface
#undef interface
#endif
#ifdef Yield
#undef Yield
#endif
#ifdef CopyFile
#undef CopyFile
#endif
#ifdef MoveFile
#undef MoveFile
#endif
#endif

namespace wio_version
{
    // MinGW's filesystem::canonical does not consistently resolve Windows
    // reparse points. Only OS metadata is inspected here; release/version
    // logic and transaction orchestration live in main.wio.
    inline bool IsPlainPath(const std::string& value)
    {
        const auto input = std::filesystem::path(std::u8string(value.begin(), value.end()));
        if (!input.is_absolute())
            return false;
        auto current = input.root_path();
        for (const auto& part : input.relative_path())
        {
            current /= part;
#ifdef _WIN32
            const auto attributes = GetFileAttributesW(current.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
            {
                return false;
            }

#else
            std::error_code error;
            const auto status = std::filesystem::symlink_status(current, error);
            if (error || !std::filesystem::exists(status) || std::filesystem::is_symlink(status))
            {
                return false;
            }

#endif
        }

        return true;
    }

} // namespace wio_version
