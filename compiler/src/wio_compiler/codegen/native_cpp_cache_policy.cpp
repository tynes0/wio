#include "wio/codegen/native_cpp_cache_policy.h"
#include "wio/common/filesystem/filesystem.h"

#include <cctype>
#include <algorithm>
#include <map>
#include <regex>
#include <string>

namespace wio::codegen
{
    NativeLibrarySearchKind NativeCppCachePolicy::librarySearchKind(std::string_view compilerVersion,
                                                                    std::string_view linkerScript)
    {
        std::string version(compilerVersion);
        std::ranges::transform(version, version.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (version.find("clang") != std::string::npos ||
            (version.find("gcc") == std::string::npos && version.find("g++") == std::string::npos))
            return NativeLibrarySearchKind::Conservative;

        // Classify the freshly queried linker's actual output format, not the
        // host OS or compiler filename. Unknown/mixed formats retain the union.
        static const std::regex format(R"(\bOUTPUT_FORMAT\s*\(([^)]*)\))");
        const std::string script(linkerScript);
        NativeLibrarySearchKind result = NativeLibrarySearchKind::Conservative;
        bool found = false;
        for (auto match = std::sregex_iterator(script.begin(), script.end(), format); match != std::sregex_iterator();
             ++match)
        {
            std::string formats = (*match)[1].str();
            std::size_t begin = 0;
            std::size_t alternatives = 0;
            do
            {
                const auto end = formats.find(',', begin);
                auto value = formats.substr(begin, end == std::string::npos ? end : end - begin);
                const auto first = value.find_first_not_of(" \t\r\n");
                const auto last = value.find_last_not_of(" \t\r\n");
                value = first == std::string::npos ? "" : value.substr(first, last - first + 1);
                if (value.starts_with('"'))
                {
                    if (value.size() < 2 || !value.ends_with('"'))
                        return NativeLibrarySearchKind::Conservative;
                    value = value.substr(1, value.size() - 2);
                }
                if (value.empty() ||
                    value.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos)
                    return NativeLibrarySearchKind::Conservative;
                ++alternatives;
                NativeLibrarySearchKind kind = NativeLibrarySearchKind::Conservative;
                if (value.starts_with("elf32-") || value.starts_with("elf64-"))
                    kind = NativeLibrarySearchKind::GnuElf;
                else if (value == "pei-x86-64" || value == "pei-i386" || value == "pe-x86-64" || value == "pe-i386")
                    kind = NativeLibrarySearchKind::GnuPe;
                if (kind == NativeLibrarySearchKind::Conservative || (found && kind != result))
                    return NativeLibrarySearchKind::Conservative;
                result = kind;
                found = true;
                if (end == std::string::npos)
                    break;
                begin = end + 1;
            } while (begin <= formats.size());
            if (alternatives != 1 && alternatives != 3)
                return NativeLibrarySearchKind::Conservative;
        }
        return result;
    }

    std::vector<std::string> NativeCppCachePolicy::libraryCandidates(NativeLibrarySearchKind kind,
                                                                     std::string_view library,
                                                                     std::string_view dllPrefix)
    {
        if (library.starts_with(':'))
        {
            const auto name = library.substr(1);
            if (!name.empty() && name != "." && name != ".." &&
                !common::filesystem::fromUtf8(std::string(name)).has_parent_path())
                return {std::string(name)};
            return {};
        }
        if (library.empty() ||
            library.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_+.-") !=
                std::string_view::npos)
            return {};
        const std::string name(library);
        // GNU ld ELF and PE search rules differ. Keep both static/dynamic forms
        // and every PE import/direct-DLL candidate; never infer the winning file.
        if (kind == NativeLibrarySearchKind::GnuElf)
            return {"lib" + name + ".so", "lib" + name + ".a"};
        if (kind == NativeLibrarySearchKind::GnuPe)
            return {"lib" + name + ".dll.a", name + ".dll.a",       "lib" + name + ".a",
                    name + ".lib",           "lib" + name + ".lib", std::string(dllPrefix) + name + ".dll",
                    "lib" + name + ".dll",   name + ".dll"};
        return {"lib" + name + ".so",
                "lib" + name + ".a",
                "lib" + name + ".dylib",
                "lib" + name + ".tbd",
                "lib" + name + ".dll.a",
                name + ".dll.a",
                name + ".lib",
                "lib" + name + ".lib",
                std::string(dllPrefix) + name + ".dll",
                "lib" + name + ".dll",
                name + ".dll"};
    }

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
