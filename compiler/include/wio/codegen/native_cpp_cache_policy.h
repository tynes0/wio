#pragma once

#include <string_view>

namespace wio::codegen
{
    class NativeCppCachePolicy final
    {
    public:
        [[nodiscard]] static bool hasExternalAssemblerInputs(std::string_view cpp);
    };
} // namespace wio::codegen
