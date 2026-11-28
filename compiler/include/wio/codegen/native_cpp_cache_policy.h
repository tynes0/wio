#pragma once

#include <string_view>
#include <string>
#include <vector>

namespace wio::codegen
{
    class NativeCppCachePolicy final
    {
    public:
        [[nodiscard]] static bool hasExternalAssemblerInputs(std::string_view cpp);
        [[nodiscard]] static std::string canonicalDriverPlan(const std::vector<std::vector<std::string>>& phases);
    };
} // namespace wio::codegen
