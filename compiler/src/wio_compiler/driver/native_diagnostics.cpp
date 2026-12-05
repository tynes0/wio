#include "native_support.h"
#include "wio/common/filesystem/filesystem.h"
#include "wio/common/logger.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <optional>
#include <regex>
#include <stdexcept>
#include <system_error>
#include <thread>
#if defined(_WIN32)
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace wio::driver::detail
{
    enum class BackendDiagnosticSeverity : uint8_t
    {
        Error,
        Warning,
        Note
    };

    enum class BackendDiagnosticDomain : uint8_t
    {
        Unknown,
        Compiler,
        Linker,
        Archiver
    };

    struct BackendDiagnostic
    {
        BackendDiagnosticSeverity severity = BackendDiagnosticSeverity::Error;
        BackendDiagnosticDomain domain = BackendDiagnosticDomain::Unknown;
        common::Location location;
        std::string sourceLabel;
        std::string code;
        std::string message;
    };

    std::string trimWhitespace(std::string_view value)
    {
        size_t start = 0;
        while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start])))
            ++start;

        size_t end = value.size();
        while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1])))
            --end;

        return std::string(value.substr(start, end - start));
    }

    std::string normalizeUserFacingExceptionMessage(std::string_view rawMessage)
    {
        std::string message = trimWhitespace(rawMessage);
        if (message.empty())
            return "Unknown compiler error.";

        const size_t colonPos = message.find(':');
        if (colonPos != std::string::npos)
        {
            const std::string prefix = message.substr(0, colonPos);
            const bool isExceptionPrefix =
                !prefix.empty() && prefix.size() > 2 && prefix.find(' ') == std::string::npos &&
                prefix.find('\\') == std::string::npos && prefix.find('/') == std::string::npos &&
                std::isupper(static_cast<unsigned char>(prefix.front())) != 0;

            if (isExceptionPrefix)
                message = trimWhitespace(message.substr(colonPos + 1));
        }

        return message.empty() ? "Unknown compiler error." : message;
    }

    void logPlainDiagnosticError(std::string_view label, std::string_view message)
    {
        Logger::get().addError("Error [{}]: {}", std::string(label), std::string(message));
    }

    void logCompilerExceptionDiagnostic(const common::ExceptionWithLocation& exception)
    {
        const std::string message = normalizeUserFacingExceptionMessage(exception.what());
        if (exception.hasLocation())
            Logger::get().addError("Error [{}]: {}", exception.location().toDiagnosticString(), message);
        else
            logPlainDiagnosticError("compiler", message);
    }

    void logCompilerExceptionDiagnostic(const common::Exception& exception, std::string_view label)
    {
        logPlainDiagnosticError(label, normalizeUserFacingExceptionMessage(exception.what()));
    }

    std::string toLowerAscii(std::string_view value)
    {
        std::string result(value);
        std::transform(result.begin(), result.end(), result.begin(),
                       [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        return result;
    }

    bool looksLikeSourceFilePath(std::string_view value)
    {
        if (value.empty())
            return false;

        const std::string lower = toLowerAscii(trimWhitespace(value));
        return lower.ends_with(".wio") || lower.ends_with(".h") || lower.ends_with(".hh") || lower.ends_with(".hpp") ||
               lower.ends_with(".hxx") || lower.ends_with(".c") || lower.ends_with(".cc") || lower.ends_with(".cpp") ||
               lower.ends_with(".cxx") || lower.ends_with(".ixx");
    }

    bool isWioSourceFilePath(std::string_view value)
    {
        if (value.empty())
            return false;

        return toLowerAscii(trimWhitespace(value)).ends_with(".wio");
    }

    bool isGeneratedBackendFilePath(std::string_view value)
    {
        if (value.empty())
            return false;

        const std::string trimmed = trimWhitespace(value);
        if (trimmed == "<wio-generated>")
            return true;

        return toLowerAscii(trimmed).ends_with(".wio.cpp");
    }

    std::string normalizeDiagnosticFilePath(std::string_view rawPath)
    {
        std::string pathText = trimWhitespace(rawPath);
        if (pathText.empty() || pathText.starts_with("<"))
            return pathText;

        std::error_code ec;
        std::filesystem::path path = filesystem::fromUtf8(pathText);
        std::filesystem::path absolutePath = std::filesystem::absolute(path, ec);
        if (!ec)
            return filesystem::toUtf8(absolutePath.make_preferred());

        return filesystem::toUtf8(path.make_preferred());
    }

    std::string unescapeCppLineDirectiveString(std::string_view rawValue)
    {
        std::string result;
        result.reserve(rawValue.size());

        bool isEscaping = false;
        for (char ch : rawValue)
        {
            if (isEscaping)
            {
                switch (ch)
                {
                case '\\':
                    result.push_back('\\');
                    break;
                case '"':
                    result.push_back('"');
                    break;
                case 'n':
                    result.push_back('\n');
                    break;
                case 'r':
                    result.push_back('\r');
                    break;
                case 't':
                    result.push_back('\t');
                    break;
                default:
                    result.push_back(ch);
                    break;
                }

                isEscaping = false;
                continue;
            }

            if (ch == '\\')
            {
                isEscaping = true;
                continue;
            }

            result.push_back(ch);
        }

        if (isEscaping)
            result.push_back('\\');

        return result;
    }

    std::optional<common::Location> remapGeneratedCppLocation(const common::Location& location)
    {
        if (location.file.empty() || !toLowerAscii(location.file).ends_with(".wio.cpp") || location.line == 0)
            return std::nullopt;

        std::ifstream generatedFile(location.file);
        if (!generatedFile.is_open())
            return std::nullopt;

        static const std::regex lineDirectivePattern(R"wio(^\s*#line\s+([0-9]+)\s+"(.*)"\s*$)wio");

        std::string currentVirtualFile;
        uint64_t currentVirtualLine = 0;
        std::string physicalLineText;
        uint64_t physicalLine = 0;

        while (std::getline(generatedFile, physicalLineText))
        {
            ++physicalLine;

            std::smatch match;
            if (std::regex_match(physicalLineText, match, lineDirectivePattern))
            {
                currentVirtualFile = normalizeDiagnosticFilePath(unescapeCppLineDirectiveString(match[2].str()));
                currentVirtualLine = static_cast<uint64_t>(std::stoull(match[1].str())) - 1;

                if (physicalLine == location.line)
                {
                    return common::Location{
                        .file = currentVirtualFile, .line = currentVirtualLine + 1, .column = location.column};
                }

                continue;
            }

            if (!currentVirtualFile.empty())
                ++currentVirtualLine;

            if (physicalLine == location.line)
            {
                if (currentVirtualFile.empty())
                    return std::nullopt;

                return common::Location{
                    .file = currentVirtualFile, .line = currentVirtualLine, .column = location.column};
            }
        }

        return std::nullopt;
    }

    common::Location normalizeBackendLocation(common::Location location)
    {
        if (auto remappedLocation = remapGeneratedCppLocation(location); remappedLocation.has_value())
            return *remappedLocation;

        return location;
    }

    std::vector<std::string> splitLines(std::string_view text)
    {
        std::vector<std::string> lines;
        size_t start = 0;
        while (start < text.size())
        {
            size_t end = text.find('\n', start);
            if (end == std::string_view::npos)
                end = text.size();

            std::string line(text.substr(start, end - start));
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            lines.push_back(std::move(line));
            start = end + 1;
        }

        return lines;
    }

    BackendDiagnosticSeverity parseBackendSeverity(const std::string& severityText)
    {
        if (severityText == "warning")
            return BackendDiagnosticSeverity::Warning;

        if (severityText == "note")
            return BackendDiagnosticSeverity::Note;

        return BackendDiagnosticSeverity::Error;
    }

    BackendDiagnosticDomain classifyBackendTool(std::string_view toolText)
    {
        const std::string lower = toLowerAscii(trimWhitespace(toolText));

        if (lower.find("link") != std::string::npos || lower.find("collect2") != std::string::npos ||
            lower.ends_with("ld") || lower.find("ld.exe") != std::string::npos)
        {
            return BackendDiagnosticDomain::Linker;
        }

        if (lower == "ar" || lower.ends_with("/ar") || lower.ends_with("\\ar") || lower == "lib" ||
            lower.find("lib.exe") != std::string::npos)
        {
            return BackendDiagnosticDomain::Archiver;
        }

        if (lower.find("clang") != std::string::npos || lower.find("g++") != std::string::npos ||
            lower.find("gcc") != std::string::npos || lower == "cl" || lower.find("cl.exe") != std::string::npos ||
            looksLikeSourceFilePath(lower))
        {
            return BackendDiagnosticDomain::Compiler;
        }

        return BackendDiagnosticDomain::Unknown;
    }

    std::string backendDomainLabel(BackendDiagnosticDomain domain)
    {
        switch (domain)
        {
        case BackendDiagnosticDomain::Compiler:
            return "backend:compiler";
        case BackendDiagnosticDomain::Linker:
            return "backend:linker";
        case BackendDiagnosticDomain::Archiver:
            return "backend:archiver";
        case BackendDiagnosticDomain::Unknown:
            return "backend";
        }

        return "backend";
    }

    std::string backendDomainPrefix(BackendDiagnosticDomain domain)
    {
        switch (domain)
        {
        case BackendDiagnosticDomain::Compiler:
            return "Native C++ compiler";
        case BackendDiagnosticDomain::Linker:
            return "Native linker";
        case BackendDiagnosticDomain::Archiver:
            return "Native archiver";
        case BackendDiagnosticDomain::Unknown:
            return "Native backend";
        }

        return "Native backend";
    }

    std::string normalizeBackendMessage(BackendDiagnosticDomain domain, std::string_view rawMessage)
    {
        std::string message = trimWhitespace(rawMessage);

        if (domain != BackendDiagnosticDomain::Linker)
            return message;

        static const std::regex linkerPrimaryPatterns[] = {
            std::regex(R"(^.*?(undefined reference to .*)$)"),
            std::regex(R"(^.*?(unresolved external symbol .*)$)", std::regex::icase),
            std::regex(R"(^.*?(multiple definition of .*)$)"),
            std::regex(R"(^.*?(duplicate symbol .*)$)", std::regex::icase),
            std::regex(R"(^.*?(cannot find .*)$)", std::regex::icase),
            std::regex(R"(^.*?(symbol\(s\) not found.*)$)", std::regex::icase)};

        std::smatch match;
        for (const auto& pattern : linkerPrimaryPatterns)
        {
            if (std::regex_match(message, match, pattern))
                return trimWhitespace(match[1].str());
        }

        return message;
    }

    bool isGenericBackendSummaryMessage(std::string_view message)
    {
        const std::string lower = toLowerAscii(trimWhitespace(message));
        return lower.find("ld returned 1 exit status") != std::string::npos ||
               lower.find("linker command failed with exit code") != std::string::npos ||
               lower.find("1 unresolved externals") != std::string::npos || lower == "compilation terminated.";
    }

    common::Location buildBackendDiagnosticLocation(std::string fileText, const std::string& lineText,
                                                    const std::string& columnText)
    {
        common::Location location;
        location.file = normalizeDiagnosticFilePath(fileText);
        location.line = static_cast<uint64_t>(std::stoull(lineText));
        if (!columnText.empty())
            location.column = static_cast<uint64_t>(std::stoull(columnText));
        return normalizeBackendLocation(std::move(location));
    }

    std::optional<BackendDiagnostic> parseBackendContextNoteLine(std::string_view rawLine)
    {
        static const std::regex includeStackLeadPattern(R"(^In file included from (.*):([0-9]+)(?::([0-9]+))?[,:]?$)");
        static const std::regex includeStackContinuationPattern(R"(^\s+from (.*):([0-9]+)(?::([0-9]+))?[,:]?$)");
        static const std::regex locationContextWithColumnPattern(
            R"(^(.*):([0-9]+):([0-9]+):\s+(required from here|required from .*|instantiated from here|declared here)$)");
        static const std::regex locationContextWithoutColumnPattern(
            R"(^(.*):([0-9]+):\s+(required from here|required from .*|instantiated from here|declared here)$)");

        const std::string line(rawLine);
        std::smatch match;

        auto buildNote = [](std::string fileText, const std::string& lineText, const std::string& columnText,
                            std::string_view message)
        {
            return BackendDiagnostic{.severity = BackendDiagnosticSeverity::Note,
                                     .domain = BackendDiagnosticDomain::Compiler,
                                     .location =
                                         buildBackendDiagnosticLocation(std::move(fileText), lineText, columnText),
                                     .sourceLabel = {},
                                     .code = {},
                                     .message = trimWhitespace(message)};
        };

        if (std::regex_match(line, match, includeStackLeadPattern))
            return buildNote(match[1].str(), match[2].str(), match[3].str(), "Included from here");

        if (std::regex_match(line, match, includeStackContinuationPattern))
            return buildNote(match[1].str(), match[2].str(), match[3].str(), "Included from here");

        if (const size_t fileContextPos = line.find(": In "); fileContextPos != std::string::npos)
        {
            const std::string fileText = trimWhitespace(line.substr(0, fileContextPos));
            if (looksLikeSourceFilePath(fileText))
            {
                BackendDiagnostic diagnostic;
                diagnostic.severity = BackendDiagnosticSeverity::Note;
                diagnostic.domain = BackendDiagnosticDomain::Compiler;
                diagnostic.location.file = normalizeDiagnosticFilePath(fileText);
                diagnostic.location = normalizeBackendLocation(std::move(diagnostic.location));
                diagnostic.message = trimWhitespace(line.substr(fileContextPos + 2));
                return diagnostic;
            }
        }

        if (std::regex_match(line, match, locationContextWithColumnPattern) &&
            looksLikeSourceFilePath(trimWhitespace(match[1].str())))
        {
            return buildNote(match[1].str(), match[2].str(), match[3].str(), match[4].str());
        }

        if (std::regex_match(line, match, locationContextWithoutColumnPattern) &&
            looksLikeSourceFilePath(trimWhitespace(match[1].str())))
        {
            return buildNote(match[1].str(), match[2].str(), "", match[3].str());
        }

        return std::nullopt;
    }

    std::optional<BackendDiagnostic> parseStructuredBackendDiagnosticLine(std::string_view rawLine)
    {
        static const std::regex gccWithColumnPattern(
            R"(^(.*):([0-9]+):([0-9]+):\s*(fatal error|error|warning|note):\s*(.*)$)");
        static const std::regex gccWithoutColumnPattern(
            R"(^(.*):([0-9]+):\s*(fatal error|error|warning|note):\s*(.*)$)");
        static const std::regex msvcPattern(
            R"(^(.*)\(([0-9]+)(?:,([0-9]+))?\):\s*(fatal error|error|warning|note)(?:\s+([A-Za-z]+[0-9]+))?:\s*(.*)$)");
        static const std::regex toolSeverityPattern(
            R"(^(.*?)(?:\s*:\s*|\s+)(fatal error|error|warning|note)(?:\s+([A-Za-z]+[0-9]+))?:\s*(.*)$)");
        static const std::regex linkerToolPattern(
            R"(^(.*?(?:ld(?:\.exe)?|collect2|link(?:\.exe)?|LINK))(?:\s*:\s*|\s+)(.*)$)", std::regex::icase);

        const std::string line(rawLine);
        std::smatch match;

        if (std::regex_match(line, match, gccWithColumnPattern))
        {
            const BackendDiagnosticDomain domain = classifyBackendTool(match[1].str());
            return BackendDiagnostic{
                .severity = parseBackendSeverity(match[4].str()),
                .domain = domain == BackendDiagnosticDomain::Unknown ? BackendDiagnosticDomain::Compiler : domain,
                .location = buildBackendDiagnosticLocation(match[1].str(), match[2].str(), match[3].str()),
                .sourceLabel = {},
                .code = {},
                .message = normalizeBackendMessage(
                    domain == BackendDiagnosticDomain::Unknown ? BackendDiagnosticDomain::Compiler : domain,
                    match[5].str())};
        }

        if (std::regex_match(line, match, gccWithoutColumnPattern))
        {
            const BackendDiagnosticDomain domain = classifyBackendTool(match[1].str());
            return BackendDiagnostic{
                .severity = parseBackendSeverity(match[3].str()),
                .domain = domain == BackendDiagnosticDomain::Unknown ? BackendDiagnosticDomain::Compiler : domain,
                .location = buildBackendDiagnosticLocation(match[1].str(), match[2].str(), ""),
                .sourceLabel = {},
                .code = {},
                .message = normalizeBackendMessage(
                    domain == BackendDiagnosticDomain::Unknown ? BackendDiagnosticDomain::Compiler : domain,
                    match[4].str())};
        }

        if (std::regex_match(line, match, msvcPattern))
        {
            const BackendDiagnosticDomain domain = classifyBackendTool(match[1].str());
            return BackendDiagnostic{
                .severity = parseBackendSeverity(match[4].str()),
                .domain = domain == BackendDiagnosticDomain::Unknown ? BackendDiagnosticDomain::Compiler : domain,
                .location = buildBackendDiagnosticLocation(match[1].str(), match[2].str(), match[3].str()),
                .sourceLabel = {},
                .code = trimWhitespace(match[5].str()),
                .message = normalizeBackendMessage(
                    domain == BackendDiagnosticDomain::Unknown ? BackendDiagnosticDomain::Compiler : domain,
                    match[6].str())};
        }

        if (auto contextNote = parseBackendContextNoteLine(line); contextNote.has_value())
            return contextNote;

        if (std::regex_match(line, match, toolSeverityPattern))
        {
            const std::string toolText = trimWhitespace(match[1].str());
            const BackendDiagnosticDomain domain = classifyBackendTool(toolText);

            BackendDiagnostic diagnostic;
            diagnostic.severity = parseBackendSeverity(match[2].str());
            diagnostic.domain = domain;
            diagnostic.code = trimWhitespace(match[3].str());
            diagnostic.message = normalizeBackendMessage(domain, match[4].str());

            if (looksLikeSourceFilePath(toolText))
            {
                diagnostic.location.file = normalizeDiagnosticFilePath(toolText);
                diagnostic.location = normalizeBackendLocation(std::move(diagnostic.location));
            }
            else
                diagnostic.sourceLabel = backendDomainLabel(domain);

            return diagnostic;
        }

        if (std::regex_match(line, match, linkerToolPattern))
        {
            BackendDiagnostic diagnostic;
            diagnostic.severity = BackendDiagnosticSeverity::Error;
            diagnostic.domain = BackendDiagnosticDomain::Linker;
            diagnostic.sourceLabel = backendDomainLabel(BackendDiagnosticDomain::Linker);
            diagnostic.message = normalizeBackendMessage(BackendDiagnosticDomain::Linker, match[2].str());
            return diagnostic;
        }

        return std::nullopt;
    }

    std::optional<BackendDiagnostic> parseBackendDiagnosticLine(std::string_view rawLine)
    {
        // Template diagnostics and generated source excerpts can contain
        // unbounded physical lines. Recursive std::regex implementations
        // may overflow or exceed their complexity budget on those lines.
        // Keep them verbatim in the existing raw-output fallback instead.
        if (rawLine.size() > 2048)
            return std::nullopt;

        try
        {
            return parseStructuredBackendDiagnosticLine(rawLine);
        }
        catch (const std::regex_error&)
        {
            return std::nullopt;
        }
    }

    bool isIgnorableBackendOutputLine(std::string_view rawLine)
    {
        const std::string line = trimWhitespace(rawLine);
        if (line.empty())
            return true;

        if (line.starts_with("^") || line.starts_with("|") || line.starts_with("~"))
            return true;

        if (const size_t pipePos = line.find('|'); pipePos != std::string::npos)
        {
            bool allDigitsBeforePipe = pipePos > 0;
            for (size_t i = 0; i < pipePos; ++i)
            {
                if (!std::isspace(static_cast<unsigned char>(line[i])) &&
                    !std::isdigit(static_cast<unsigned char>(line[i])))
                {
                    allDigitsBeforePipe = false;
                    break;
                }
            }

            if (allDigitsBeforePipe)
                return true;
        }

        return line.find("In function") != std::string::npos || line.find("In member function") != std::string::npos ||
               line.find("required from") != std::string::npos || line == "compilation terminated.";
    }

    void logBackendDiagnostic(const BackendDiagnostic& diagnostic)
    {
        std::string message = diagnostic.message;
        if (!diagnostic.code.empty())
            message = diagnostic.code + ": " + message;

        const bool hasLocationLabel = diagnostic.location.hasFile();
        const bool isGeneratedSource = isGeneratedBackendFilePath(diagnostic.location.file);
        const bool isWioSource = isWioSourceFilePath(diagnostic.location.file);

        std::string label;
        if (hasLocationLabel)
        {
            if (isGeneratedSource)
            {
                label = "backend:generated-cpp";
                if (diagnostic.location.line != 0)
                {
                    label += ":" + std::to_string(diagnostic.location.line);
                    if (diagnostic.location.column != 0)
                        label += ":" + std::to_string(diagnostic.location.column);
                }
            }
            else
            {
                label = diagnostic.location.toDiagnosticString();
            }
        }
        else
        {
            label = !diagnostic.sourceLabel.empty() ? diagnostic.sourceLabel : backendDomainLabel(diagnostic.domain);
        }

        if (isGeneratedSource)
            message = "Generated C++ wrapper: " + message;
        else if (!isWioSource)
            message = backendDomainPrefix(diagnostic.domain) + ": " + message;

        switch (diagnostic.severity)
        {
        case BackendDiagnosticSeverity::Warning:
            Logger::get().addWarning("Warning [{}]: {}", label, message);
            break;
        case BackendDiagnosticSeverity::Note:
            Logger::get().getLogger().info("Note [{}]: {}", label, message);
            break;
        case BackendDiagnosticSeverity::Error:
            Logger::get().addError("Error [{}]: {}", label, message);
            break;
        }
    }

    std::string buildBackendFailureSummary(std::string_view fallbackSummary,
                                           const std::vector<BackendDiagnostic>& diagnostics)
    {
        if (diagnostics.empty())
            return std::string(fallbackSummary);

        bool sawGeneratedCompilerDiagnostic = false;
        int compilerCount = 0;
        int linkerCount = 0;
        int archiverCount = 0;

        for (const auto& diagnostic : diagnostics)
        {
            if (diagnostic.severity != BackendDiagnosticSeverity::Error)
                continue;

            switch (diagnostic.domain)
            {
            case BackendDiagnosticDomain::Compiler:
                ++compilerCount;
                if (isGeneratedBackendFilePath(diagnostic.location.file))
                    sawGeneratedCompilerDiagnostic = true;
                break;
            case BackendDiagnosticDomain::Linker:
                ++linkerCount;
                break;
            case BackendDiagnosticDomain::Archiver:
                ++archiverCount;
                break;
            case BackendDiagnosticDomain::Unknown:
                break;
            }
        }

        if (sawGeneratedCompilerDiagnostic)
            return "Generated C++ wrapper compilation failed";

        if (linkerCount > compilerCount && linkerCount >= archiverCount)
            return "Native linker failed";

        if (archiverCount > 0 && archiverCount >= compilerCount && archiverCount >= linkerCount)
            return "Native archiver failed";

        if (compilerCount > 0)
            return "Native C++ compiler failed";

        return std::string(fallbackSummary);
    }

    void reportBackendCommandFailure(std::string_view summary, int exitCode, const std::string& output,
                                     std::string_view command)
    {
        std::vector<BackendDiagnostic> diagnostics;
        diagnostics.reserve(8);

        for (const auto& line : splitLines(output))
        {
            if (auto diagnostic = parseBackendDiagnosticLine(line); diagnostic.has_value())
                diagnostics.push_back(std::move(*diagnostic));
        }

        const bool hasSpecificDiagnostics =
            std::ranges::any_of(diagnostics, [](const BackendDiagnostic& diagnostic)
                                { return !isGenericBackendSummaryMessage(diagnostic.message); });

        for (const auto& diagnostic : diagnostics)
        {
            if (hasSpecificDiagnostics && isGenericBackendSummaryMessage(diagnostic.message))
                continue;

            logBackendDiagnostic(diagnostic);
        }

        const bool emittedStructuredDiagnostics = !diagnostics.empty();
        const std::string trimmedOutput = trimWhitespace(output);
        if (!emittedStructuredDiagnostics)
        {
            if (!trimWhitespace(command).empty())
                WIO_LOG_INFO("Backend command:\n{}", command);

            if (trimmedOutput.empty())
                WIO_LOG_FATAL("{} with code: {}", summary, exitCode);
            else
                WIO_LOG_FATAL("{} with code: {}\n{}", summary, exitCode, trimmedOutput);
            return;
        }

        std::vector<std::string> extraLines;
        for (const auto& line : splitLines(output))
        {
            if (parseBackendDiagnosticLine(line).has_value() || isIgnorableBackendOutputLine(line))
                continue;

            extraLines.push_back(trimWhitespace(line));
        }

        if (!extraLines.empty())
        {
            std::string extraContext;
            for (const auto& line : extraLines)
            {
                if (!extraContext.empty())
                    extraContext += "\n";
                extraContext += line;
            }
            WIO_LOG_INFO("Backend context:\n{}", extraContext);
        }

        if (!trimWhitespace(command).empty())
            WIO_LOG_INFO("Backend command:\n{}", command);

        WIO_LOG_FATAL("{} with code: {}", buildBackendFailureSummary(summary, diagnostics), exitCode);
    }

} // namespace wio::driver::detail
