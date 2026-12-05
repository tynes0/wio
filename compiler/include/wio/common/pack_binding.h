#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace wio::common::pack_binding
{
    enum class PackElementBindingKind : std::uint8_t
    {
        Absolute,
        FromEnd
    };

    struct ParsedPackElementBinding
    {
        std::string packName;
        std::size_t value = 0;
        PackElementBindingKind kind = PackElementBindingKind::Absolute;
    };

    std::string makePackElementBindingName(const std::string& packName, std::size_t index);
    std::string makePackTailElementBindingName(const std::string& packName, std::size_t distanceFromEnd);
    std::string makePackElementBindingName(const ParsedPackElementBinding& binding);
    std::optional<ParsedPackElementBinding> tryParsePackElementBindingName(std::string_view name);
    std::optional<std::size_t> tryResolveConcretePackElementIndex(const ParsedPackElementBinding& binding,
                                                                  std::size_t packSize);
} // namespace wio::common::pack_binding
