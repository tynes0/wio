#pragma once

#include <array>
#include <string_view>
#include <utility>

namespace wio::common::standard_library
{
    inline constexpr std::string_view Root = "Std";

    // File/import identity is separate from the function-family realm. A type
    // such as Std::Span must not collide with a same-named function namespace.
    // Other standard modules use their exact PascalCase filename stem.
    inline std::string_view moduleRealm(const std::string_view module)
    {
        using namespace std::literals::string_view_literals;
        static constexpr std::array overrides{
            std::pair{"Buffer"sv, "Buffers"sv},
            std::pair{"Event"sv, "Events"sv},
            std::pair{"Option"sv, "Options"sv},
            std::pair{"Process"sv, "Processes"sv},
            std::pair{"Queue"sv, "Queues"sv},
            std::pair{"Random"sv, "RandomEngines"sv},
            std::pair{"Regex"sv, "RegularExpressions"sv},
            std::pair{"Result"sv, "Results"sv},
            std::pair{"Span"sv, "Spans"sv},
            std::pair{"Tuple"sv, "Tuples"sv},
        };
        for (const auto& [name, realm] : overrides)
        {
            if (module == name)
                return realm;
        }
        return module;
    }

    inline bool isScopePath(const std::string_view scope)
    {
        return scope == Root || scope.starts_with("Std::") || scope.starts_with("Std_");
    }
}
