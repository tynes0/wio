#pragma once

#include <cstdio>
#include <string_view>

#include "../../../include/std_console.h"
#include "io_helpers.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <algorithm>
#include <io.h>
#include <windows.h>
#endif

namespace wio::runtime::console::detail
{
    [[nodiscard]] inline ConsoleStatus MapWriteError(
        const ::wio::runtime::detail::io_helpers::WriteError error) noexcept
    {
        using WriteError = ::wio::runtime::detail::io_helpers::WriteError;

        switch (error)
        {
        case WriteError::none:
            return ConsoleStatus::Ok;
        case WriteError::null_file:
        case WriteError::null_data:
            return ConsoleStatus::NullArgument;
        case WriteError::size_overflow:
            return ConsoleStatus::InvalidRange;
        case WriteError::io_error:
            return ConsoleStatus::IoError;
        case WriteError::partial_write:
            return ConsoleStatus::PartialIo;
        
        }
        return ConsoleStatus::UnknownError;
    }

    class FileTextWriter final : public TextWriter
    {
    public:
        explicit FileTextWriter(FILE* file) noexcept
            : m_File(file)
        {
        }

        [[nodiscard]] Result<IoCount> Write(const std::string_view text) noexcept override
        {
#if defined(_WIN32)
            if (m_File == nullptr)
                return MakeConsoleError(ConsoleStatus::NullArgument, ConsoleErrorDomain::Stdio);
            if (text.empty())
                return IoCount {};

            // Preserve UTF-8 and configured newline bytes without changing the
            // host's CRT descriptor mode. Flush earlier stdio writes under the
            // same FILE lock before bypassing CRT text-mode LF translation.
            struct FileLock
            {
                FILE* file;
                explicit FileLock(FILE* value) : file(value)
                {
                    _lock_file(file);
                }

                ~FileLock()
                {
                    _unlock_file(file);
                }
            } lock(m_File);
            if (std::fflush(m_File) != 0)
                return MakeConsoleError(ConsoleStatus::IoError, ConsoleErrorDomain::Stdio);
            const int descriptor = _fileno(m_File);
            const auto handle = descriptor < 0 ? -1 : _get_osfhandle(descriptor);
            if (handle == -1)
                return MakeConsoleError(ConsoleStatus::IoError, ConsoleErrorDomain::Stdio);
            std::size_t offset = 0;
            while (offset < text.size())
            {
                const auto count = static_cast<DWORD>((std::min)(text.size() - offset,
                    static_cast<std::size_t>(MAXDWORD)));
                DWORD written = 0;
                if (!::WriteFile(reinterpret_cast<HANDLE>(handle), text.data() + offset, count, &written, nullptr))
                    return MakeConsoleError(ConsoleStatus::IoError, ConsoleErrorDomain::Win32,
                                            static_cast<int>(::GetLastError()));
                if (written == 0)
                    return IoCount { .Requested = text.size(), .Processed = offset };
                offset += written;
            }
            return IoCount { .Requested = text.size(), .Processed = offset };
#else
            const auto result = ::wio::runtime::detail::io_helpers::Write(m_File, text);

            if (!result.Ok())
            {
                return MakeConsoleError(
                    MapWriteError(result.error),
                    ConsoleErrorDomain::Stdio
                );
            }

            return IoCount {
                .Requested = result.bytesRequested,
                .Processed = result.bytesWritten
            };
#endif
        }

        [[nodiscard]] Result<void> Flush() noexcept override
        {
            if (m_File == nullptr)
                return MakeConsoleError(ConsoleStatus::NullArgument, ConsoleErrorDomain::Stdio);

            if (std::fflush(m_File) != 0)
                return MakeConsoleError(ConsoleStatus::IoError, ConsoleErrorDomain::Stdio);

            return {};
        }

        [[nodiscard]] FILE* NativeFile() const noexcept
        {
            return m_File;
        }

    private:
        FILE* m_File = nullptr;
    };
}
