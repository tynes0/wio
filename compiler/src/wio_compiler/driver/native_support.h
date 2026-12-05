#pragma once

#include "wio/common/build_target.h"
#include "wio/common/exception.h"

#include <filesystem>
#include <cstdlib>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace wio::driver::detail
{
    struct CommandResult
    {
        int exitCode = EXIT_FAILURE;
        std::string output;
        std::string command;
    };

    std::filesystem::path makeBackendStagingPath(const std::filesystem::path& outputPath);
    bool replaceBackendOutputWithRetry(const std::filesystem::path& stagingPath,
                                       const std::filesystem::path& outputPath, std::string& errorMessage);
    std::string normalizeLowercase(std::string value);
    bool isSourceFilePath(std::string_view value);
    std::string buildTargetToString(BuildTarget target);
    bool backendCompilerLooksGnuLike(std::string_view compilerText);
    std::string quotePath(const std::filesystem::path& path);
    std::string pathToDisplayString(const std::filesystem::path& path);
    std::string quoteCommand(const std::string& value);
    int runExecutable(const std::filesystem::path& path, const std::vector<std::string>& arguments);
    bool isLibraryFilePath(std::string_view value);
    std::vector<std::string> normalizeDirectoryArguments(const std::vector<std::string>& values, bool linker = false);
    std::vector<std::string> normalizeBackendArguments(const std::vector<std::string>& values);
    std::vector<std::string> normalizeLinkLibraries(const std::vector<std::string>& values);
    void appendBackendArguments(std::stringstream& command, const std::vector<std::string>& arguments);
    void appendIncludeDirectories(std::stringstream& command, const std::vector<std::string>& directories);
    void appendIncludeDirectories(std::stringstream& command, const std::vector<std::filesystem::path>& directories);
    void appendLinkDirectories(std::stringstream& command, const std::vector<std::string>& directories);
    void appendLinkLibraries(std::stringstream& command, const std::vector<std::string>& libraries);
    CommandResult runCommandCaptureOutput(const std::string& command,
                                          const std::vector<std::filesystem::path>& extraPathEntries = {});
    std::string normalizeUserFacingExceptionMessage(std::string_view message);
    void logPlainDiagnosticError(std::string_view label, std::string_view message);
    void logCompilerExceptionDiagnostic(const common::ExceptionWithLocation& exception);
    void logCompilerExceptionDiagnostic(const common::Exception& exception, std::string_view label = "compiler");
    void reportBackendCommandFailure(std::string_view summary, int exitCode, const std::string& output,
                                     std::string_view command = {});
} // namespace wio::driver::detail
