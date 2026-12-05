#include "wio/common/pack_binding.h"

namespace wio::common::pack_binding
{
    std::string makePackElementBindingName(const std::string& packName, const std::size_t index)
    {
        return packName + "[" + std::to_string(index) + "]";
    }

    std::string makePackTailElementBindingName(const std::string& packName, const std::size_t distanceFromEnd)
    {
        return distanceFromEnd <= 1 ? packName + "[last]"
                                    : packName + "[last-" + std::to_string(distanceFromEnd - 1) + "]";
    }

    std::string makePackElementBindingName(const ParsedPackElementBinding& binding)
    {
        return binding.kind == PackElementBindingKind::FromEnd
                   ? makePackTailElementBindingName(binding.packName, binding.value)
                   : makePackElementBindingName(binding.packName, binding.value);
    }

    std::optional<ParsedPackElementBinding> tryParsePackElementBindingName(const std::string_view name)
    {
        const std::size_t openBracket = name.find('[');
        if (openBracket == std::string_view::npos || !name.ends_with("]"))
            return std::nullopt;

        const std::string_view packName = name.substr(0, openBracket);
        const std::string_view indexText = name.substr(openBracket + 1, name.size() - openBracket - 2);
        if (packName.empty() || indexText.empty())
            return std::nullopt;

        if (indexText == "last")
            return ParsedPackElementBinding{std::string(packName), 1, PackElementBindingKind::FromEnd};

        std::string_view digits = indexText;
        PackElementBindingKind kind = PackElementBindingKind::Absolute;
        std::size_t adjustment = 0;
        if (indexText.starts_with("last-"))
        {
            digits = indexText.substr(5);
            kind = PackElementBindingKind::FromEnd;
            adjustment = 1;
        }
        if (digits.empty())
            return std::nullopt;

        std::size_t value = 0;
        for (const char character : digits)
        {
            if (character < '0' || character > '9')
                return std::nullopt;
            value = (value * 10) + static_cast<std::size_t>(character - '0');
        }
        return ParsedPackElementBinding{std::string(packName), value + adjustment, kind};
    }

    std::optional<std::size_t> tryResolveConcretePackElementIndex(const ParsedPackElementBinding& binding,
                                                                  const std::size_t packSize)
    {
        if (binding.kind == PackElementBindingKind::Absolute)
            return binding.value < packSize ? std::optional<std::size_t>(binding.value) : std::nullopt;
        if (binding.value == 0 || binding.value > packSize)
            return std::nullopt;
        return packSize - binding.value;
    }

} // namespace wio::common::pack_binding
