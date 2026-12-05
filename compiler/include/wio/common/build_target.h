#pragma once

#include <cstdint>

namespace wio
{
    // A semantic input, not a dependency on the compiler driver/backend.
    enum class BuildTarget : std::uint8_t
    {
        Executable,
        StaticLibrary,
        SharedLibrary
    };
} // namespace wio
