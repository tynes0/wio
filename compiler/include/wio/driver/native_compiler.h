#pragma once

#include "wio/common/build_target.h"
#include "wio/codegen/native_adapter_cache.h"
#include "wio/codegen/native_dependency_snapshot.h"

#include <memory>

namespace wio::driver
{
    struct NativeBuildRequest
    {
        BuildTarget target = BuildTarget::Executable;
        std::filesystem::path compiler;
        std::filesystem::path archiver;
        std::filesystem::path generator;
        std::string version;
        std::filesystem::path cppPath;
        std::filesystem::path outputPath;
        std::filesystem::path runtimeIncludeDir;
        std::filesystem::path sdkIncludeDir;
        std::filesystem::path runtimeLibraryPath;
        std::vector<std::filesystem::path> systemIncludeDirs;
        std::vector<std::string> includeDirs;
        std::vector<std::string> linkDirs;
        std::vector<std::string> linkLibraries;
        std::vector<std::string> backendArgs;
        std::filesystem::path requirementsOutput;
        std::filesystem::path dependenciesOutput;
        std::filesystem::path bytecodeOutput;
        std::filesystem::path cohortOutput;
        std::string cacheDirectory;
        bool forceRebuild = false;
        bool run = false;
        std::vector<std::string> runArguments;
    };

    // Explicit transaction state shared with source-cache/sidecar orchestration.
    // Keep it alive through report/sidecar publication and cohort commit.
    struct NativeBuildState
    {
        std::unique_ptr<codegen::NativeAdapterCache> adapterCache;
        std::unique_ptr<codegen::NativeBuildCohort> cohort;
        codegen::NativeBuildWork work;
        std::string requirementsSha256;
        std::string dependencies;
        std::string cppSourceKey;
        std::string cppCode;
        std::filesystem::path bytecodeStagingPath;
        bool cppSourceReused = false;
        bool artifactReused = false;
    };

    class NativeCompilerDriver final
    {
    public:
        // Read-only ABI/target query for manifest constraints. Uses the exact
        // compiler selected by the caller, without creating build outputs.
        [[nodiscard]] static std::string describeToolchain(const std::filesystem::path& compiler);

        // Compile/archive/link/stage only. No parsing, semantic analysis, WIR,
        // code generation, manifest discovery or global CLI flag access.
        [[nodiscard]] int build(const NativeBuildRequest& request, NativeBuildState& state) const;
    };
} // namespace wio::driver
