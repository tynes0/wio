#include "wio/driver/native_compiler.h"
#include "native_support.h"
#include "detail/owned_process.h"
#include "wio/common/filesystem/filesystem.h"
#include "wio/common/filesystem/backend_workspace.h"
#include "wio/common/logger.h"
#include "wio/common/profiling.h"
#include "std_serialization.h"
#include <algorithm>
#include <cctype>
#include <sstream>

namespace wio::driver
{
    using namespace detail;

    std::string NativeCompilerDriver::describeToolchain(const std::filesystem::path& compiler)
    {
        const auto target = runCommandCaptureOutput(quotePath(compiler) + " -dumpmachine");
        const auto version = runCommandCaptureOutput(quotePath(compiler) + " --version");
        if (target.exitCode != 0 || version.exitCode != 0)
        {
            throw std::runtime_error("Cannot query the selected native backend compiler: " +
                                     filesystem::toUtf8(compiler));
        }

        auto triple = normalizeLowercase(target.output);
        while (!triple.empty() && std::isspace(static_cast<unsigned char>(triple.back())))
        {
            triple.pop_back();
        }

        if (triple.empty() || triple.find_first_of("\r\n\t ") != std::string::npos)
        {
            throw std::runtime_error("Native backend returned an invalid target triple.");
        }

        const auto banner = normalizeLowercase(version.output);
        std::string family = "unknown";
        if (banner.find("clang") != std::string::npos)
        {
            family = "clang";
        }
        else if (banner.find("gcc") != std::string::npos || banner.find("g++") != std::string::npos ||
                 banner.find("free software foundation") != std::string::npos)
        {
            family = "gcc";
        }

        std::string platform = "unknown";
        if (triple.find("mingw") != std::string::npos || triple.find("windows") != std::string::npos)
        {
            platform = "windows";
        }
        else if (triple.find("darwin") != std::string::npos || triple.find("apple") != std::string::npos)
        {
            platform = "macos";
        }
        else if (triple.find("linux") != std::string::npos)
        {
            platform = "linux";
        }

        std::string architecture = "unknown";
        if (triple.starts_with("x86_64") || triple.starts_with("amd64"))
        {
            architecture = "x64";
        }
        else if (triple.starts_with("aarch64") || triple.starts_with("arm64"))
        {
            architecture = "arm64";
        }
        else if (triple.starts_with("i386") || triple.starts_with("i486") ||
                 triple.starts_with("i586") || triple.starts_with("i686"))
        {
            architecture = "x86";
        }
        else if (triple.starts_with("arm"))
        {
            architecture = "arm32";
        }

        using runtime::std_serialization::JsonQuote;
        return "{\"schemaVersion\":1,\"compiler\":" + JsonQuote(filesystem::toUtf8(compiler)) +
               ",\"target\":" + JsonQuote(triple) + ",\"toolchain\":" + JsonQuote(family) +
               ",\"platform\":" + JsonQuote(platform) + ",\"architecture\":" + JsonQuote(architecture) + "}";
    }

