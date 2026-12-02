#pragma once

#include <string_view>
#include <string>
#include <vector>

namespace wio::codegen
{
    enum class NativeLibrarySearchKind
    {
        Conservative,
        GnuElf,
        GnuPe
    };

    class NativeCppCachePolicy final
    {
    public:
        [[nodiscard]] static bool hasExternalAssemblerInputs(std::string_view cpp);
        [[nodiscard]] static std::string canonicalDriverPlan(const std::vector<std::vector<std::string>>& phases);
        [[nodiscard]] static NativeLibrarySearchKind librarySearchKind(std::string_view compilerVersion,
                                                                       std::string_view linkerScript);
        [[nodiscard]] static std::vector<std::string>
        libraryCandidates(NativeLibrarySearchKind kind, std::string_view library, std::string_view dllPrefix);
    };
} // namespace wio::codegen
