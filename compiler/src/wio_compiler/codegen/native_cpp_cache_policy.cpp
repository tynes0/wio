#include "wio/codegen/native_cpp_cache_policy.h"

#include <cctype>
#include <map>
#include <string>

namespace wio::codegen
{
    std::string NativeCppCachePolicy::canonicalDriverPlan(const std::vector<std::vector<std::string>>& phases)
    {
        constexpr std::string_view resolution = "-plugin-opt=-fresolution=";
        std::map<std::string, std::string> outputs;
        const auto remember = [&](const std::string& path)
        {
            if (!outputs.contains(path))
                outputs.emplace(path, "<driver-output-" + std::to_string(outputs.size()) + ">");
        };
        for (const auto& phase : phases)
            for (std::size_t i = 0; i < phase.size(); ++i)
            {
                if ((phase[i] == "-o" || phase[i] == "-object_path_lto" || phase[i] == "-dependency-file") &&
                    i + 1 < phase.size())
                    remember(phase[++i]);
                else if (phase[i].starts_with(resolution))
                    remember(phase[i].substr(resolution.size()));
            }
        std::string result;
        for (const auto& phase : phases)
        {
            result += std::to_string(phase.size()) + ':';
            for (const auto& argument : phase)
            {
                std::string value = argument;
                if (const auto output = outputs.find(argument); output != outputs.end())
                    value = output->second;
                else if (argument.starts_with(resolution))
                    value = std::string(resolution) + outputs.at(argument.substr(resolution.size()));
                result += std::to_string(value.size()) + ':' + value;
            }
        }
        return result;
    }

    bool NativeCppCachePolicy::hasExternalAssemblerInputs(std::string_view cpp)
    {
        // Decode C++20 literals rather than searching their spelling: asm may
        // concatenate strings or spell the directive through hex/octal escapes.
        // Joining unrelated literals conservatively bypasses reuse, not safety.
        std::string tail;
        const auto append = [&](char c)
        {
            tail += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (tail.size() > 32)
                tail.erase(0, tail.size() - 32);
            for (const auto* directive : {".incbin", ".include", ".macro", ".irp", ".altmacro", ".file"})
                if (tail.find(directive) != std::string::npos)
                    return true;
            return false;
        };
        const auto hex = [](char c) -> int
        {
            if (c >= '0' && c <= '9')
                return c - '0';
            if (c >= 'a' && c <= 'f')
                return c - 'a' + 10;
            if (c >= 'A' && c <= 'F')
                return c - 'A' + 10;
            return -1;
        };
        for (std::size_t i = 0; i < cpp.size(); ++i)
        {
            if (cpp.substr(i, 2) == "//")
            {
                const auto end = cpp.find('\n', i + 2);
                if (end == std::string_view::npos)
                    break;
                i = end;
                continue;
            }
            if (cpp.substr(i, 2) == "/*")
            {
                const auto end = cpp.find("*/", i + 2);
                if (end == std::string_view::npos)
                    return true;
                i = end + 1;
                continue;
            }
            if (cpp[i] == '\'')
            {
                std::size_t start = i;
                while (start > 0 && (std::isalnum(static_cast<unsigned char>(cpp[start - 1])) || cpp[start - 1] == '_'))
                    --start;
                if (start < i && std::isdigit(static_cast<unsigned char>(cpp[start])))
                    continue; // numeric digit separator, not a character literal
                while (++i < cpp.size() && cpp[i] != '\'')
                    if (cpp[i] == '\\')
                        ++i;
                continue;
            }
            if (cpp.substr(i, 2) == "R\"")
            {
                const auto start = cpp.find('(', i + 2);
                if (start == std::string_view::npos || start - i > 18)
                    return true;
                const auto close = ")" + std::string(cpp.substr(i + 2, start - i - 2)) + '"';
                const auto end = cpp.find(close, start + 1);
                if (end == std::string_view::npos)
                    return true;
                for (auto j = start + 1; j < end; ++j)
                    if (append(cpp[j]))
                        return true;
                i = end + close.size() - 1;
                continue;
            }
            if (cpp[i] != '"')
                continue;
            while (++i < cpp.size() && cpp[i] != '"')
            {
                unsigned value = static_cast<unsigned char>(cpp[i]);
                if (cpp[i] == '\\')
                {
                    if (++i == cpp.size())
                        return true;
                    if (cpp[i] == 'x' || cpp[i] == 'u' || cpp[i] == 'U')
                    {
                        const auto count = cpp[i] == 'x' ? cpp.size() : cpp[i] == 'u' ? 4u : 8u;
                        value = 0;
                        for (std::size_t n = 0; n < count && i + 1 < cpp.size() && hex(cpp[i + 1]) >= 0; ++n)
                            value = value * 16 + static_cast<unsigned>(hex(cpp[++i]));
                    }
                    else if (cpp[i] >= '0' && cpp[i] <= '7')
                    {
                        value = cpp[i] - '0';
                        for (unsigned n = 1; n < 3 && i + 1 < cpp.size() && cpp[i + 1] >= '0' && cpp[i + 1] <= '7'; ++n)
                            value = value * 8 + (cpp[++i] - '0');
                    }
                    else
                        value = static_cast<unsigned char>(cpp[i]);
                }
                if (append(static_cast<char>(value & 255u)))
                    return true;
            }
        }
        return false;
    }
} // namespace wio::codegen