    int NativeCompilerDriver::build(const NativeBuildRequest& request, NativeBuildState& state) const
    {

        const auto& runtimeIncludeDir = request.runtimeIncludeDir;
        const auto& sdkIncludeDir = request.sdkIncludeDir;
        const auto& runtimeLibraryPath = request.runtimeLibraryPath;
        const auto& outputPath = request.outputPath;
        const auto& cppPath = request.cppPath;
        const auto& systemIncludeDirs = request.systemIncludeDirs;
        const auto& includeDirs = request.includeDirs;
        const auto& linkDirs = request.linkDirs;
        const auto& linkLibraries = request.linkLibraries;
        const auto& backendArgs = request.backendArgs;
        const auto& cacheDirectory = request.cacheDirectory;
        const auto& nativeDependenciesOutputPath = request.dependenciesOutput;
        const auto& nativeRequirementsOutputPath = request.requirementsOutput;
        const auto& bytecodeOutputPath = request.bytecodeOutput;
        const bool forceAdapter = request.forceRebuild;
        auto& adapterCache = state.adapterCache;
        auto& nativeCohort = state.cohort;
        auto& buildWork = state.work;
        auto& nativeRequirementsSha256 = state.requirementsSha256;
        auto& nativeDependencies = state.dependencies;
        auto& cppSourceKey = state.cppSourceKey;
        auto& cppCode = state.cppCode;
        const bool cppSourceReused = state.cppSourceReused;
        auto& nativeArtifactReused = state.artifactReused;
        common::profiling::Scope nativeBackendScope("Backend.NativeCompiler");
        if (runtimeIncludeDir.empty() || !std::filesystem::exists(runtimeIncludeDir))
        {
            WIO_LOG_FATAL("Runtime headers were not found. Expected directory: {}",
                          filesystem::toUtf8(runtimeIncludeDir));
            return EXIT_FAILURE;
        }

        if (sdkIncludeDir.empty() || !std::filesystem::exists(sdkIncludeDir))
        {
            WIO_LOG_FATAL("SDK headers were not found. Expected directory: {}", filesystem::toUtf8(sdkIncludeDir));
            return EXIT_FAILURE;
        }

        if ((request.target == BuildTarget::Executable || request.target == BuildTarget::SharedLibrary) &&
            (runtimeLibraryPath.empty() || !std::filesystem::exists(runtimeLibraryPath)))
        {
            WIO_LOG_FATAL("Runtime library was not found. Expected file: {}", filesystem::toUtf8(runtimeLibraryPath));
            return EXIT_FAILURE;
        }

        if (request.run && request.target != BuildTarget::Executable)
        {
            WIO_LOG_FATAL("--run is only supported when --target exe is active.");
            return EXIT_FAILURE;
        }

        std::filesystem::create_directories(outputPath.parent_path());

        const std::filesystem::path backendCompilerPath = request.compiler;
        const std::string backendCompiler = filesystem::toUtf8(backendCompilerPath);
        filesystem::BackendWorkspace backendWorkspace;
        const auto nativeArtifact = backendWorkspace.file("artifact");
        int exitCode = EXIT_SUCCESS;

        if (request.target == BuildTarget::StaticLibrary)
        {
            std::vector<std::string> backendSourceFiles;
            std::vector<std::string> backendCompilerArgs;
            for (const auto& backendArg : backendArgs)
            {
                if (isSourceFilePath(backendArg))
                    backendSourceFiles.push_back(backendArg);
                else
                    backendCompilerArgs.push_back(backendArg);
            }

            std::vector<std::filesystem::path> objectFiles;
            objectFiles.reserve(1 + backendSourceFiles.size());

            auto compileObject = [&](const std::filesystem::path& inputPath, size_t index) -> CommandResult
            {
                std::filesystem::path objectPath = backendWorkspace.file("object", index);
                objectFiles.push_back(objectPath);

                std::stringstream compileCmd;
                compileCmd << quoteCommand(backendCompiler);
                compileCmd << " -std=c++20 -c ";
#if defined(_WIN32)
                if (backendCompilerLooksGnuLike(backendCompiler))
                    compileCmd << "-Wa,-mbig-obj ";
#endif
                compileCmd << quotePath(inputPath);
                appendIncludeDirectories(compileCmd, systemIncludeDirs);
                appendIncludeDirectories(compileCmd, includeDirs);
                appendBackendArguments(compileCmd, backendCompilerArgs);
                compileCmd << " -o " << quotePath(objectPath);

                return runCommandCaptureOutput(compileCmd.str(), {backendCompilerPath.parent_path()});
            };

            CommandResult compileResult = compileObject(cppPath, 0);
            exitCode = compileResult.exitCode;
            if (exitCode == 0)
            {
                for (size_t i = 0; i < backendSourceFiles.size(); ++i)
                {
                    compileResult = compileObject(filesystem::fromUtf8(backendSourceFiles[i]), i + 1);
                    exitCode = compileResult.exitCode;
                    if (exitCode != 0)
                        break;
                }
            }

            if (exitCode != 0)
            {
                reportBackendCommandFailure("Backend object compilation failed", exitCode, compileResult.output,
                                            compileResult.command);
                return EXIT_FAILURE;
            }

            std::stringstream archiveCmd;
            archiveCmd << quoteCommand(filesystem::toUtf8(request.archiver));
            archiveCmd << " rcs " << quotePath(nativeArtifact);
            for (const auto& objectFile : objectFiles)
                archiveCmd << " " << quotePath(objectFile);

            const std::filesystem::path backendArchiverPath = request.archiver;
            const CommandResult archiveResult =
                runCommandCaptureOutput(archiveCmd.str(), {backendArchiverPath.parent_path()});
            exitCode = archiveResult.exitCode;
            if (exitCode != 0)
            {
                reportBackendCommandFailure("Static library archive creation failed", exitCode, archiveResult.output,
                                            archiveResult.command);
                return EXIT_FAILURE;
            }
        }
        else
        {
            std::unique_ptr<codegen::NativeDependencySnapshot> dependencies;
            const auto runNativeProbe = [&](const std::vector<std::string>& arguments)
            {
                const bool preprocessing = std::ranges::find(arguments, "-E") != arguments.end();
                common::profiling::Scope probeScope(preprocessing ? "Native.PreprocessProbe" : "Native.ToolchainProbe");
                if (preprocessing)
                    ++buildWork.preprocessingInvocations;
                else
                    ++buildWork.toolchainQueryInvocations;
                std::stringstream command;
                command << quoteCommand(arguments.front());
                appendBackendArguments(command, {arguments.begin() + 1, arguments.end()});
                const auto result = runCommandCaptureOutput(command.str(), {backendCompilerPath.parent_path()});
                return codegen::NativeProbeResult{result.exitCode, result.output};
            };
            codegen::NativeDependencyConfig dependencyConfig;
            std::vector<std::filesystem::path> nativeObjects;
            const auto overwritesDependencyInput = [&](const codegen::NativeDependencySnapshot& snapshot)
            {
                std::vector<std::filesystem::path> destinations;
                if (!nativeDependenciesOutputPath.empty())
                    destinations.push_back(nativeDependenciesOutputPath);
                if (!nativeRequirementsOutputPath.empty())
                    destinations.push_back(nativeRequirementsOutputPath);
                if (adapterCache)
                    for (const auto name : codegen::NativeAdapterCache::ownedFiles)
                        destinations.push_back(adapterCache->directory() / name);
                return snapshot.containsAnyInput(destinations);
            };
            if (!cacheDirectory.empty())
            {

                nativeCohort =
                    std::make_unique<codegen::NativeBuildCohort>(request.cohortOutput, outputPath.filename());
            }
            if (!nativeDependenciesOutputPath.empty())
            {
                codegen::NativeDependencyConfig config;
                config.compiler = backendCompilerPath;
                config.generator = request.generator;
                config.generatedSource = cppPath;
                config.requirementsSha256 = nativeRequirementsSha256;
                config.version = request.version;
                config.target = buildTargetToString(request.target);
                config.enableCache = adapterCache != nullptr;
                config.compileArguments = {"-std=c++20", "-shared"};
#ifndef _WIN32
                config.compileArguments.push_back("-fPIC");
                config.compileArguments.push_back("-pthread");
#else
                if (backendCompilerLooksGnuLike(backendCompiler))
                    config.compileArguments.push_back("-Wa,-mbig-obj");
#endif
                for (const auto& path : systemIncludeDirs)
                    config.compileArguments.push_back("-I" + filesystem::toUtf8(path));
                for (const auto& path : includeDirs)
                    config.compileArguments.push_back("-I" + path);
                for (const auto& arg : backendArgs)
                {
                    if (isSourceFilePath(arg))
                        config.sources.push_back(filesystem::fromUtf8(arg));
                    else
                        config.compileArguments.push_back(arg);
                }
                config.linkArguments = backendArgs;
                for (const auto& dir : linkDirs)
                    config.linkArguments.push_back("-L" + dir);
                for (const auto& library : linkLibraries)
                {
                    config.linkArguments.push_back(
                        library.starts_with('-') || isLibraryFilePath(library) ? library : "-l" + library);
                    const auto path = filesystem::fromUtf8(library);
                    if (path.is_absolute())
                        config.explicitInputs.push_back(path);
                }
                config.explicitInputs.push_back(runtimeLibraryPath);
                config.linkArguments.push_back(filesystem::toUtf8(runtimeLibraryPath));
#ifdef _WIN32
                if (backendCompilerLooksGnuLike(backendCompiler))
                    config.linkArguments.insert(config.linkArguments.end(), {"-lws2_32", "-lshell32"});
#else
                config.linkArguments.push_back("-pthread");
#ifdef __APPLE__
                config.linkArguments.insert(
                    config.linkArguments.end(),
                    {"-Xlinker", "-install_name", "-Xlinker", "@rpath/" + filesystem::toUtf8(outputPath.filename())});
#endif
#endif
                if (adapterCache)
                {
                    for (std::size_t i = 0; i <= config.sources.size(); ++i)
                        nativeObjects.push_back(backendWorkspace.file("cached-object", i));
                    config.derivedObjects = nativeObjects;
                }
                dependencyConfig = config;
                dependencies = std::make_unique<codegen::NativeDependencySnapshot>(std::move(config), runNativeProbe);
                dependencies->captureBeforeBuild();
                if (overwritesDependencyInput(*dependencies))
                {
                    WIO_LOG_FATAL("Native reports/cache must not overwrite native source, header, library or "
                                  "toolchain inputs.");
                    return EXIT_FAILURE;
                }
            }
            const auto captureArguments =
                dependencies ? dependencies->linkerCaptureArguments() : std::vector<std::string>{};
            const std::string adapterKey = dependencies ? dependencies->cacheKey() : std::string{};
            const bool cacheHit = adapterCache && !forceAdapter && adapterCache->restore(adapterKey, nativeArtifact);
            nativeArtifactReused = cacheHit;
            if (cacheHit)
                WIO_LOG_INFO("Native adapter cache: hit (no native compilation or link).");
            else if (adapterCache)
                WIO_LOG_INFO("Native adapter cache: {}.",
                             adapterKey.empty() ? "bypass (unclassified dependencies)" : "miss");
            const bool separateObjects = adapterCache && !adapterKey.empty();
            if (!cacheHit && separateObjects)
            {
                auto sources = dependencyConfig.sources;
                sources.insert(sources.begin(), cppPath);
                for (std::size_t i = 0; i < sources.size(); ++i)
                {
                    std::stringstream objectCommand;
                    objectCommand << quoteCommand(backendCompiler) << " -c ";
                    appendBackendArguments(objectCommand, dependencyConfig.compileArguments);
                    objectCommand << ' ' << quotePath(sources[i]) << " -o " << quotePath(nativeObjects[i]);
                    ++buildWork.objectCompilationInvocations;
                    const auto compiled =
                        runCommandCaptureOutput(objectCommand.str(), {backendCompilerPath.parent_path()});
                    if (compiled.exitCode != 0)
                    {
                        reportBackendCommandFailure("Backend object compilation failed", compiled.exitCode,
                                                    compiled.output, compiled.command);
                        return EXIT_FAILURE;
                    }
                }
            }
            std::stringstream cmd;
            cmd << quoteCommand(backendCompiler);
            cmd << " -std=c++20 ";

#if defined(_WIN32)
            // Generated Wio translation units can legitimately exceed the
            // classic PE/COFF section limit. MinGW's big-object mode keeps
            // large applications buildable without changing user code.
            if (backendCompilerLooksGnuLike(backendCompiler))
                cmd << "-Wa,-mbig-obj ";
#endif

            if (request.target == BuildTarget::SharedLibrary)
            {
#ifndef _WIN32
                cmd << "-fPIC ";
#endif
                cmd << "-shared ";
#if defined(__APPLE__)
                // The temporary workspace name must not become the
                // Mach-O library identity seen by native consumers.
                cmd << "-Xlinker -install_name -Xlinker "
                    << quoteCommand("@rpath/" + filesystem::toUtf8(outputPath.filename())) << " ";
#endif
            }

#if defined(_WIN32)
            if (request.target == BuildTarget::Executable && backendCompilerLooksGnuLike(backendCompiler))
                cmd << "-static ";
#endif

            cmd << quotePath(separateObjects ? nativeObjects.front() : cppPath);
            appendIncludeDirectories(cmd, systemIncludeDirs);
            appendIncludeDirectories(cmd, includeDirs);
            if (separateObjects)
            {
                std::size_t object = 1;
                for (const auto& argument : backendArgs)
                    if (isSourceFilePath(argument))
                        cmd << ' ' << quotePath(nativeObjects[object++]);
                    else
                        appendBackendArguments(cmd, {argument});
            }
            else
                appendBackendArguments(cmd, backendArgs);
            appendLinkDirectories(cmd, linkDirs);
            appendLinkLibraries(cmd, linkLibraries);
            cmd << " " << quotePath(runtimeLibraryPath);
#if defined(_WIN32)
            if (backendCompilerLooksGnuLike(backendCompiler))
                cmd << " -lws2_32 -lshell32";
#else
            cmd << " -pthread";
#endif
            appendBackendArguments(cmd, captureArguments);
            cmd << " -o " << quotePath(nativeArtifact);

            CommandResult backendResult{0, {}, {}};
            if (!cacheHit)
            {
                if (separateObjects)
                    ++buildWork.linkInvocations;
                else
                    ++buildWork.compileLinkInvocations;
                backendResult = runCommandCaptureOutput(cmd.str(), {backendCompilerPath.parent_path()});
            }
            exitCode = backendResult.exitCode;

            if (exitCode != 0)
            {
                reportBackendCommandFailure("Backend compilation failed", exitCode, backendResult.output,
                                            backendResult.command);
                return EXIT_FAILURE;
            }
            if (dependencies)
            {
                if (adapterCache && !adapterKey.empty())
                {
                    codegen::NativeDependencySnapshot current(dependencyConfig, runNativeProbe);
                    current.captureBeforeBuild();
                    static_cast<void>(current.linkerCaptureArguments());
                    if (current.cacheKey() != adapterKey)
                    {
                        WIO_LOG_FATAL("Native dependency context changed during build; retry without modifying "
                                      "build inputs.");
                        return EXIT_FAILURE;
                    }
                    dependencies->captureAfterBuild(nativeArtifact, cacheHit, current);
                }
                else
                    dependencies->captureAfterBuild(nativeArtifact, cacheHit);
                if (overwritesDependencyInput(*dependencies))
                {
                    WIO_LOG_FATAL("Native reports/cache must not overwrite linker inputs.");
                    return EXIT_FAILURE;
                }
                if (adapterCache && !adapterKey.empty() && !cacheHit && dependencies->cacheKey() == adapterKey)
                {
                    try
                    {
                        adapterCache->store(adapterKey, nativeArtifact);
                    }
                    catch (const std::exception& error)
                    {
                        WIO_LOG_WARN("Native adapter cache was not updated: {}", error.what());
                    }
                }
                dependencies->setCacheStatus(!adapterCache        ? cacheDirectory.empty() ? "disabled" : "unavailable"
                                             : cacheHit           ? "hit"
                                             : adapterKey.empty() ? "bypass"
                                                                  : "miss");
                if (adapterCache && !cppSourceReused && !cppSourceKey.empty())
                {
                    try
                    {
                        adapterCache->storeSource(cppSourceKey, cppCode);
                    }
                    catch (const std::exception& error)
                    {
                        WIO_LOG_WARN("Native adapter C++ cache was not updated: {}", error.what());
                    }
                }
                dependencies->setBuildWork(buildWork);
                nativeDependencies = dependencies->toJson();
            }
        }

        if (process_control::cancelled())
            return 130;

        if (nativeCohort)
            nativeCohort->stage(nativeArtifact, state.bytecodeStagingPath);

        // Copy through native filesystem APIs, then publish from the
        // destination filesystem atomically. This also keeps a failed
        // static archive rebuild from corrupting the previous archive.
        filesystem::BackendWorkspace publicationWorkspace(outputPath.parent_path());
        const auto stagingOutputPath = publicationWorkspace.file("artifact");
        std::error_code copyError;
        std::filesystem::copy_file(filesystem::operationPath(nativeArtifact),
                                   filesystem::operationPath(stagingOutputPath), copyError);
        if (copyError)
        {
            WIO_LOG_FATAL("Generated backend output could not be staged for '{}': {}", filesystem::toUtf8(outputPath),
                          copyError.message());
            return EXIT_FAILURE;
        }
        std::string replaceError;
        if (process_control::cancelled())
            return 130;
        if (!replaceBackendOutputWithRetry(stagingOutputPath, outputPath, replaceError))
        {
            std::error_code cleanupError;
            std::filesystem::remove(stagingOutputPath, cleanupError);
            WIO_LOG_FATAL("Generated backend output could not replace '{}': {}", filesystem::toUtf8(outputPath),
                          replaceError);
            return EXIT_FAILURE;
        }

        WIO_LOG_INFO("{} backend output: {}", nativeArtifactReused ? "Reused" : "Generated",
                     pathToDisplayString(outputPath));

        if (request.run)
        {
            WIO_LOG_INFO("Running {} ...", filesystem::toUtf8(outputPath.filename()));

            const int runExitCode = runExecutable(outputPath, request.runArguments);
            if (runExitCode != 0)
            {
                WIO_LOG_WARN("Program exited with code: {}", runExitCode);
                return runExitCode;
            }
        }

        return EXIT_SUCCESS;
    }
} // namespace wio::driver
