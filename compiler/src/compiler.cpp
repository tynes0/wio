#include "compiler.h"
#include "wio/driver/native_compiler.h"
#include "wio_compiler/driver/native_support.h"

#include "wio/ast/attribute_contract.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <argonaut.h>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <sys/wait.h>
#include <unistd.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "wio/codegen/cpp_generator.h"
#include "wio/codegen/wir_cpp_backend.h"
#include "wio/codegen/wir_native_requirements.h"
#include "wio/codegen/native_dependency_snapshot.h"
#include "wio/codegen/native_adapter_cache.h"
#include "wio/bytecode/codec.h"
#include "wio/bytecode/compiler.h"
#include "wio/bytecode/disassembler.h"
#include "wio/bytecode/verifier.h"
#include "wio/common/exception.h"
#include "wio/common/filesystem/filesystem.h"
#include "wio/common/filesystem/backend_workspace.h"
#include "wio/common/logger.h"
#include "wio/common/profiling.h"
#include "wio/lexer/lexer.h"
#include "wio/parser/parser.h"
#include "wio/sema/analyzer.h"
#include "wio/frontend/session.h"
#include "wio/frontend/source_packages.h"
#include "wio/pipeline/compiler_pipeline.h"
#include "wio/wir/lowered_ir_printer.h"
#include "wio/wir/lowering_pipeline.h"
#include "wio/wir/typed_ir_builder.h"
#include "wio/wir/typed_ir_printer.h"
#include "wio/wir/typed_ir_verifier.h"

namespace wio
{
    struct RequiredCppHeader
    {
        std::string header;
        common::Location location;
        std::filesystem::path sourcePath;
        std::string origin;
    };

    struct AppData
    {
        std::filesystem::path basePath;
        std::filesystem::path executablePath;
        CompilerFlags flags;
        Argonaut::Parser argParser;
        std::unordered_set<std::string> loadedModules;
        std::unordered_map<std::string, std::optional<std::filesystem::path>> resolvedModulePaths;
        std::unordered_map<std::string, std::vector<std::string>> moduleExportedSymbols;
        std::unordered_map<std::string, bool> moduleDeclaresTopLevelRealms;
        frontend::SourcePackages sourcePackages;
        std::vector<RequiredCppHeader> requiredCppHeaders;
        BuildTarget buildTarget = BuildTarget::Executable;
        std::string cppBackend = "wir";
        bool nativeToolchainInfo = false;
    };

    namespace
    {
        AppData gAppData;
        using namespace driver::detail;

        template <class... Args>
        void writeCliData(const std::string& format, Args&&... args)
        {
            filesystem::writeStdout(common::formatString(format, std::forward<Args>(args)...) + "\n");
        }

        [[noreturn]] void exitWithCliError(std::string_view message)
        {
            logPlainDiagnosticError("cli", message);
            // NOLINTNEXTLINE(concurrency-mt-unsafe)
            exit(2);
        }

        std::filesystem::path getCompileTimeDefaultRootDir()
        {
#ifdef WIO_DEFAULT_ROOT_DIR
            return filesystem::fromUtf8(WIO_DEFAULT_ROOT_DIR);
#else
            return {};
#endif
        }

        std::optional<std::filesystem::path> tryGetEnvironmentToolchainRoot()
        {
            const char* envNames[] = {"WIO_ROOT", "WIO_HOME"};
            for (const char* envName : envNames)
            {
                const char* rawValue = std::getenv(envName);
                if (rawValue == nullptr || *rawValue == '\0')
                    continue;

                std::filesystem::path candidate =
                    std::filesystem::absolute(filesystem::fromUtf8(rawValue)).make_preferred();
                std::error_code ec;
                if (std::filesystem::exists(candidate, ec) && !ec)
                    return candidate;
            }

            return std::nullopt;
        }

        std::optional<std::filesystem::path> tryGetExecutablePathFromSystem()
        {
#if defined(_WIN32)
            std::wstring buffer(MAX_PATH, L'\0');
            for (;;)
            {
                const DWORD copiedLength =
                    GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
                if (copiedLength == 0)
                    return std::nullopt;

                if (copiedLength < buffer.size())
                {
                    buffer.resize(copiedLength);
                    return std::filesystem::path(buffer).make_preferred();
                }

                buffer.resize(buffer.size() * 2);
            }
#elif defined(__APPLE__)
            std::uint32_t bufferSize = 0;
            if (_NSGetExecutablePath(nullptr, &bufferSize) != -1 || bufferSize == 0)
                return std::nullopt;

            std::string buffer(bufferSize, '\0');
            if (_NSGetExecutablePath(buffer.data(), &bufferSize) != 0)
                return std::nullopt;

            return std::filesystem::weakly_canonical(std::filesystem::path(buffer.c_str())).make_preferred();
#else
            std::vector<char> buffer(1024, '\0');
            for (;;)
            {
                const ssize_t copiedLength = ::readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
                if (copiedLength < 0)
                    return std::nullopt;

                if (static_cast<size_t>(copiedLength) < buffer.size() - 1)
                {
                    buffer[static_cast<size_t>(copiedLength)] = '\0';
                    return std::filesystem::path(buffer.data()).make_preferred();
                }

                buffer.resize(buffer.size() * 2);
            }
#endif
        }

        std::filesystem::path getExecutablePath()
        {
            if (!gAppData.executablePath.empty())
                return gAppData.executablePath;

            if (auto detectedPath = tryGetExecutablePathFromSystem(); detectedPath.has_value())
                return detectedPath->make_preferred();

            return {};
        }

        std::vector<std::filesystem::path> getToolchainRootCandidates()
        {
            std::vector<std::filesystem::path> candidates;

            auto appendCandidate = [&](const std::filesystem::path& candidate)
            {
                if (candidate.empty())
                    return;

                std::filesystem::path absoluteCandidate = std::filesystem::absolute(candidate).make_preferred();
                if (std::ranges::find(candidates, absoluteCandidate) == candidates.end())
                    candidates.push_back(std::move(absoluteCandidate));
            };

            if (const std::filesystem::path executablePath = getExecutablePath(); !executablePath.empty())
            {
                const std::filesystem::path executableDir = executablePath.parent_path();
                appendCandidate(executableDir);
                appendCandidate(executableDir.parent_path());
                appendCandidate(executableDir.parent_path().parent_path());
            }

            if (auto envRoot = tryGetEnvironmentToolchainRoot(); envRoot.has_value())
                appendCandidate(*envRoot);

            appendCandidate(getCompileTimeDefaultRootDir());
            return candidates;
        }

        std::filesystem::path resolveToolchainDirectory(const std::filesystem::path& compiledPath,
                                                        std::initializer_list<std::filesystem::path> relativeCandidates)
        {
            auto tryCandidate = [](const std::filesystem::path& candidate) -> std::optional<std::filesystem::path>
            {
                if (candidate.empty())
                    return std::nullopt;

                std::error_code ec;
                if (std::filesystem::exists(candidate, ec) && !ec && std::filesystem::is_directory(candidate, ec) &&
                    !ec)
                {
                    return std::filesystem::absolute(candidate).make_preferred();
                }

                return std::nullopt;
            };

            for (const auto& rootCandidate : getToolchainRootCandidates())
            {
                for (const auto& relativeCandidate : relativeCandidates)
                {
                    if (auto resolved = tryCandidate((rootCandidate / relativeCandidate).make_preferred());
                        resolved.has_value())
                        return *resolved;
                }
            }

            if (auto resolved = tryCandidate(compiledPath); resolved.has_value())
                return *resolved;

            return {};
        }

        std::filesystem::path resolveToolchainFile(const std::filesystem::path& compiledPath,
                                                   std::initializer_list<std::filesystem::path> relativeCandidates)
        {
            auto tryCandidate = [](const std::filesystem::path& candidate) -> std::optional<std::filesystem::path>
            {
                if (candidate.empty())
                    return std::nullopt;

                std::error_code ec;
                if (std::filesystem::exists(candidate, ec) && !ec && std::filesystem::is_regular_file(candidate, ec) &&
                    !ec)
                {
                    return std::filesystem::absolute(candidate).make_preferred();
                }

                return std::nullopt;
            };

            for (const auto& rootCandidate : getToolchainRootCandidates())
            {
                for (const auto& relativeCandidate : relativeCandidates)
                {
                    if (auto resolved = tryCandidate((rootCandidate / relativeCandidate).make_preferred());
                        resolved.has_value())
                        return *resolved;
                }
            }

            if (auto resolved = tryCandidate(compiledPath); resolved.has_value())
                return *resolved;

            return {};
        }

        std::filesystem::path getRuntimeIncludeDir()
        {
            return resolveToolchainDirectory(
#ifdef WIO_RUNTIME_INCLUDE_DIR
                filesystem::fromUtf8(WIO_RUNTIME_INCLUDE_DIR),
#else
                std::filesystem::path{},
#endif
                {std::filesystem::path("runtime") / "include"});
        }

        std::filesystem::path getSdkIncludeDir()
        {
            return resolveToolchainDirectory(
#ifdef WIO_SDK_INCLUDE_DIR
                filesystem::fromUtf8(WIO_SDK_INCLUDE_DIR),
#else
                std::filesystem::path{},
#endif
                {std::filesystem::path("sdk") / "include"});
        }

        const std::filesystem::path& getStdSourceDir()
        {
            static const std::filesystem::path directory = []
            {
                std::filesystem::path resolved = resolveToolchainDirectory(
#ifdef WIO_STD_SOURCE_DIR
                    filesystem::fromUtf8(WIO_STD_SOURCE_DIR),
#else
                    std::filesystem::path{},
#endif
                    {"std"});
                return resolved.empty() ? resolved : filesystem::getCanonicalPath(resolved).make_preferred();
            }();
            return directory;
        }

        std::optional<std::filesystem::path> tryResolveExecutableFromPath(const std::string& executableName)
        {
            if (executableName.empty())
                return std::nullopt;

            std::error_code ec;
            const std::filesystem::path configuredPath = filesystem::fromUtf8(executableName);
            if (configuredPath.is_absolute() && std::filesystem::exists(configuredPath, ec) &&
                std::filesystem::is_regular_file(configuredPath, ec) && !ec)
            {
                return std::filesystem::absolute(configuredPath).make_preferred();
            }

#if defined(_WIN32)
            const auto wideName = filesystem::fromUtf8(executableName).native();
            std::vector<wchar_t> buffer(MAX_PATH, L'\0');
            const DWORD copied = SearchPathW(nullptr, wideName.c_str(), nullptr, static_cast<DWORD>(buffer.size()),
                                             buffer.data(), nullptr);
            if (copied > 0 && copied < buffer.size())
                return std::filesystem::path(buffer.data()).make_preferred();
#endif

            return std::nullopt;
        }

        std::filesystem::path
        resolveBundledBackendExecutable(std::string_view configuredExecutable,
                                        std::initializer_list<std::filesystem::path> relativeCandidates)
        {
            const std::string configuredValue(configuredExecutable);

            if (auto bundled = resolveToolchainFile({}, relativeCandidates); !bundled.empty())
                return bundled;

            if (auto fromPath = tryResolveExecutableFromPath(configuredValue); fromPath.has_value())
                return fromPath->make_preferred();

            return filesystem::fromUtf8(configuredValue).make_preferred();
        }

        std::filesystem::path getBackendCompilerPath()
        {
#ifdef WIO_BACKEND_CXX_COMPILER
            constexpr std::string_view configuredCompiler = WIO_BACKEND_CXX_COMPILER;
#else
            constexpr std::string_view configuredCompiler = "g++";
#endif

#if defined(_WIN32)
            return resolveBundledBackendExecutable(
                configuredCompiler, {std::filesystem::path("toolchains") / "windows-x64-mingw" / "bin" / "g++.exe"});
#else
            return resolveBundledBackendExecutable(configuredCompiler, {});
#endif
        }

        std::filesystem::path getBackendArchiverPath()
        {
#ifdef WIO_BACKEND_AR
            constexpr std::string_view configuredArchiver = WIO_BACKEND_AR;
#else
            constexpr std::string_view configuredArchiver = "ar";
#endif

#if defined(_WIN32)
            return resolveBundledBackendExecutable(
                configuredArchiver, {std::filesystem::path("toolchains") / "windows-x64-mingw" / "bin" / "ar.exe"});
#else
            return resolveBundledBackendExecutable(configuredArchiver, {});
#endif
        }

        std::string getBackendCompiler()
        {
            return filesystem::toUtf8(getBackendCompilerPath());
        }

        std::string getBackendArchiver()
        {
            return filesystem::toUtf8(getBackendArchiverPath());
        }

        std::filesystem::path getRuntimeLibraryFile()
        {
            return resolveToolchainFile(
#ifdef WIO_RUNTIME_LIBRARY_FILE
                filesystem::fromUtf8(WIO_RUNTIME_LIBRARY_FILE),
#else
                std::filesystem::path{},
#endif
                {std::filesystem::path("runtime") / "backend" / "libwio_runtime.a",
                 std::filesystem::path("runtime") / "lib" / "libwio_runtime.a",
                 std::filesystem::path("lib") / "libwio_runtime.a",
                 std::filesystem::path("build") / "runtime" / "backend" / "libwio_runtime.a",
                 std::filesystem::path("build") / "runtime" / "libwio_runtime.a"});
        }

        std::vector<std::filesystem::path> getBackendSystemIncludeDirs(const std::filesystem::path& runtimeIncludeDir,
                                                                       const std::filesystem::path& sdkIncludeDir)
        {
            std::vector<std::filesystem::path> includeDirs;
            includeDirs.reserve(2);

            if (!runtimeIncludeDir.empty())
                includeDirs.push_back(runtimeIncludeDir);

            if (!sdkIncludeDir.empty())
                includeDirs.push_back(sdkIncludeDir);

            return includeDirs;
        }

        BuildTarget parseBuildTarget(const std::string& value)
        {
            std::string normalized = normalizeLowercase(value);
            if (normalized.empty() || normalized == "exe" || normalized == "executable")
                return BuildTarget::Executable;
            if (normalized == "static" || normalized == "staticlib" || normalized == "static-library")
                return BuildTarget::StaticLibrary;
            if (normalized == "shared" || normalized == "sharedlib" || normalized == "shared-library" ||
                normalized == "dll")
                return BuildTarget::SharedLibrary;

            throw std::invalid_argument("Unknown build target: " + value + ". Expected one of: exe, static, shared.");
        }

        std::filesystem::path makeDefaultOutputPath(const std::filesystem::path& sourcePath, BuildTarget target)
        {
            std::filesystem::path outputPath = sourcePath.parent_path() / sourcePath.stem();

            switch (target)
            {
            case BuildTarget::Executable:
#ifdef _WIN32
                outputPath.replace_extension(".exe");
#endif
                break;
            case BuildTarget::StaticLibrary:
                outputPath.replace_extension(".a");
                break;
            case BuildTarget::SharedLibrary:
#ifdef _WIN32
                outputPath.replace_extension(".dll");
#elif defined(__APPLE__)
                outputPath.replace_extension(".dylib");
#else
                outputPath.replace_extension(".so");
#endif
                break;
            }

            return outputPath;
        }

        std::filesystem::path makeDefaultGeneratedCppPath(const std::filesystem::path& sourcePath,
                                                          const std::filesystem::path& outputPath,
                                                          const std::optional<std::filesystem::path>& intermediateDir,
                                                          bool keepSourceAdjacent)
        {
            if (keepSourceAdjacent && !intermediateDir.has_value())
            {
                auto cppPath = sourcePath;
                cppPath += ".cpp";
                return cppPath.make_preferred();
            }

            std::filesystem::path root = intermediateDir.has_value()
                                             ? std::filesystem::absolute(*intermediateDir).make_preferred()
                                             : outputPath.parent_path().make_preferred();

            std::filesystem::path cppPath = root / outputPath.stem();
            cppPath += ".wio.cpp";
            return cppPath.make_preferred();
        }

        enum class WirEmitKind : uint8_t
        {
            None,
            Typed,
            Lowered
        };

        WirEmitKind requestedWirEmitKind()
        {
            if (gAppData.flags.get_EmitTypedWir())
                return WirEmitKind::Typed;
            if (gAppData.flags.get_EmitLoweredWir())
                return WirEmitKind::Lowered;
            return WirEmitKind::None;
        }

        std::filesystem::path makeDefaultWirPath(const std::filesystem::path& sourcePath,
                                                 const std::optional<std::filesystem::path>& intermediateDir,
                                                 const WirEmitKind kind)
        {
            const std::filesystem::path root = intermediateDir.has_value()
                                                   ? std::filesystem::absolute(*intermediateDir).make_preferred()
                                                   : sourcePath.parent_path().make_preferred();
            std::filesystem::path outputPath = root / sourcePath.stem();
            outputPath += kind == WirEmitKind::Typed ? ".typed.wir" : ".lowered.wir";
            return outputPath.make_preferred();
        }

        bool validateWirEmitOptions()
        {
            const bool emitTyped = gAppData.flags.get_EmitTypedWir();
            const bool emitLowered = gAppData.flags.get_EmitLoweredWir();
            const bool emitBytecode = gAppData.flags.get_EmitBytecode();
            const bool emitsWir = emitTyped || emitLowered;
            const bool emitsIntermediate = emitsWir || emitBytecode;
            const bool hasIrOutput = !gAppData.argParser.GetValuesOf<std::string>("IR-OUTPUT").empty();
            const bool hasBytecodeOutput = !gAppData.argParser.GetValuesOf<std::string>("BYTECODE-OUTPUT").empty();
            const bool hasBytecodeSidecar = !gAppData.argParser.GetValuesOf<std::string>("BYTECODE-SIDECAR").empty();
            const auto sidecarKinds = gAppData.argParser.GetValuesOf<std::string>("BYTECODE-SIDECAR-KIND");
            if (!sidecarKinds.empty() &&
                (!hasBytecodeSidecar || (sidecarKinds.front() != "program" && sidecarKinds.front() != "library")))
            {
                WIO_LOG_FATAL("--bytecode-sidecar-kind requires --bytecode-sidecar and a program or library value.");
                return false;
            }
            const auto bridgeOnlyFlags = gAppData.argParser.GetValuesOf<bool>("NATIVE-BRIDGE-ONLY");
            const auto requirements = gAppData.argParser.GetValuesOf<std::string>("NATIVE-REQUIREMENTS-OUTPUT");
            const auto dependencies = gAppData.argParser.GetValuesOf<std::string>("NATIVE-DEPENDENCIES-OUTPUT");
            const auto cache = gAppData.argParser.GetValuesOf<std::string>("NATIVE-ADAPTER-CACHE");
            const auto cohort = gAppData.argParser.GetValuesOf<std::string>("NATIVE-COHORT-OUTPUT");
            const auto rebuild = gAppData.argParser.GetValuesOf<bool>("NATIVE-ADAPTER-REBUILD");
            if ((!cache.empty() || !cohort.empty() || (!rebuild.empty() && rebuild.front())) &&
                (cache.size() != 1 || cache.front().empty() || cohort.size() != 1 || cohort.front().empty() ||
                 dependencies.empty()))
            {
                WIO_LOG_FATAL("Native adapter caching requires --native-adapter-cache, --native-cohort-output and "
                              "--native-dependencies-output.");
                return false;
            }
            if (!dependencies.empty() &&
                (dependencies.size() != 1 || dependencies.front().empty() || gAppData.cppBackend != "wir" ||
                 bridgeOnlyFlags.empty() || !bridgeOnlyFlags.front() || emitsIntermediate ||
                 gAppData.flags.get_EmitCpp() || gAppData.flags.get_DryRun()))
            {
                WIO_LOG_FATAL("--native-dependencies-output requires a canonical native bridge compilation.");
                return false;
            }
            if (!requirements.empty() &&
                (requirements.size() != 1 || requirements.front().empty() || gAppData.cppBackend != "wir" ||
                 (!emitBytecode && (bridgeOnlyFlags.empty() || !bridgeOnlyFlags.front()))))
            {
                WIO_LOG_FATAL(
                    "--native-requirements-output requires --emit-bytecode or a canonical --native-bridge-only build.");
                return false;
            }
            if (!bridgeOnlyFlags.empty() && bridgeOnlyFlags.front() && !hasBytecodeSidecar)
            {
                WIO_LOG_FATAL("--native-bridge-only requires --bytecode-sidecar and --target shared.");
                return false;
            }

            if (static_cast<unsigned>(emitTyped) + static_cast<unsigned>(emitLowered) +
                    static_cast<unsigned>(emitBytecode) >
                1u)
            {
                WIO_LOG_FATAL("--emit-typed-wir, --emit-lowered-wir, and --emit-bytecode are mutually exclusive.");
                return false;
            }
            if (emitsIntermediate && gAppData.flags.get_EmitCpp())
            {
                WIO_LOG_FATAL("WIR/bytecode emission cannot be combined with --emit-cpp.");
                return false;
            }
            if (emitsIntermediate && gAppData.flags.get_DryRun())
            {
                WIO_LOG_FATAL("WIR/bytecode emission cannot be combined with --dry-run.");
                return false;
            }
            if (emitsIntermediate && gAppData.flags.get_Run())
            {
                WIO_LOG_FATAL("WIR/bytecode emission cannot be combined with --run.");
                return false;
            }
            if (!emitsWir && hasIrOutput)
            {
                WIO_LOG_FATAL("--ir-output requires --emit-typed-wir or --emit-lowered-wir.");
                return false;
            }
            if (!emitBytecode && hasBytecodeOutput)
            {
                WIO_LOG_FATAL("--bytecode-output requires --emit-bytecode.");
                return false;
            }
            if (emitBytecode && hasIrOutput)
            {
                WIO_LOG_FATAL("--ir-output cannot be combined with --emit-bytecode; use --bytecode-output.");
                return false;
            }
            if (emitsIntermediate && hasBytecodeSidecar)
            {
                WIO_LOG_FATAL("--bytecode-sidecar is a native build output and cannot be combined with emit modes.");
                return false;
            }
            if (hasBytecodeSidecar && gAppData.cppBackend != "wir")
            {
                WIO_LOG_FATAL("--bytecode-sidecar requires the canonical WIR C++ backend.");
                return false;
            }
            if (hasBytecodeSidecar && (gAppData.buildTarget != BuildTarget::SharedLibrary ||
                                       gAppData.flags.get_EmitCpp() || gAppData.flags.get_DryRun()))
            {
                WIO_LOG_FATAL("--bytecode-sidecar requires a compiled --target shared native bridge.");
                return false;
            }
            return true;
        }

        void reportPipelineDiagnostics(const pipeline::Result& result)
        {
            for (const auto& diagnostic : result.diagnostics())
            {
                std::string message;
                switch (diagnostic.stage)
                {
                case pipeline::Stage::TypedBuild:
                case pipeline::Stage::TypedVerify:
                    message = common::formatString("Typed WIR {}: {}", diagnostic.code, diagnostic.message);
                    break;
                case pipeline::Stage::Lowering:
                    message = common::formatString("Lowered WIR {} ({}): {}", diagnostic.code, diagnostic.pass,
                                                   diagnostic.message);
                    break;
                case pipeline::Stage::CppGeneration:
                    message = common::formatString("WIR C++ backend {}: {}", diagnostic.code, diagnostic.message);
                    break;
                case pipeline::Stage::BytecodeCompilation:
                    message = common::formatString("Bytecode compiler {}: {}", diagnostic.code, diagnostic.message);
                    break;
                case pipeline::Stage::BytecodeVerification:
                    message = common::formatString("Bytecode verifier {}: {}", diagnostic.code, diagnostic.message);
                    break;
                }
                if (diagnostic.warning)
                    WIO_LOG_ADD_WARN(diagnostic.source.begin, "{}", message);
                else
                    WIO_LOG_ADD_ERROR(diagnostic.source.begin, "{}", message);
            }
        }

        int emitWir(const frontend::AnalysisResult& analysis, const std::filesystem::path& sourcePath,
                    const WirEmitKind kind)
        {
            common::profiling::Scope emitScope("WIR.Emit");
            const std::vector<std::string> intermediateDirs =
                gAppData.argParser.GetValuesOf<std::string>("INTERMEDIATE-DIR");
            const std::optional<std::filesystem::path> intermediateDir =
                intermediateDirs.empty()
                    ? std::nullopt
                    : std::optional<std::filesystem::path>(
                          std::filesystem::absolute(filesystem::fromUtf8(intermediateDirs.front())).make_preferred());
            const std::vector<std::string> configuredOutputs = gAppData.argParser.GetValuesOf<std::string>("IR-OUTPUT");
            const std::filesystem::path outputPath =
                configuredOutputs.empty()
                    ? makeDefaultWirPath(sourcePath, intermediateDir, kind)
                    : std::filesystem::absolute(filesystem::fromUtf8(configuredOutputs.front())).make_preferred();

            wir::typed::BuildOptions buildOptions;
            const std::vector<std::string> configuredBinaries = gAppData.argParser.GetValuesOf<std::string>("OUTPUT");
            buildOptions.logicalModuleName =
                configuredBinaries.empty()
                    ? filesystem::toGenericUtf8(sourcePath.filename())
                    : filesystem::toGenericUtf8(filesystem::fromUtf8(configuredBinaries.front()).stem());
            buildOptions.moduleKind = Compiler::get().getBuildTarget() == BuildTarget::Executable
                                          ? wir::ModuleKind::Program
                                          : wir::ModuleKind::WioLibrary;
            pipeline::Request request;
            request.wir = std::move(buildOptions);
            request.stopAfter =
                kind == WirEmitKind::Typed ? pipeline::StopAfter::TypedWir : pipeline::StopAfter::LoweredWir;
            auto result = pipeline::CompilerPipeline{}.run(analysis, request);
            reportPipelineDiagnostics(result);
            WIO_LOG_PROCESS_ERRORS(CompilationError);
            std::string output;
            std::string_view outputName;
            if (kind == WirEmitKind::Typed)
            {
                common::profiling::Scope printScope("WIR.Typed.Print");
                output = wir::typed::Printer{}.print(result.typed());
                outputName = "Typed WIR";
            }
            else
            {
                common::profiling::Scope printScope("WIR.Lowered.Print");
                output = wir::lowered::Printer{}.print(result.lowered());
                outputName = "Lowered WIR";
            }

            std::error_code directoryError;
            if (outputPath.has_parent_path())
                std::filesystem::create_directories(outputPath.parent_path(), directoryError);
            if (directoryError)
            {
                WIO_LOG_FATAL("{} output directory could not be created: {}", outputName,
                              filesystem::toUtf8(outputPath.parent_path()));
                return EXIT_FAILURE;
            }
            if (!filesystem::writeFilepath(output, outputPath))
            {
                WIO_LOG_FATAL("{} output could not be written to: {}", outputName, filesystem::toUtf8(outputPath));
                return EXIT_FAILURE;
            }

            WIO_LOG_INFO("Generated {} output: {}", outputName, filesystem::toGenericUtf8(outputPath));
            return EXIT_SUCCESS;
        }

        int writeBytecode(const wir::lowered::Module& module, const std::filesystem::path& outputPath,
                          const bool logOutput = true)
        {
            auto compilation = pipeline::CompilerPipeline{}.compileBytecode(module);
            reportPipelineDiagnostics(compilation);
            WIO_LOG_PROCESS_ERRORS(CompilationError);
            const std::vector<std::byte> encoded = bytecode::encode(compilation.bytecode());
            std::error_code directoryError;
            if (outputPath.has_parent_path())
                std::filesystem::create_directories(outputPath.parent_path(), directoryError);
            if (directoryError)
            {
                WIO_LOG_FATAL("Bytecode output directory could not be created: {}",
                              filesystem::toUtf8(outputPath.parent_path()));
                return EXIT_FAILURE;
            }
            const std::string binary{reinterpret_cast<const char*>(encoded.data()), encoded.size()};
            const std::filesystem::path stagingPath = makeBackendStagingPath(outputPath);
            if (!filesystem::writeFilepath(binary, stagingPath))
            {
                WIO_LOG_FATAL("Bytecode staging output could not be written to: {}", filesystem::toUtf8(stagingPath));
                return EXIT_FAILURE;
            }
            std::string replaceError;
            if (!replaceBackendOutputWithRetry(stagingPath, outputPath, replaceError))
            {
                std::error_code cleanupError;
                std::filesystem::remove(stagingPath, cleanupError);
                WIO_LOG_FATAL("Bytecode output could not atomically replace {}: {}", filesystem::toUtf8(outputPath),
                              replaceError);
                return EXIT_FAILURE;
            }
            if (logOutput)
                WIO_LOG_INFO("Generated bytecode output: {}", filesystem::toGenericUtf8(outputPath));
            return EXIT_SUCCESS;
        }

        std::filesystem::path nativeRequirementsPath(const std::filesystem::path& sourcePath,
                                                     std::initializer_list<std::filesystem::path> reserved,
                                                     const char* argument = "NATIVE-REQUIREMENTS-OUTPUT")
        {
            const auto values = gAppData.argParser.GetValuesOf<std::string>(argument);
            if (values.empty())
                return {};
            const auto output = std::filesystem::absolute(filesystem::fromUtf8(values.front())).lexically_normal();
            const auto same = [&](const std::filesystem::path& other)
            {
                if (other.empty())
                    return false;
                std::error_code error;
                if (std::filesystem::equivalent(output, other, error) && !error)
                    return true;
                auto left = filesystem::toGenericUtf8(std::filesystem::weakly_canonical(output));
                auto right = filesystem::toGenericUtf8(std::filesystem::weakly_canonical(other));
#if defined(_WIN32)
                for (auto& c : left)
                    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                for (auto& c : right)
                    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
#endif
                return left == right;
            };
            bool collision = same(sourcePath) || same(getExecutablePath());
            for (const auto& path : reserved)
                collision |= same(path);
            if (collision)
                throw std::runtime_error(
                    "Native report output must be distinct from source, compiler and backend outputs.");
            return output;
        }

        int writeNativeRequirements(const std::string& json, const std::filesystem::path& output,
                                    const char* kind = "requirements")
        {
            std::error_code error;
            if (output.has_parent_path())
                std::filesystem::create_directories(output.parent_path(), error);
            const auto staging = makeBackendStagingPath(output);
            std::string detail;
            if (error || !filesystem::writeFilepath(json, staging) ||
                !replaceBackendOutputWithRetry(staging, output, detail))
            {
                std::filesystem::remove(staging, error);
                WIO_LOG_FATAL("Native {} output could not be published: {} ({})", kind, filesystem::toUtf8(output),
                              detail);
                return EXIT_FAILURE;
            }
            WIO_LOG_INFO("Generated native {}: {}", kind, filesystem::toGenericUtf8(output));
            return EXIT_SUCCESS;
        }

        int emitBytecode(const frontend::AnalysisResult& analysis, const std::filesystem::path& sourcePath)
        {
            common::profiling::Scope emitScope("Bytecode.Emit");
            const std::vector<std::string> intermediateDirs =
                gAppData.argParser.GetValuesOf<std::string>("INTERMEDIATE-DIR");
            const std::filesystem::path root =
                intermediateDirs.empty()
                    ? sourcePath.parent_path().make_preferred()
                    : std::filesystem::absolute(filesystem::fromUtf8(intermediateDirs.front())).make_preferred();
            const std::vector<std::string> configuredOutputs =
                gAppData.argParser.GetValuesOf<std::string>("BYTECODE-OUTPUT");
            std::filesystem::path outputPath;
            if (configuredOutputs.empty())
            {
                outputPath = root / sourcePath.stem();
                outputPath += ".wiob";
            }
            else
            {
                outputPath = std::filesystem::absolute(filesystem::fromUtf8(configuredOutputs.front()));
            }
            outputPath.make_preferred();

            wir::typed::BuildOptions buildOptions;
            buildOptions.logicalModuleName = filesystem::toGenericUtf8(outputPath.stem());
            buildOptions.moduleKind = Compiler::get().getBuildTarget() == BuildTarget::Executable
                                          ? wir::ModuleKind::Program
                                          : wir::ModuleKind::WioLibrary;
            pipeline::Request request;
            request.wir = std::move(buildOptions);
            auto loweringResult = pipeline::CompilerPipeline{}.run(analysis, request);
            reportPipelineDiagnostics(loweringResult);
            WIO_LOG_PROCESS_ERRORS(CompilationError);

            const auto requirementsPath = nativeRequirementsPath(sourcePath, {outputPath});
            const auto requirements = requirementsPath.empty()
                                          ? std::string{}
                                          : codegen::WirNativeRequirements::build(loweringResult.lowered()).toJson();
            const auto written = writeBytecode(loweringResult.lowered(), outputPath);
            if (written != EXIT_SUCCESS || requirementsPath.empty())
                return written;
            return writeNativeRequirements(requirements, requirementsPath);
        }

        int disassembleBytecode(const std::filesystem::path& inputPath)
        {
            const std::string binary = filesystem::readFile(inputPath);
            if (binary.empty())
            {
                WIO_LOG_FATAL("Bytecode file is empty or could not be read: {}", filesystem::toUtf8(inputPath));
                return EXIT_FAILURE;
            }
            const auto bytes = std::span{reinterpret_cast<const std::byte*>(binary.data()), binary.size()};
            bytecode::DecodeResult decoded = bytecode::decode(bytes);
            if (!decoded.succeeded())
            {
                WIO_LOG_FATAL("Bytecode decode failed: {}", decoded.error);
                return EXIT_FAILURE;
            }
            const bytecode::VerificationResult verification = bytecode::Verifier{}.verify(decoded.module);
            if (!verification.succeeded())
            {
                for (const bytecode::VerificationDiagnostic& diagnostic : verification.diagnostics())
                    WIO_LOG_ERROR("Bytecode verifier {}: {}", diagnostic.code, diagnostic.message);
                return EXIT_FAILURE;
            }
            const std::string output = bytecode::Disassembler{}.disassemble(decoded.module);
            return filesystem::writeStdout(output) ? EXIT_SUCCESS : EXIT_FAILURE;
        }

        std::string escapeTokenValueForDisplay(std::string_view value)
        {
            return common::wioStringToEscapedCppString(std::string(value));
        }

        std::string formatStringValuesForDisplay(const std::vector<std::string>& values)
        {
            if (values.empty())
                return "<none>";

            std::string formatted;
            for (size_t i = 0; i < values.size(); ++i)
            {
                if (i > 0)
                    formatted += ", ";

                formatted += filesystem::toGenericUtf8(filesystem::fromUtf8(values[i]));
            }

            return formatted;
        }

        std::string formatPathValuesForDisplay(const std::vector<std::filesystem::path>& values)
        {
            if (values.empty())
                return "<none>";

            std::string formatted;
            for (size_t i = 0; i < values.size(); ++i)
            {
                if (i > 0)
                    formatted += ", ";

                formatted += pathToDisplayString(values[i]);
            }

            return formatted;
        }

        void
        logResolvedBackendInfo(const std::filesystem::path& sourcePath, const std::filesystem::path& cppPath,
                               const std::filesystem::path& outputPath, const std::filesystem::path& runtimeIncludeDir,
                               const std::filesystem::path& sdkIncludeDir, const std::filesystem::path& stdSourceDir,
                               const std::filesystem::path& runtimeLibraryPath,
                               const std::vector<std::filesystem::path>& systemIncludeDirs,
                               const std::vector<std::string>& includeDirs, const std::vector<std::string>& linkDirs,
                               const std::vector<std::string>& linkLibraries,
                               const std::vector<std::string>& backendArgs)
        {
            writeCliData("Resolved backend configuration:");
            writeCliData("  Target: {}", buildTargetToString(gAppData.buildTarget));
            writeCliData("  C++ generator: {}", gAppData.cppBackend == "wir" ? "Lowered WIR" : "legacy AST");
            writeCliData("  Source: {}", pathToDisplayString(sourcePath));
            writeCliData("  Generated C++: {}", pathToDisplayString(cppPath));
            writeCliData("  Backend output: {}", pathToDisplayString(outputPath));
            writeCliData("  Toolchain roots: {}", formatPathValuesForDisplay(getToolchainRootCandidates()));
            writeCliData("  Backend compiler: {}", getBackendCompiler());

            if (gAppData.buildTarget == BuildTarget::StaticLibrary)
                writeCliData("  Backend archiver: {}", getBackendArchiver());

            writeCliData("  Runtime include dir: {}", pathToDisplayString(runtimeIncludeDir));
            writeCliData("  SDK include dir: {}", pathToDisplayString(sdkIncludeDir));
            writeCliData("  Std source dir: {}", pathToDisplayString(stdSourceDir));
            writeCliData("  Runtime library: {}", pathToDisplayString(runtimeLibraryPath));
            writeCliData("  Backend system include dirs: {}", formatPathValuesForDisplay(systemIncludeDirs));
            writeCliData("  User include dirs: {}", formatStringValuesForDisplay(includeDirs));
            writeCliData("  User link dirs: {}", formatStringValuesForDisplay(linkDirs));
            writeCliData("  Link libraries: {}", formatStringValuesForDisplay(linkLibraries));
            writeCliData("  Backend args: {}", formatStringValuesForDisplay(backendArgs));
        }

        void dumpTokens(const std::vector<Token>& tokens)
        {
            for (const auto& token : tokens)
            {
                writeCliData("[{}:{}] {:<24} '{}'", token.loc.line, token.loc.column, tokenTypeToString(token.type),
                             escapeTokenValueForDisplay(token.value));
            }
        }

        std::string getTopLevelDeclarationName(const NodePtr<Statement>& statement)
        {
            if (!statement)
                return {};

            if (const auto* varDecl = statement->as<VariableDeclaration>())
                return varDecl->name ? varDecl->name->token.value : "";

            if (const auto* fnDecl = statement->as<FunctionDeclaration>())
                return fnDecl->name ? fnDecl->name->token.value : "";

            if (const auto* interfaceDecl = statement->as<InterfaceDeclaration>())
                return interfaceDecl->name ? interfaceDecl->name->token.value : "";

            if (const auto* componentDecl = statement->as<ComponentDeclaration>())
                return componentDecl->name ? componentDecl->name->token.value : "";

            if (const auto* objectDecl = statement->as<ObjectDeclaration>())
                return objectDecl->name ? objectDecl->name->token.value : "";

            if (const auto* enumDecl = statement->as<EnumDeclaration>())
                return enumDecl->name ? enumDecl->name->token.value : "";

            if (const auto* flagsetDecl = statement->as<FlagsetDeclaration>())
                return flagsetDecl->name ? flagsetDecl->name->token.value : "";

            if (const auto* flagDecl = statement->as<FlagDeclaration>())
                return flagDecl->name ? flagDecl->name->token.value : "";

            if (const auto* realmDecl = statement->as<RealmDeclaration>())
                return realmDecl->name ? realmDecl->name->token.value : "";

            return {};
        }

        std::vector<std::string> collectExportedSymbols(const std::vector<NodePtr<Statement>>& statements)
        {
            std::vector<std::string> exportedSymbols;
            std::unordered_set<std::string> seenSymbols;

            for (const auto& statement : statements)
            {
                std::string symbolName = getTopLevelDeclarationName(statement);
                if (symbolName.empty())
                    continue;

                if (seenSymbols.insert(symbolName).second)
                    exportedSymbols.push_back(std::move(symbolName));
            }

            return exportedSymbols;
        }

        void validateImportAliasConflicts(const std::vector<NodePtr<Statement>>& statements)
        {
            std::unordered_set<std::string> sourceDeclarations;
            for (const auto& statement : statements)
            {
                std::string symbolName = getTopLevelDeclarationName(statement);
                if (!symbolName.empty())
                    sourceDeclarations.insert(std::move(symbolName));
            }

            for (const auto& statement : statements)
            {
                const auto* useStatement = statement ? statement->as<UseStatement>() : nullptr;
                if (!useStatement || useStatement->aliasName.empty())
                    continue;

                if (sourceDeclarations.contains(useStatement->aliasName))
                {
                    WIO_LOG_ADD_ERROR(useStatement->location(),
                                      "Symbol '{}' already exists and cannot be used as an import alias.",
                                      useStatement->aliasName);
                }
            }
        }

        bool hasDeclaredTopLevelRealms(const std::vector<NodePtr<Statement>>& statements)
        {
            return std::ranges::any_of(statements, [](const NodePtr<Statement>& statement)
                                       { return statement && statement->is<RealmDeclaration>(); });
        }

        NodePtr<Statement> wrapStatementsInAliasRealm(std::string aliasName, std::vector<NodePtr<Statement>> statements,
                                                      common::Location location)
        {
            Token aliasToken;
            aliasToken.type = TokenType::identifier;
            aliasToken.value = std::move(aliasName);
            aliasToken.loc = location;

            auto aliasIdentifier = makeNodePtr<Identifier>(std::move(aliasToken), location);
            return makeNodePtr<RealmDeclaration>(std::move(aliasIdentifier), std::move(statements), location);
        }

        bool hasAttribute(const std::vector<NodePtr<AttributeStatement>>& attributes, Attribute attribute)
        {
            return std::ranges::any_of(attributes, [attribute](const NodePtr<AttributeStatement>& stmt)
                                       { return stmt && matchesBuiltinAttribute(*stmt, attribute); });
        }

        std::optional<std::string>
        getCppHeaderAttributeValue(const std::vector<NodePtr<AttributeStatement>>& attributes)
        {
            for (const auto& attribute : attributes)
            {
                if (!attribute || !matchesBuiltinAttribute(*attribute, Attribute::CppHeader))
                    continue;

                if (attribute->args.size() == 1 && attribute->args.front().type == TokenType::stringLiteral)
                    return attribute->args.front().value;

                return std::nullopt;
            }

            return std::nullopt;
        }

        void appendRequiredCppHeader(std::vector<RequiredCppHeader>& headers, std::string header,
                                     common::Location location, const std::filesystem::path& sourcePath,
                                     std::string origin)
        {
            headers.push_back({.header = std::move(header),
                               .location = location,
                               .sourcePath = sourcePath,
                               .origin = std::move(origin)});
        }

        void collectRequiredCppHeaderFromFunction(const FunctionDeclaration& declaration,
                                                  const std::filesystem::path& sourcePath,
                                                  std::vector<RequiredCppHeader>& headers)
        {
            if (!hasAttribute(declaration.attributes, Attribute::Native))
                return;

            if (auto headerValue = getCppHeaderAttributeValue(declaration.attributes); headerValue.has_value())
            {
                appendRequiredCppHeader(
                    headers, *headerValue, declaration.location(), sourcePath,
                    common::formatString("@CppHeader on native function '{}'",
                                         declaration.name ? declaration.name->token.value : "<anonymous>"));
            }
        }

        void collectRequiredCppHeaders(const std::vector<NodePtr<Statement>>& statements,
                                       const std::filesystem::path& sourcePath, std::vector<RequiredCppHeader>& headers)
        {
            for (const auto& statement : statements)
            {
                if (!statement)
                    continue;

                if (const auto* realmDecl = statement->as<RealmDeclaration>())
                {
                    collectRequiredCppHeaders(realmDecl->statements, sourcePath, headers);
                    continue;
                }

                if (const auto* useStmt = statement->as<UseStatement>())
                {
                    if (useStmt->isCppHeader && !useStmt->modulePath.empty())
                    {
                        appendRequiredCppHeader(headers, useStmt->modulePath, useStmt->location(), sourcePath,
                                                "use @CppHeader");
                    }
                    continue;
                }

                if (const auto* fnDecl = statement->as<FunctionDeclaration>())
                {
                    collectRequiredCppHeaderFromFunction(*fnDecl, sourcePath, headers);
                    continue;
                }

                if (const auto* objectDecl = statement->as<ObjectDeclaration>())
                {
                    if (hasAttribute(objectDecl->attributes, Attribute::Native))
                    {
                        if (auto headerValue = getCppHeaderAttributeValue(objectDecl->attributes);
                            headerValue.has_value())
                            appendRequiredCppHeader(
                                headers, *headerValue, objectDecl->location(), sourcePath,
                                common::formatString("@CppHeader on native object '{}'",
                                                     objectDecl->name ? objectDecl->name->token.value : "<anonymous>"));
                    }

                    for (const auto& member : objectDecl->members)
                    {
                        if (member.declaration && member.declaration->is<FunctionDeclaration>())
                            collectRequiredCppHeaderFromFunction(*member.declaration->as<FunctionDeclaration>(),
                                                                 sourcePath, headers);
                    }
                    continue;
                }

                if (const auto* componentDecl = statement->as<ComponentDeclaration>())
                {
                    if (hasAttribute(componentDecl->attributes, Attribute::Native))
                    {
                        if (auto headerValue = getCppHeaderAttributeValue(componentDecl->attributes);
                            headerValue.has_value())
                            appendRequiredCppHeader(headers, *headerValue, componentDecl->location(), sourcePath,
                                                    common::formatString("@CppHeader on native component '{}'",
                                                                         componentDecl->name
                                                                             ? componentDecl->name->token.value
                                                                             : "<anonymous>"));
                    }

                    for (const auto& member : componentDecl->members)
                    {
                        if (member.declaration && member.declaration->is<FunctionDeclaration>())
                            collectRequiredCppHeaderFromFunction(*member.declaration->as<FunctionDeclaration>(),
                                                                 sourcePath, headers);
                    }
                    continue;
                }

                if (const auto* interfaceDecl = statement->as<InterfaceDeclaration>())
                {
                    for (const auto& method : interfaceDecl->methods)
                    {
                        if (method)
                            collectRequiredCppHeaderFromFunction(*method, sourcePath, headers);
                    }
                }
            }
        }

        std::vector<std::filesystem::path>
        buildHeaderSearchRoots(const std::filesystem::path& sourceDir,
                               const std::vector<std::filesystem::path>& systemIncludeDirs,
                               const std::vector<std::string>& includeDirs)
        {
            std::vector<std::filesystem::path> roots;

            auto appendRoot = [&](const std::filesystem::path& root)
            {
                if (root.empty())
                    return;

                std::filesystem::path absoluteRoot = std::filesystem::absolute(root).make_preferred();
                if (std::ranges::find(roots, absoluteRoot) == roots.end())
                    roots.push_back(std::move(absoluteRoot));
            };

            appendRoot(sourceDir);

            for (const auto& systemIncludeDir : systemIncludeDirs)
                appendRoot(systemIncludeDir);

            for (const auto& includeDir : includeDirs)
                appendRoot(filesystem::fromUtf8(includeDir));

            return roots;
        }

        std::string formatSearchRoots(const std::vector<std::filesystem::path>& roots)
        {
            std::string formattedRoots;
            for (size_t i = 0; i < roots.size(); ++i)
            {
                formattedRoots += filesystem::toUtf8(roots[i]);
                if (i + 1 < roots.size())
                    formattedRoots += ", ";
            }
            return formattedRoots;
        }

        std::filesystem::path normalizePathForComparison(const std::filesystem::path& rawPath)
        {
            if (rawPath.empty())
                return {};

            std::error_code ec;
            std::filesystem::path absolutePath = std::filesystem::absolute(rawPath, ec).make_preferred();
            if (ec)
                return rawPath.lexically_normal().make_preferred();

            std::filesystem::path canonicalPath = std::filesystem::weakly_canonical(absolutePath, ec).make_preferred();
            if (!ec)
                return canonicalPath;

            return absolutePath.lexically_normal().make_preferred();
        }

        bool isPathInsideDirectory(const std::filesystem::path& candidatePath,
                                   const std::filesystem::path& directoryPath)
        {
            if (candidatePath.empty() || directoryPath.empty())
                return false;

            const std::filesystem::path normalizedCandidate = normalizePathForComparison(candidatePath);
            const std::filesystem::path normalizedDirectory = normalizePathForComparison(directoryPath);

            auto candidateIt = normalizedCandidate.begin();
            auto directoryIt = normalizedDirectory.begin();

            for (; candidateIt != normalizedCandidate.end() && directoryIt != normalizedDirectory.end();
                 ++candidateIt, ++directoryIt)
            {
                if (*candidateIt != *directoryIt)
                    return false;
            }

            return directoryIt == normalizedDirectory.end();
        }

        bool isBuiltinStdSourcePath(const std::filesystem::path& sourcePath)
        {
            const std::filesystem::path stdSourceDir = getStdSourceDir();
            return !stdSourceDir.empty() && isPathInsideDirectory(sourcePath, stdSourceDir);
        }

        bool hasParentTraversal(const std::filesystem::path& path)
        {
            for (const auto& component : path)
            {
                if (component == "..")
                    return true;
            }

            return false;
        }

        bool canResolveCppHeader(const std::string& header, const std::vector<std::filesystem::path>& searchRoots)
        {
            std::filesystem::path headerPath = filesystem::fromUtf8(header);
            std::error_code ec;

            if (headerPath.is_absolute())
                return std::filesystem::exists(headerPath, ec) && !ec;

            for (const auto& root : searchRoots)
            {
                std::filesystem::path candidate = (root / headerPath).make_preferred();
                if (std::filesystem::exists(candidate, ec) && !ec)
                    return true;
            }

            return false;
        }

        bool validateRequiredCppHeaders(const std::vector<RequiredCppHeader>& headers,
                                        const std::filesystem::path& sourceDir,
                                        const std::vector<std::filesystem::path>& systemIncludeDirs,
                                        const std::vector<std::string>& includeDirs)
        {
            if (headers.empty())
                return true;

            const auto searchRoots = buildHeaderSearchRoots(sourceDir, systemIncludeDirs, includeDirs);
            const std::string formattedRoots = formatSearchRoots(searchRoots);
            const std::string formattedSystemRoots = formatSearchRoots(systemIncludeDirs);
            bool isValid = true;

            for (const auto& header : headers)
            {
                if (isBuiltinStdSourcePath(header.sourcePath))
                {
                    std::filesystem::path headerPath = filesystem::fromUtf8(header.header);
                    if (headerPath.is_absolute() || hasParentTraversal(headerPath))
                    {
                        WIO_LOG_ADD_ERROR(
                            header.location,
                            "Builtin std module '{}' references non-public header '{}'. Builtin std modules may only "
                            "use toolchain public runtime/sdk headers by logical include name.",
                            header.sourcePath.empty() ? "<unknown>" : filesystem::toUtf8(header.sourcePath),
                            header.header);
                        isValid = false;
                        continue;
                    }

                    if (canResolveCppHeader(header.header, systemIncludeDirs))
                        continue;

                    WIO_LOG_ADD_ERROR(header.location,
                                      "Builtin std module '{}' references C++ header '{}' via {} but it was not found "
                                      "in toolchain public include paths: {}",
                                      header.sourcePath.empty() ? "<unknown>" : filesystem::toUtf8(header.sourcePath),
                                      header.header, header.origin.empty() ? "@CppHeader" : header.origin,
                                      formattedSystemRoots);
                    isValid = false;
                    continue;
                }

                if (canResolveCppHeader(header.header, searchRoots))
                    continue;

                WIO_LOG_ADD_ERROR(
                    header.location,
                    "Native C++ header '{}' referenced by {} in '{}' was not found in include search paths: {}",
                    header.header, header.origin.empty() ? "@CppHeader" : header.origin,
                    header.sourcePath.empty() ? "<unknown>" : filesystem::toUtf8(header.sourcePath), formattedRoots);
                isValid = false;
            }

            return isValid;
        }

        bool validateRequiredSystemIncludeDirectories(const std::vector<std::filesystem::path>& systemIncludeDirs)
        {
            bool isValid = true;

            for (const auto& includeDir : systemIncludeDirs)
            {
                if (includeDir.empty())
                    continue;

                std::filesystem::path resolvedPath = std::filesystem::absolute(includeDir).make_preferred();
                std::error_code ec;
                const bool exists = std::filesystem::exists(resolvedPath, ec) && !ec;
                const bool isDirectory = exists && std::filesystem::is_directory(resolvedPath, ec) && !ec;

                if (!exists || !isDirectory)
                {
                    Logger::get().addError(
                        "Required backend include directory '{}' was not found or is not a directory.",
                        filesystem::toUtf8(resolvedPath));
                    isValid = false;
                }
            }

            return isValid;
        }

        bool validateSearchDirectories(const std::vector<std::string>& paths, std::string_view label)
        {
            bool isValid = true;

            for (const auto& rawPath : paths)
            {
                if (rawPath.empty())
                    continue;

                std::filesystem::path resolvedPath =
                    std::filesystem::absolute(filesystem::fromUtf8(rawPath)).make_preferred();
                std::error_code ec;
                const bool exists = std::filesystem::exists(resolvedPath, ec) && !ec;
                const bool isDirectory = exists && std::filesystem::is_directory(resolvedPath, ec) && !ec;

                if (!exists || !isDirectory)
                {
                    Logger::get().addError("{} '{}' was not found or is not a directory.", label,
                                           filesystem::toUtf8(resolvedPath));
                    isValid = false;
                }
            }

            return isValid;
        }

        bool validateBackendFileInputs(const std::vector<std::string>& backendArgs,
                                       const std::vector<std::string>& linkLibraries)
        {
            bool isValid = true;

            for (const auto& backendArg : backendArgs)
            {
                if (!isSourceFilePath(backendArg))
                    continue;

                std::filesystem::path resolvedPath =
                    std::filesystem::absolute(filesystem::fromUtf8(backendArg)).make_preferred();
                std::error_code ec;
                const bool exists = std::filesystem::exists(resolvedPath, ec) && !ec;
                const bool isRegularFile = exists && std::filesystem::is_regular_file(resolvedPath, ec) && !ec;

                if (!exists || !isRegularFile)
                {
                    Logger::get().addError("Backend source file '{}' was not found.", filesystem::toUtf8(resolvedPath));
                    isValid = false;
                }
            }

            for (const auto& linkLibrary : linkLibraries)
            {
                if (!isLibraryFilePath(linkLibrary) || linkLibrary.starts_with("-"))
                    continue;

                std::filesystem::path resolvedPath =
                    std::filesystem::absolute(filesystem::fromUtf8(linkLibrary)).make_preferred();
                std::error_code ec;
                const bool exists = std::filesystem::exists(resolvedPath, ec) && !ec;
                const bool isRegularFile = exists && std::filesystem::is_regular_file(resolvedPath, ec) && !ec;

                if (!exists || !isRegularFile)
                {
                    Logger::get().addError("Linked library file '{}' was not found.", filesystem::toUtf8(resolvedPath));
                    isValid = false;
                }
            }

            return isValid;
        }

        bool validateBackendConfiguration(const std::vector<RequiredCppHeader>& requiredCppHeaders,
                                          const std::filesystem::path& sourceDir,
                                          const std::vector<std::filesystem::path>& systemIncludeDirs)
        {
            std::vector<std::string> moduleDirs = gAppData.argParser.GetValuesOf<std::string>("MODULE-DIR");
            std::vector<std::string> includeDirs = gAppData.argParser.GetValuesOf<std::string>("INCLUDE-DIR");
            std::vector<std::string> linkDirs = gAppData.argParser.GetValuesOf<std::string>("LINK-DIR");
            std::vector<std::string> linkLibraries = gAppData.argParser.GetValuesOf<std::string>("LINK-LIB");
            std::vector<std::string> backendArgs = gAppData.argParser.GetValuesOf<std::string>("BACKEND-ARG");

            bool isValid = true;
            isValid = validateRequiredSystemIncludeDirectories(systemIncludeDirs) && isValid;
            isValid = validateSearchDirectories(moduleDirs, "Module search directory") && isValid;
            isValid = validateSearchDirectories(includeDirs, "Include directory") && isValid;
            isValid = validateSearchDirectories(linkDirs, "Link directory") && isValid;
            isValid = validateBackendFileInputs(backendArgs, linkLibraries) && isValid;
            isValid =
                validateRequiredCppHeaders(requiredCppHeaders, sourceDir, systemIncludeDirs, includeDirs) && isValid;
            return isValid;
        }

        std::vector<std::filesystem::path> getUserModuleSearchDirs()
        {
            std::vector<std::filesystem::path> searchDirs;
            std::vector<std::string> configuredDirs = gAppData.argParser.GetValuesOf<std::string>("MODULE-DIR");
            searchDirs.reserve(configuredDirs.size());

            for (const auto& configuredDir : configuredDirs)
            {
                if (configuredDir.empty())
                    continue;

                searchDirs.push_back(std::filesystem::absolute(filesystem::fromUtf8(configuredDir)).make_preferred());
            }

            return searchDirs;
        }

        std::vector<std::filesystem::path> buildModuleSearchRoots(bool isStdLib,
                                                                  const std::filesystem::path& currentDir)
        {
            std::vector<std::filesystem::path> roots;

            if (isStdLib)
            {
                std::filesystem::path stdSourceDir = getStdSourceDir();
                if (!stdSourceDir.empty())
                    roots.push_back(std::filesystem::absolute(stdSourceDir).make_preferred());

                return roots;
            }

            roots.push_back(std::filesystem::absolute(currentDir).make_preferred());

            for (const auto& searchDir : getUserModuleSearchDirs())
            {
                if (std::ranges::find(roots, searchDir) == roots.end())
                    roots.push_back(searchDir);
            }

            return roots;
        }

        void configureSourcePackages()
        {
            const auto roots = gAppData.argParser.GetValuesOf<std::string>("PACKAGE-SOURCE");
            const auto facades = gAppData.argParser.GetValuesOf<std::string>("PACKAGE-FACADE");
            const auto projects = gAppData.argParser.GetValuesOf<std::string>("PACKAGE-PROJECT");
            const auto exports = gAppData.argParser.GetValuesOf<std::string>("PACKAGE-EXPORT");
            const auto dependencies = gAppData.argParser.GetValuesOf<std::string>("PACKAGE-DEPENDENCY");
            if (projects.size() > 1)
            {
                throw frontend::SourcePackageError("--package-project may only be specified once.");
            }

            const auto binding = [](const std::string& value)
            {
                const auto equals = value.find('=');
                if (equals == std::string::npos || equals == 0 || equals + 1 == value.size())
                {
                    throw frontend::SourcePackageError("Source package bindings require NAME=PATH.");
                }

                return std::pair{value.substr(0, equals), filesystem::fromUtf8(value.substr(equals + 1))};
            };
            std::unordered_map<std::string, std::filesystem::path> entries;
            for (const auto& value : facades)
            {
                const auto [name, path] = binding(value);
                if (!entries.emplace(name, path).second)
                {
                    throw frontend::SourcePackageError("Duplicate facade binding: " + name);
                }
            }

            gAppData.sourcePackages = {};
            std::unordered_map<std::string, std::vector<std::string>> exportedModules;
            for (const auto& value : exports)
            {
                const auto [name, module] = binding(value);
                const auto text = filesystem::toUtf8(module);
                auto& modules = exportedModules[name];
                if (std::ranges::find(modules, text) != modules.end())
                    throw frontend::SourcePackageError("Duplicate exported module: " + value);
                modules.push_back(text);
            }
            bool foundProject = projects.empty();
            for (const auto& value : roots)
            {
                const auto [name, path] = binding(value);
                const auto entry = entries.find(name);
                if (entry == entries.end())
                {
                    throw frontend::SourcePackageError("Missing facade binding: " + name);
                }

                const bool project = !projects.empty() && projects.front() == name;
                foundProject = foundProject || project;
                gAppData.sourcePackages.add({name, path, entry->second, project, exportedModules[name]});
                exportedModules.erase(name);
                entries.erase(entry);
            }

            if (!entries.empty() || !foundProject || !exportedModules.empty())
            {
                throw frontend::SourcePackageError("Facade/project binding has no matching source package root.");
            }
            for (const auto& value : dependencies)
            {
                const auto [owner, target] = binding(value);
                gAppData.sourcePackages.addDependency(owner, filesystem::toUtf8(target));
            }
            gAppData.sourcePackages.validate();
        }

        bool hasExactStandardModuleSpelling(const std::filesystem::path& root,
                                            const std::filesystem::path& relative)
        {
            auto directory = root;
            for (const auto& component : relative)
            {
                if (component == "." || component == "..")
                    return false;
                bool found = false;
                std::error_code error;
                for (std::filesystem::directory_iterator entry(directory, error), end;
                     !error && entry != end; entry.increment(error))
                {
                    if (entry->path().filename() == component)
                    {
                        found = true;
                        break;
                    }
                }
                if (!found || error)
                    return false;
                directory /= component;
            }
            return true;
        }

        std::optional<std::filesystem::path> resolveModuleSourcePath(const std::string& modulePath, bool isStdLib,
                                                                     const std::filesystem::path& currentDir)
        {
            std::string cacheKey;
            cacheKey.reserve(modulePath.size() + currentDir.native().size() + 2);
            cacheKey += isStdLib ? "S\x1f" : "U\x1f";
            cacheKey += modulePath;

            if (!isStdLib)
            {
                cacheKey += '\x1f';
                cacheKey += filesystem::toGenericUtf8(currentDir.lexically_normal());
            }

            if (const auto cached = gAppData.resolvedModulePaths.find(cacheKey);
                cached != gAppData.resolvedModulePaths.end())
                return cached->second;

            if (!isStdLib)
            {
                if (auto packagePath = gAppData.sourcePackages.resolve(modulePath, currentDir))
                {
                    (void)gAppData.sourcePackages.owns(filesystem::toUtf8(*packagePath));
                    gAppData.resolvedModulePaths.emplace(std::move(cacheKey), *packagePath);
                    return packagePath;
                }
            }

            const std::filesystem::path relativeModulePath = filesystem::fromUtf8(modulePath + ".wio").make_preferred();

            for (const auto& searchRoot : buildModuleSearchRoots(isStdLib, currentDir))
            {
                std::filesystem::path candidatePath = (searchRoot / relativeModulePath).make_preferred();
                std::error_code ec;
                if (std::filesystem::exists(candidatePath, ec) && !ec)
                {
                    if (isStdLib && !hasExactStandardModuleSpelling(searchRoot, relativeModulePath))
                    {
                        Logger::get().addError("Standard library import 'Std::{}' has noncanonical spelling. "
                                               "Std imports are case-sensitive; use the exact PascalCase filename.",
                                               modulePath);
                        return std::nullopt;
                    }
                    std::filesystem::path resolvedPath =
                        isStdLib
                            ? candidatePath.lexically_normal().make_preferred()
                            : filesystem::getCanonicalPath(std::filesystem::absolute(candidatePath)).make_preferred();
                    gAppData.resolvedModulePaths.emplace(std::move(cacheKey), resolvedPath);
                    return resolvedPath;
                }
            }

            gAppData.resolvedModulePaths.emplace(std::move(cacheKey), std::nullopt);
            return std::nullopt;
        }

        bool isOwnedPackageImport(const UseStatement& use, const std::filesystem::path& currentDir)
        {
            if (use.isStdLib || use.isCppHeader || gAppData.sourcePackages.empty()) return false;
            const auto path = resolveModuleSourcePath(use.modulePath, false, currentDir);
            return path && gAppData.sourcePackages.owns(filesystem::toUtf8(*path));
        }

        std::string formatModuleSearchRoots(bool isStdLib, const std::filesystem::path& currentDir)
        {
            std::string formattedRoots;
            const auto roots = buildModuleSearchRoots(isStdLib, currentDir);

            for (size_t i = 0; i < roots.size(); ++i)
            {
                formattedRoots += filesystem::toUtf8(roots[i]);
                if (i + 1 < roots.size())
                    formattedRoots += ", ";
            }

            return formattedRoots;
        }
    } // namespace

    Compiler::Compiler()
    {
        gAppData.argParser = Argonaut::Parser();
        gAppData.argParser.Add(Argonaut::Argument("FILE").Required().SetDescription("File to be compiled."))
            .Add(Argonaut::Argument("SINGLE-FILE")
                     .AddAlias("-S")
                     .AddAlias("--single-file")
                     .Flag()
                     .SetDescription("Imports are ignored (Built-in imports are not). It is treated as a single file."))
            .Add(Argonaut::Argument("SHOW-TOKENS")
                     .AddAlias("-t")
                     .AddAlias("--show-tokens")
                     .Flag()
                     .SetDescription("Shows tokens."))
            .Add(Argonaut::Argument("SHOW-AST")
                     .AddAlias("-a")
                     .AddAlias("--show-ast")
                     .Flag()
                     .SetDescription("Shows AST."))
            .Add(Argonaut::Argument("DRY-RUN")
                     .AddAlias("-d")
                     .AddAlias("--dry-run")
                     .Flag()
                     .SetDescription("Builds the AST but does not execute the program."))
            .Add(Argonaut::Argument("EMIT-CPP")
                     .AddAlias("--emit-cpp")
                     .Flag()
                     .SetDescription(
                         "Generates <file>.wio.cpp, keeps it on disk, and stops before native backend compilation."))
            .Add(Argonaut::Argument("EMIT-TYPED-WIR")
                     .AddAlias("--emit-typed-wir")
                     .Flag()
                     .SetDescription("Generates analyzed Typed WIR and stops before backend lowering."))
            .Add(Argonaut::Argument("EMIT-LOWERED-WIR")
                     .AddAlias("--emit-lowered-wir")
                     .Flag()
                     .SetDescription("Generates canonical Lowered WIR and stops before backend code generation."))
            .Add(Argonaut::Argument("EMIT-BYTECODE")
                     .AddAlias("--emit-bytecode")
                     .Flag()
                     .SetDescription("Generates a verified portable .wiob module and stops before native compilation."))
            .Add(Argonaut::Argument("DISASSEMBLE-BYTECODE")
                     .AddAlias("--disassemble-bytecode")
                     .Flag()
                     .SetDescription("Validates and prints a portable .wiob module instead of compiling source."))
            .Add(Argonaut::Argument("SHOW-BACKEND-INFO")
                     .AddAlias("--show-backend-info")
                     .Flag()
                     .SetDescription("Prints the resolved backend toolchain, paths, and normalized inputs."))
            .Add(Argonaut::Argument("NO-BUILTIN")
                     .AddAlias("-B")
                     .AddAlias("--no-builtin")
                     .Flag()
                     .SetDescription("Wio built-in library imports are ignored."))
            .Add(Argonaut::Argument("WARN-AS-ERROR")
                     .AddAlias("-w")
                     .AddAlias("--warn-as-error")
                     .Flag()
                     .SetDescription("Treat all warnings as errors."))
            .Add(Argonaut::Argument("RUN").AddAlias("-r").AddAlias("--run").Flag().SetDescription(
                "Compiles and then runs the output executable."))
            .Add(Argonaut::Argument("RUN-ARG")
                     .AddAlias("--run-arg")
                     .MultiValue()
                     .SetDescription("Adds a runtime argument when --run launches the output executable."))
            .Add(Argonaut::Argument("TARGET")
                     .AddAlias("--target")
                     .SetDescription("Selects backend output kind: exe, static, or shared."))
            .Add(Argonaut::Argument("OUTPUT")
                     .AddAlias("-o")
                     .AddAlias("--output")
                     .SetDescription("Overrides the backend output path."))
            .Add(Argonaut::Argument("INTERMEDIATE-DIR")
                     .AddAlias("--intermediate-dir")
                     .SetDescription("Overrides the directory used for non-emitted generated backend intermediates."))
            .Add(Argonaut::Argument("CPP-BACKEND")
                     .AddAlias("--cpp-backend")
                     .SetDescription("Selects C++ generation input: wir (default) or legacy (compatibility)."))
            .Add(Argonaut::Argument("IR-OUTPUT")
                     .AddAlias("--ir-output")
                     .SetDescription("Overrides the output path used by --emit-typed-wir or --emit-lowered-wir."))
            .Add(Argonaut::Argument("BYTECODE-OUTPUT")
                     .AddAlias("--bytecode-output")
                     .SetDescription("Overrides the .wiob output path used by --emit-bytecode."))
            .Add(Argonaut::Argument("NATIVE-REQUIREMENTS-OUTPUT")
                     .AddAlias("--native-requirements-output")
                     .SetDescription(
                         "Writes a native bridge requirements identity report; this does not enable cache reuse."))
            .Add(Argonaut::Argument("NATIVE-DEPENDENCIES-OUTPUT")
                     .AddAlias("--native-dependencies-output")
                     .SetDescription("Records native bridge file/toolchain dependencies without enabling cache reuse."))
            .Add(Argonaut::Argument("NATIVE-ADAPTER-CACHE")
                     .AddAlias("--native-adapter-cache")
                     .SetDescription(
                         "Enables validated project-local native adapter reuse with a private build cohort."))
            .Add(Argonaut::Argument("NATIVE-COHORT-OUTPUT")
                     .AddAlias("--native-cohort-output")
                     .SetDescription("Fresh private directory for the paired producer/bytecode and request receipt."))
            .Add(Argonaut::Argument("NATIVE-ADAPTER-REBUILD")
                     .AddAlias("--native-adapter-rebuild")
                     .Flag()
                     .SetDescription(
                         "Bypasses native adapter lookup and refreshes a valid cache entry after rebuilding."))
            .Add(Argonaut::Argument("BYTECODE-SIDECAR")
                     .AddAlias("--bytecode-sidecar")
                     .SetDescription(
                         "Emits a verified .wiob module beside a native thunk library from the same Lowered WIR."))
            .Add(Argonaut::Argument("BYTECODE-SIDECAR-KIND")
                     .AddAlias("--bytecode-sidecar-kind")
                     .SetDescription("Selects the paired bytecode contract: program (default) or library."))
            .Add(Argonaut::Argument("NATIVE-BRIDGE-ONLY")
                     .AddAlias("--native-bridge-only")
                     .Flag()
                     .SetDescription("Emits only native bridge dependencies; requires --bytecode-sidecar."))
            .Add(Argonaut::Argument("PROFILE-COMPILER")
                     .AddAlias("--profile-compiler")
                     .SetDescription("Writes a Chrome/Perfetto compiler phase trace to the selected JSON file."))
            .Add(Argonaut::Argument("INCLUDE-DIR")
                     .AddAlias("--include-dir")
                     .MultiValue()
                     .SetDescription("Adds an extra include directory for the backend C++ compiler."))
            .Add(Argonaut::Argument("MODULE-DIR")
                     .AddAlias("--module-dir")
                     .MultiValue()
                     .SetDescription("Adds an extra Wio module search directory for user imports."))
            .Add(Argonaut::Argument("PACKAGE-SOURCE")
                     .AddAlias("--package-source")
                     .MultiValue()
                     .SetDescription("Binds NAME=SOURCE_ROOT in an explicit source-package import context."))
            .Add(Argonaut::Argument("PACKAGE-FACADE")
                     .AddAlias("--package-facade")
                     .MultiValue()
                     .SetDescription("Binds NAME=FACADE_FILE for a source package; normally supplied by the project CLI."))
            .Add(Argonaut::Argument("PACKAGE-PROJECT")
                     .AddAlias("--package-project")
                     .SetDescription("Identifies the registered source package owning the current project."))
            .Add(Argonaut::Argument("PACKAGE-EXPORT")
                     .AddAlias("--package-export")
                     .MultiValue()
                     .SetDescription("Exports NAME=SUBMODULE from its package source root (slash-separated)."))
            .Add(Argonaut::Argument("PACKAGE-DEPENDENCY")
                     .AddAlias("--package-dependency")
                     .MultiValue()
                     .SetDescription("Declares OWNER=DEPENDENCY in the source graph; OWNER '.' denotes the root consumer."))
            .Add(Argonaut::Argument("LINK-DIR")
                     .AddAlias("--link-dir")
                     .MultiValue()
                     .SetDescription("Adds an extra library search directory for the backend C++ compiler."))
            .Add(Argonaut::Argument("LINK-LIB")
                     .AddAlias("--link-lib")
                     .MultiValue()
                     .SetDescription("Adds an extra library or library file for the backend C++ linker."))
            .Add(Argonaut::Argument("BACKEND-ARG")
                     .AddAlias("--backend-arg")
                     .MultiValue()
                     .SetDescription("Passes an extra raw argument to the backend C++ compiler."))
            .AutoHelp()
            .AutoVersion()
            .SetVersion(WIO_VERSION);
    }

    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    void Compiler::loadArgs(int argc, char* argv[]) const
    {
        try
        {
            gAppData.executablePath.clear();
            if (argc > 0 && argv != nullptr && argv[0] != nullptr && argv[0][0] != '\0')
            {
                std::error_code ec;
                gAppData.executablePath =
                    std::filesystem::weakly_canonical(std::filesystem::absolute(filesystem::fromUtf8(argv[0])), ec);
                if (ec)
                    gAppData.executablePath = std::filesystem::absolute(filesystem::fromUtf8(argv[0])).make_preferred();
                else
                    gAppData.executablePath = gAppData.executablePath.make_preferred();
            }

            gAppData.flags.setAll(false);
            // A standalone, read-only driver query: no source/AST/IR or output
            // directory is needed to validate package ABI requirements.
            gAppData.nativeToolchainInfo = argc == 2 && argv[1] != nullptr &&
                std::string_view(argv[1]) == "--native-toolchain-info";
            if (gAppData.nativeToolchainInfo)
                return;

            gAppData.argParser.Parse(argc, argv);
        }
        catch (const Argonaut::HelpRequestedException& e)
        {
            writeCliData("{}", e.what());
            // NOLINTNEXTLINE(concurrency-mt-unsafe)
            exit(EXIT_SUCCESS);
        }
        catch (const Argonaut::VersionRequestedException& e)
        {
            writeCliData("{}", e.what());
            // NOLINTNEXTLINE(concurrency-mt-unsafe)
            exit(EXIT_SUCCESS);
        }
        catch (const Argonaut::ParsePrepException& e)
        {
            exitWithCliError(common::formatString("Argument parse prep failed: {}", e.what()));
        }
        catch (const Argonaut::ParseException& e)
        {
            exitWithCliError(common::formatString("Argument parsing failed: {}", e.what()));
        }
        catch (const std::exception& e)
        {
            exitWithCliError(normalizeUserFacingExceptionMessage(e.what()));
        }
        catch (...)
        {
            exitWithCliError("Unknown command line error.");
        }

        try
        {

#define DEFINE_FLAG_VALUE(FLAG_ID, FLAG_NAME)                                                                          \
    auto FLAG_NAME##_Vec = gAppData.argParser.GetValuesOf<bool>(FLAG_ID);                                              \
    bool FLAG_NAME##_Val = (FLAG_NAME##_Vec).empty() ? false : (FLAG_NAME##_Vec).at(0);                                \
    gAppData.flags.set_##FLAG_NAME(FLAG_NAME##_Val)

            DEFINE_FLAG_VALUE("SINGLE-FILE", SingleFile);
            DEFINE_FLAG_VALUE("SHOW-TOKENS", ShowTokens);
            DEFINE_FLAG_VALUE("SHOW-AST", ShowAst);
            DEFINE_FLAG_VALUE("DRY-RUN", DryRun);
            DEFINE_FLAG_VALUE("EMIT-CPP", EmitCpp);
            DEFINE_FLAG_VALUE("EMIT-TYPED-WIR", EmitTypedWir);
            DEFINE_FLAG_VALUE("EMIT-LOWERED-WIR", EmitLoweredWir);
            DEFINE_FLAG_VALUE("EMIT-BYTECODE", EmitBytecode);
            DEFINE_FLAG_VALUE("DISASSEMBLE-BYTECODE", DisassembleBytecode);
            DEFINE_FLAG_VALUE("SHOW-BACKEND-INFO", ShowBackendInfo);
            DEFINE_FLAG_VALUE("NO-BUILTIN", NoBuiltin);
            DEFINE_FLAG_VALUE("WARN-AS-ERROR", WarnAsError);
            DEFINE_FLAG_VALUE("RUN", Run);

#undef DEFINE_FLAG_VALUE

            Logger::get().setWarningsAsErrors(gAppData.flags.get_WarnAsError());

            std::vector<std::string> buildTargetValues = gAppData.argParser.GetValuesOf<std::string>("TARGET");
            std::string buildTargetValue = buildTargetValues.empty() ? "exe" : buildTargetValues.front();
            gAppData.buildTarget = parseBuildTarget(buildTargetValue);
            const std::vector<std::string> cppBackendValues =
                gAppData.argParser.GetValuesOf<std::string>("CPP-BACKEND");
            gAppData.cppBackend = cppBackendValues.empty() ? "wir" : cppBackendValues.front();
            if (gAppData.cppBackend != "legacy" && gAppData.cppBackend != "wir")
                throw std::invalid_argument("--cpp-backend expects 'legacy' or 'wir'.");
        }
        catch (const std::exception& e)
        {
            exitWithCliError(normalizeUserFacingExceptionMessage(e.what()));
        }
    }

    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    int Compiler::compile() const
    {
        try
        {
            if (gAppData.nativeToolchainInfo)
            {
                writeCliData("{}", driver::NativeCompilerDriver::describeToolchain(getBackendCompilerPath()));
                return EXIT_SUCCESS;
            }

            configureSourcePackages();
            frontend::AnalysisOptions analysisOptions{.target = gAppData.buildTarget,
                                                       .canonicalAbiExports = gAppData.cppBackend == "wir",
                                                       .warningsAsErrors = gAppData.flags.get_WarnAsError(),
                                                       .emitDiagnostics = true};
            if (!gAppData.sourcePackages.empty())
            {
                analysisOptions.symbolVisibility = [packages = gAppData.sourcePackages](const common::Location& use,
                                                                                        const common::Location& declaration)
                { return packages.canAccess(use.file, declaration.file); };
            }
            frontend::AnalysisSession frontendSession(std::move(analysisOptions));
            auto frontendScope = frontendSession.activate();
            std::vector<std::string> filePaths = gAppData.argParser.GetValuesOf<std::string>("FILE");
            std::string filePathStr = filePaths.at(0);
            std::filesystem::path sourcePath =
                std::filesystem::absolute(filesystem::fromUtf8(filePathStr)).make_preferred();
            if (!gAppData.sourcePackages.empty() && std::filesystem::is_regular_file(sourcePath))
            {
                if (auto canonical = gAppData.sourcePackages.canonicalSource(filesystem::toUtf8(sourcePath)))
                    sourcePath = *canonical;
            }
            gAppData.basePath = sourcePath.parent_path();

            const std::vector<std::string> profilePaths =
                gAppData.argParser.GetValuesOf<std::string>("PROFILE-COMPILER");
            std::optional<common::profiling::Session> profileSession;
            if (!profilePaths.empty())
            {
                const std::filesystem::path profilePath =
                    std::filesystem::absolute(filesystem::fromUtf8(profilePaths.front())).make_preferred();
                std::error_code profileDirectoryError;
                if (profilePath.has_parent_path())
                    std::filesystem::create_directories(profilePath.parent_path(), profileDirectoryError);
                if (profileDirectoryError)
                {
                    WIO_LOG_FATAL("Compiler profile directory could not be created: {}",
                                  filesystem::toUtf8(profilePath.parent_path()));
                    return EXIT_FAILURE;
                }
                profileSession.emplace("Wio compiler", profilePath);
                if (!profileSession->active())
                {
                    WIO_LOG_FATAL("Compiler profile could not be opened: {}", filesystem::toUtf8(profilePath));
                    return EXIT_FAILURE;
                }
            }
            common::profiling::Scope compileScope("Compiler.Total");

            if (gAppData.flags.get_DisassembleBytecode())
            {
                if (gAppData.flags.get_EmitCpp() || gAppData.flags.get_EmitTypedWir() ||
                    gAppData.flags.get_EmitLoweredWir() || gAppData.flags.get_EmitBytecode() ||
                    gAppData.flags.get_DryRun() || gAppData.flags.get_Run())
                {
                    WIO_LOG_FATAL("--disassemble-bytecode cannot be combined with compile, emit, or run modes.");
                    return EXIT_FAILURE;
                }
                return disassembleBytecode(sourcePath);
            }

            common::profiling::Scope sourceReadScope("Frontend.ReadSource");
            std::string source = filesystem::readFile(sourcePath);
            sourceReadScope.stop();

            if (source.empty())
            {
                WIO_LOG_ERROR("File is empty or not found: {}", filePathStr);
                return EXIT_FAILURE;
            }

            filesystem::stripBOM(source);

            // 1. Lexer
            const std::string sourceDisplayPath =
                filesystem::toUtf8(std::filesystem::absolute(sourcePath).make_preferred());
            common::profiling::Scope lexerScope("Frontend.Lexer");
            Lexer lexer(source, sourceDisplayPath);
            auto tokens = lexer.lex();
            lexerScope.stop();

            if (gAppData.flags.get_ShowTokens())
            {
                dumpTokens(tokens);
            }

            // 2. Parser
            common::profiling::Scope parserScope("Frontend.Parser");
            Parser parser(std::move(tokens));
            auto program = parser.parseProgram();
            parserScope.stop();

            common::profiling::Scope importScope("Frontend.ImportMerge");

            // Imported module declarations are hoisted ahead of user source.
            // Diagnose source/alias collisions before that rewrite so the
            // result is stable and points at the `use` declaration instead of
            // leaking an internal Scope::define ordering error.
            validateImportAliasConflicts(program->statements);
            WIO_LOG_PROCESS_ERRORS(CompilationError);

            gAppData.loadedModules.clear();
            gAppData.resolvedModulePaths.clear();
            gAppData.moduleExportedSymbols.clear();
            gAppData.moduleDeclaresTopLevelRealms.clear();
            gAppData.requiredCppHeaders.clear();
            gAppData.loadedModules.insert(sourceDisplayPath);
            collectRequiredCppHeaders(program->statements, filesystem::fromUtf8(sourceDisplayPath),
                                      gAppData.requiredCppHeaders);

            validateSearchDirectories(gAppData.argParser.GetValuesOf<std::string>("MODULE-DIR"),
                                      "Module search directory");
            WIO_LOG_PROCESS_ERRORS(CompilationError);

            std::vector<NodePtr<Statement>> finalStatements;
            std::vector<NodePtr<Statement>> sourceStatements;

            for (auto& stmt : program->statements)
            {
                if (stmt->is<UseStatement>())
                {
                    auto useStmt = stmt->as<UseStatement>();
                    if (useStmt->isStdLib)
                    {
                        if (!gAppData.flags.get_NoBuiltin())
                        {
                            std::vector<std::string> importedSymbols;
                            bool declaresTopLevelRealms = false;
                            auto moduleProg = parseAndMerge(useStmt->modulePath, true, sourcePath.parent_path(),
                                                            &importedSymbols, &declaresTopLevelRealms);

                            if (!useStmt->aliasName.empty() && !useStmt->importAllIntoScope && !declaresTopLevelRealms)
                            {
                                finalStatements.push_back(wrapStatementsInAliasRealm(
                                    useStmt->aliasName, std::move(moduleProg->statements), useStmt->location()));
                            }
                            else
                            {
                                for (auto& modStmt : moduleProg->statements)
                                    finalStatements.push_back(std::move(modStmt));

                                if (!useStmt->aliasName.empty() || useStmt->importAllIntoScope)
                                {
                                    useStmt->importedSymbols = std::move(importedSymbols);
                                    finalStatements.push_back(std::move(stmt));
                                }
                            }
                        }
                    }
                    else
                    {
                        if (!gAppData.flags.get_SingleFile())
                        {
                            if (useStmt->isCppHeader)
                            {
                                finalStatements.push_back(std::move(stmt));
                            }
                            else
                            {
                                std::vector<std::string> importedSymbols;
                                bool declaresTopLevelRealms = false;
                                auto moduleProg =
                                    parseAndMerge(useStmt->modulePath, useStmt->isStdLib, sourcePath.parent_path(),
                                                  &importedSymbols, &declaresTopLevelRealms);

                                if (!useStmt->aliasName.empty() && !useStmt->importAllIntoScope &&
                                    !declaresTopLevelRealms && !isOwnedPackageImport(*useStmt, sourcePath.parent_path()))
                                {
                                    finalStatements.push_back(wrapStatementsInAliasRealm(
                                        useStmt->aliasName, std::move(moduleProg->statements), useStmt->location()));
                                }
                                else
                                {
                                    for (auto& modStmt : moduleProg->statements)
                                    {
                                        finalStatements.push_back(std::move(modStmt));
                                    }

                                    if (!useStmt->aliasName.empty() || useStmt->importAllIntoScope)
                                    {
                                        useStmt->importedSymbols = std::move(importedSymbols);
                                        finalStatements.push_back(std::move(stmt));
                                    }
                                }
                            }
                        }
                    }
                }
                else
                {
                    sourceStatements.push_back(std::move(stmt));
                }
            }

            // Option is part of the intrinsic container contract: Dict.Get
            // returns Option<V> even when user code does not explicitly import
            // std::option. Resolve it after ordinary imports so explicit aliases
            // retain their normal module-merge behavior. Imported modules are
            // hoisted ahead of the builtin declarations, and both are analyzed
            // before user code. Unlike object/component symbols, type aliases
            // are resolved in declaration order; appending builtin declarations
            // after user code made aliases such as std::UnitResult invisible,
            // while prepending them ahead of their own imports left Option's
            // Result references unresolved.
            if (!gAppData.flags.get_NoBuiltin())
            {
                auto optionProgram = parseAndMerge("Option", true, sourcePath.parent_path());
                finalStatements.insert(finalStatements.end(),
                                       std::make_move_iterator(optionProgram->statements.begin()),
                                       std::make_move_iterator(optionProgram->statements.end()));
            }

            finalStatements.insert(finalStatements.end(), std::make_move_iterator(sourceStatements.begin()),
                                   std::make_move_iterator(sourceStatements.end()));

            program->statements = std::move(finalStatements);
            (void)gAppData.sourcePackages.owns(sourceDisplayPath);
            program->sourceModules = gAppData.sourcePackages.modules();
            importScope.stop();

            // 3. Semantic Analysis
            common::profiling::Scope semanticScope("Semantic.Total");
            const auto frontendAnalysis = frontendSession.analyze(program);
            semanticScope.stop();

            if (!validateWirEmitOptions())
                return EXIT_FAILURE;

            const WirEmitKind wirEmitKind = requestedWirEmitKind();
            if (wirEmitKind != WirEmitKind::None)
            {
                WIO_LOG_PROCESS_WARNINGS();
                WIO_LOG_PROCESS_ERRORS(CompilationError);
                return emitWir(frontendAnalysis, sourcePath, wirEmitKind);
            }
            if (gAppData.flags.get_EmitBytecode())
            {
                WIO_LOG_PROCESS_WARNINGS();
                WIO_LOG_PROCESS_ERRORS(CompilationError);
                return emitBytecode(frontendAnalysis, sourcePath);
            }

            std::filesystem::path runtimeIncludeDir;
            std::filesystem::path sdkIncludeDir;
            std::vector<std::filesystem::path> systemIncludeDirs;
            std::vector<std::string> rawLinkDirs;
            std::vector<std::string> rawLinkLibraries;
            std::vector<std::string> rawBackendArgs;
            std::vector<std::string> outputPaths;
            std::vector<std::string> intermediateDirs;
            std::vector<std::string> rawIncludeDirs;
            std::vector<std::string> includeDirs;
            std::vector<std::string> linkDirs;
            std::vector<std::string> linkLibraries;
            std::vector<std::string> backendArgs;
            std::filesystem::path outputPath;
            std::optional<std::filesystem::path> intermediateDir;
            std::filesystem::path cppPath;
            std::filesystem::path runtimeLibraryPath;
            std::filesystem::path stdSourceDir;

            runtimeIncludeDir = getRuntimeIncludeDir();
            sdkIncludeDir = getSdkIncludeDir();
            systemIncludeDirs = getBackendSystemIncludeDirs(runtimeIncludeDir, sdkIncludeDir);
            validateBackendConfiguration(gAppData.requiredCppHeaders, sourcePath.parent_path(), systemIncludeDirs);

            rawLinkDirs = gAppData.argParser.GetValuesOf<std::string>("LINK-DIR");
            rawLinkLibraries = gAppData.argParser.GetValuesOf<std::string>("LINK-LIB");
            rawBackendArgs = gAppData.argParser.GetValuesOf<std::string>("BACKEND-ARG");
            outputPaths = gAppData.argParser.GetValuesOf<std::string>("OUTPUT");
            intermediateDirs = gAppData.argParser.GetValuesOf<std::string>("INTERMEDIATE-DIR");
            rawIncludeDirs = gAppData.argParser.GetValuesOf<std::string>("INCLUDE-DIR");

            includeDirs = normalizeDirectoryArguments(rawIncludeDirs);
            linkDirs = normalizeDirectoryArguments(rawLinkDirs, true);
            linkLibraries = normalizeLinkLibraries(rawLinkLibraries);
            backendArgs = normalizeBackendArguments(rawBackendArgs);

            outputPath = outputPaths.empty()
                             ? makeDefaultOutputPath(sourcePath, gAppData.buildTarget)
                             : std::filesystem::absolute(filesystem::fromUtf8(outputPaths.front())).make_preferred();

            outputPath = std::filesystem::absolute(outputPath).make_preferred();

            intermediateDir =
                intermediateDirs.empty()
                    ? std::nullopt
                    : std::optional<std::filesystem::path>(
                          std::filesystem::absolute(filesystem::fromUtf8(intermediateDirs.front())).make_preferred());

            cppPath =
                makeDefaultGeneratedCppPath(sourcePath, outputPath, intermediateDir, gAppData.flags.get_EmitCpp());

            runtimeLibraryPath = getRuntimeLibraryFile();
            stdSourceDir = getStdSourceDir();

            if (gAppData.flags.get_DryRun() && gAppData.flags.get_EmitCpp())
            {
                WIO_LOG_FATAL("--emit-cpp cannot be combined with --dry-run.");
                return EXIT_FAILURE;
            }

            if (gAppData.flags.get_Run() && gAppData.flags.get_EmitCpp())
            {
                WIO_LOG_FATAL("--emit-cpp cannot be combined with --run.");
                return EXIT_FAILURE;
            }

            WIO_LOG_PROCESS_WARNINGS();
            WIO_LOG_PROCESS_ERRORS(CompilationError);

            if (gAppData.flags.get_ShowBackendInfo())
            {
                logResolvedBackendInfo(sourcePath, cppPath, outputPath, runtimeIncludeDir, sdkIncludeDir, stdSourceDir,
                                       runtimeLibraryPath, systemIncludeDirs, includeDirs, linkDirs, linkLibraries,
                                       backendArgs);
            }

            if (gAppData.flags.get_DryRun())
            {
                WIO_LOG_INFO("Dry run completed successfully.");
                return EXIT_SUCCESS;
            }

            // 4. Code Generation
            const auto nativeBridgeFlags = gAppData.argParser.GetValuesOf<bool>("NATIVE-BRIDGE-ONLY");
            std::unique_ptr<codegen::NativeBuildLock> nativeBuildLock;
            nativeBuildLock = std::make_unique<codegen::NativeBuildLock>(outputPath);
            driver::NativeBuildState nativeState;
            auto& cppCode = nativeState.cppCode;
            auto& adapterCache = nativeState.adapterCache;
            const auto cacheDirectory = gAppData.argParser.GetValuesOf<std::string>("NATIVE-ADAPTER-CACHE");
            const auto rebuildFlags = gAppData.argParser.GetValuesOf<bool>("NATIVE-ADAPTER-REBUILD");
            const bool forceAdapter = !rebuildFlags.empty() && rebuildFlags.front();
            auto& cppSourceKey = nativeState.cppSourceKey;
            auto& cppSourceReused = nativeState.cppSourceReused;
            auto& buildWork = nativeState.work;
            std::string nativeRequirements;
            auto& nativeRequirementsSha256 = nativeState.requirementsSha256;
            std::string nativeCppSourceSha256;
            auto& nativeDependencies = nativeState.dependencies;
            std::filesystem::path nativeRequirementsOutputPath;
            std::filesystem::path nativeDependenciesOutputPath;
            std::filesystem::path bytecodeOutputPath;
            auto& nativeCohort = nativeState.cohort;
            struct BytecodeStaging final
            {
                std::filesystem::path path;
                ~BytecodeStaging()
                {
                    if (!path.empty())
                    {
                        std::error_code error;
                        std::filesystem::remove(path, error);
                    }
                }
            } bytecodeStaging;
            if (gAppData.cppBackend == "wir")
            {
                wir::typed::BuildOptions buildOptions;
                buildOptions.logicalModuleName = filesystem::toGenericUtf8(outputPath.stem());
                const bool emitsBytecodeSidecar =
                    !gAppData.argParser.GetValuesOf<std::string>("BYTECODE-SIDECAR").empty();
                const auto sidecarKinds = gAppData.argParser.GetValuesOf<std::string>("BYTECODE-SIDECAR-KIND");
                const bool programSidecar =
                    emitsBytecodeSidecar && (sidecarKinds.empty() || sidecarKinds.front() == "program");
                buildOptions.moduleKind = gAppData.buildTarget == BuildTarget::Executable || programSidecar
                                              ? wir::ModuleKind::Program
                                              : wir::ModuleKind::WioLibrary;
                pipeline::Request request;
                request.wir = std::move(buildOptions);
                auto loweringResult = pipeline::CompilerPipeline{}.run(frontendAnalysis, request);
                reportPipelineDiagnostics(loweringResult);
                WIO_LOG_PROCESS_ERRORS(CompilationError);

                if (emitsBytecodeSidecar)
                {
                    const auto sidecarPath = gAppData.argParser.GetValuesOf<std::string>("BYTECODE-SIDECAR").front();
                    bytecodeOutputPath = std::filesystem::absolute(filesystem::fromUtf8(sidecarPath)).make_preferred();
                    const auto normalizedSidecar = bytecodeOutputPath.lexically_normal();
                    if (normalizedSidecar == outputPath.lexically_normal() ||
                        normalizedSidecar == cppPath.lexically_normal() ||
                        normalizedSidecar == sourcePath.lexically_normal())
                    {
                        WIO_LOG_FATAL("Bytecode sidecar must use a distinct output path.");
                        return EXIT_FAILURE;
                    }
                    bytecodeStaging.path = makeBackendStagingPath(bytecodeOutputPath);
                    if (writeBytecode(loweringResult.lowered(), bytecodeStaging.path, false) != EXIT_SUCCESS)
                        return EXIT_FAILURE;
                }

                nativeRequirementsOutputPath = nativeRequirementsPath(
                    sourcePath, {outputPath, cppPath, bytecodeOutputPath,
                                 filesystem::fromUtf8(filesystem::toUtf8(outputPath) + ".build-lock")});
                nativeDependenciesOutputPath =
                    nativeRequirementsPath(sourcePath,
                                           {outputPath, cppPath, bytecodeOutputPath, nativeRequirementsOutputPath,
                                            filesystem::fromUtf8(filesystem::toUtf8(outputPath) + ".build-lock")},
                                           "NATIVE-DEPENDENCIES-OUTPUT");
                if (!nativeRequirementsOutputPath.empty() || !nativeDependenciesOutputPath.empty())
                {
                    const auto requirements = codegen::WirNativeRequirements::build(loweringResult.lowered());
                    nativeRequirements = requirements.toJson();
                    nativeRequirementsSha256 = requirements.sha256;
                    nativeCppSourceSha256 = requirements.cppSourceSha256;
                }

                codegen::WirCppBackendOptions backendOptions;
                backendOptions.emitMain = gAppData.buildTarget == BuildTarget::Executable;
                backendOptions.deferModuleGlobals = gAppData.buildTarget == BuildTarget::SharedLibrary;
                backendOptions.emitNativeTaskSidecars = emitsBytecodeSidecar;
                const auto bridgeOnlyFlags = gAppData.argParser.GetValuesOf<bool>("NATIVE-BRIDGE-ONLY");
                backendOptions.nativeBridgeOnly = !bridgeOnlyFlags.empty() && bridgeOnlyFlags.front();
                backendOptions.verifyInput = false;
                if (!cacheDirectory.empty())
                {
                    try
                    {
                        adapterCache =
                            std::make_unique<codegen::NativeAdapterCache>(filesystem::fromUtf8(cacheDirectory.front()));
                        std::string configuration = WIO_VERSION;
                        for (const bool option : {backendOptions.emitMain, backendOptions.emitLineDirectives,
                                                  backendOptions.emitComments, backendOptions.emitNativeTaskSidecars,
                                                  backendOptions.nativeBridgeOnly, backendOptions.deferModuleGlobals})
                            configuration += option ? ":1" : ":0";
                        cppSourceKey = codegen::NativeAdapterCache::sourceKey(nativeCppSourceSha256,
                                                                              getExecutablePath(), configuration);
                        cppSourceReused = !forceAdapter && adapterCache->restoreSource(cppSourceKey, cppCode);
                        buildWork.sourceCacheStatus = cppSourceReused ? "hit" : "miss";
                    }
                    catch (const std::exception& error)
                    {
                        buildWork.sourceCacheStatus = "unavailable";
                        adapterCache.reset();
                        WIO_LOG_WARN("Native adapter cache is unavailable; building without reuse: {}", error.what());
                    }
                }
                if (!cppSourceReused)
                {
                    ++buildWork.cppGenerationInvocations;
                    auto generation =
                        pipeline::CompilerPipeline{}.generateCpp(loweringResult.lowered(), backendOptions);
                    reportPipelineDiagnostics(generation);
                    WIO_LOG_PROCESS_ERRORS(CompilationError);
                    cppCode = generation.takeCpp();
                }
            }
            else
            {
                codegen::CppGenerator generator(gAppData.buildTarget);
                cppCode = generator.generate(program);
            }

            std::error_code intermediateDirEc;
            if (cppPath.has_parent_path())
                std::filesystem::create_directories(cppPath.parent_path(), intermediateDirEc);
            if (intermediateDirEc)
            {
                WIO_LOG_FATAL("Generated C++ output directory could not be created: {}",
                              filesystem::toUtf8(cppPath.parent_path()));
                return EXIT_FAILURE;
            }

            common::profiling::Scope generatedWriteScope("Backend.Cpp.Write");
            if (!filesystem::writeFilepath(cppCode, cppPath))
            {
                WIO_LOG_FATAL("Generated C++ output could not be written to: {}", filesystem::toUtf8(cppPath));
                return EXIT_FAILURE;
            }
            generatedWriteScope.stop();

            if (cppSourceReused)
                WIO_LOG_INFO("Reused native adapter C++ (no C++ generation): {}", pathToDisplayString(cppPath));
            else
                WIO_LOG_INFO("Generated C++ output: {}", pathToDisplayString(cppPath));

            if (gAppData.flags.get_EmitCpp())
                return EXIT_SUCCESS;

            driver::NativeBuildRequest nativeRequest{
                .target = gAppData.buildTarget,
                .compiler = getBackendCompilerPath(),
                .archiver = gAppData.buildTarget == BuildTarget::StaticLibrary ? getBackendArchiverPath()
                                                                               : std::filesystem::path{},
                .generator = getExecutablePath(),
                .version = WIO_VERSION,
                .cppPath = cppPath,
                .outputPath = outputPath,
                .runtimeIncludeDir = runtimeIncludeDir,
                .sdkIncludeDir = sdkIncludeDir,
                .runtimeLibraryPath = runtimeLibraryPath,
                .systemIncludeDirs = systemIncludeDirs,
                .includeDirs = includeDirs,
                .linkDirs = linkDirs,
                .linkLibraries = linkLibraries,
                .backendArgs = backendArgs,
                .requirementsOutput = nativeRequirementsOutputPath,
                .dependenciesOutput = nativeDependenciesOutputPath,
                .bytecodeOutput = bytecodeOutputPath,
                .cacheDirectory = cacheDirectory.empty() ? std::string{} : cacheDirectory.front(),
                .forceRebuild = forceAdapter,
                .run = gAppData.flags.get_Run(),
                .runArguments = gAppData.argParser.GetValuesOf<std::string>("RUN-ARG")};
            const auto cohorts = gAppData.argParser.GetValuesOf<std::string>("NATIVE-COHORT-OUTPUT");
            if (!cohorts.empty())
                nativeRequest.cohortOutput = filesystem::fromUtf8(cohorts.front());
            nativeState.bytecodeStagingPath = bytecodeStaging.path;
            const int backendPhaseResult = driver::NativeCompilerDriver{}.build(nativeRequest, nativeState);

            std::error_code cleanupEc;
            std::filesystem::remove(cppPath, cleanupEc);
            if (cleanupEc)
            {
                WIO_LOG_WARN("Could not remove generated intermediate C++ file '{}': {}", filesystem::toUtf8(cppPath),
                             cleanupEc.message());
            }

            if (backendPhaseResult == EXIT_SUCCESS && !bytecodeStaging.path.empty())
            {
                std::string replaceError;
                if (!replaceBackendOutputWithRetry(bytecodeStaging.path, bytecodeOutputPath, replaceError))
                {
                    WIO_LOG_FATAL("Bytecode sidecar could not replace '{}': {}", filesystem::toUtf8(bytecodeOutputPath),
                                  replaceError);
                    return EXIT_FAILURE;
                }
                WIO_LOG_INFO("Generated bytecode output: {}", filesystem::toGenericUtf8(bytecodeOutputPath));
            }
            if (backendPhaseResult == EXIT_SUCCESS && !nativeDependenciesOutputPath.empty() &&
                writeNativeRequirements(nativeDependencies, nativeDependenciesOutputPath, "dependencies") !=
                    EXIT_SUCCESS)
                return EXIT_FAILURE;
            if (backendPhaseResult == EXIT_SUCCESS && !nativeRequirementsOutputPath.empty() &&
                writeNativeRequirements(nativeRequirements, nativeRequirementsOutputPath) != EXIT_SUCCESS)
                return EXIT_FAILURE;
            if (backendPhaseResult == EXIT_SUCCESS && nativeCohort)
                nativeCohort->commit();
            return backendPhaseResult;
        }
        catch (const CompilationError&)
        {
            return EXIT_FAILURE;
        }
        catch (const common::ExceptionWithLocation& e)
        {
            logCompilerExceptionDiagnostic(e);
            return EXIT_FAILURE;
        }
        catch (const common::Exception& e)
        {
            logCompilerExceptionDiagnostic(e);
            return EXIT_FAILURE;
        }
        catch (const frontend::SourcePackageError& e)
        {
            logPlainDiagnosticError("package", e.what());
            return EXIT_FAILURE;
        }
        catch (const std::exception& e)
        {
            WIO_LOG_FATAL("Unhandled compiler failure: {}", e.what());
            return EXIT_FAILURE;
        }
    }

    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    sema::TypeContext& Compiler::getTypeContext() const
    {
        return sema::TypeContext::current();
    }

    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    CompilerFlags Compiler::getFlags() const
    {
        return gAppData.flags;
    }

    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    BuildTarget Compiler::getBuildTarget() const
    {
        return gAppData.buildTarget;
    }

    Compiler& Compiler::get()
    {
        static Compiler instance;
        return instance;
    }

    Ref<Program> Compiler::parseAndMerge(const std::string& modulePath, bool isStdLib,
                                         const std::filesystem::path& currentDir,
                                         std::vector<std::string>* exportedSymbols, bool* declaresTopLevelRealms)
    {
        common::profiling::Scope resolveScope("Frontend.Import.Resolve");
        std::optional<std::filesystem::path> resolvedModulePath =
            resolveModuleSourcePath(modulePath, isStdLib, currentDir);
        resolveScope.stop();
        if (!resolvedModulePath.has_value())
        {
            Logger::get().addError("Module file was not found: {}.wio (searched in: {})", modulePath,
                                   formatModuleSearchRoots(isStdLib, currentDir));
            WIO_LOG_PROCESS_ERRORS(CompilationError);
            return makeNodePtr<Program>(std::vector<NodePtr<Statement>>{});
        }

        const std::filesystem::path& actualPath = *resolvedModulePath;
        std::string absolutePath = filesystem::toUtf8(actualPath);

        if (gAppData.loadedModules.contains(absolutePath))
        {
            if (exportedSymbols)
            {
                if (const auto it = gAppData.moduleExportedSymbols.find(absolutePath);
                    it != gAppData.moduleExportedSymbols.end())
                    *exportedSymbols = it->second;
            }
            if (declaresTopLevelRealms)
            {
                if (const auto it = gAppData.moduleDeclaresTopLevelRealms.find(absolutePath);
                    it != gAppData.moduleDeclaresTopLevelRealms.end())
                    *declaresTopLevelRealms = it->second;
            }
            return makeNodePtr<Program>(std::vector<NodePtr<Statement>>{});
        }
        gAppData.loadedModules.insert(absolutePath);

        common::profiling::Scope readScope("Frontend.Import.Read");
        std::string source = filesystem::readFile(actualPath);
        readScope.stop();
        if (source.empty())
        {
            Logger::get().addError("Module file is empty or not found: {}", filesystem::toUtf8(actualPath));
            WIO_LOG_PROCESS_ERRORS(CompilationError);
            return makeNodePtr<Program>(std::vector<NodePtr<Statement>>{});
        }
        filesystem::stripBOM(source);

        common::profiling::Scope lexerScope("Frontend.Import.Lexer");
        Lexer lexer(source, filesystem::toUtf8(actualPath));
        auto tokens = lexer.lex();
        lexerScope.stop();
        common::profiling::Scope parserScope("Frontend.Import.Parser");
        Parser parser(std::move(tokens));
        auto subProgram = parser.parseProgram();
        parserScope.stop();
        // A recovered parser error leaves a deliberately incomplete AST. Do not
        // merge that tree into the importing program: semantic analysis would
        // otherwise diagnose every symbol omitted by recovery as an unrelated
        // error and hide the actual syntax failure in a cascade.
        WIO_LOG_PROCESS_ERRORS(CompilationError);
        common::profiling::Scope metadataScope("Frontend.Import.Metadata");
        collectRequiredCppHeaders(subProgram->statements, actualPath, gAppData.requiredCppHeaders);
        const bool moduleDeclaresTopLevelRealms = hasDeclaredTopLevelRealms(subProgram->statements);

        std::vector<std::string> moduleExportedSymbols = collectExportedSymbols(subProgram->statements);
        if (isStdLib)
        {
            moduleExportedSymbols.clear();
            for (const auto& statement : subProgram->statements)
            {
                const auto* realm = statement ? statement->as<RealmDeclaration>() : nullptr;
                if (!realm || !realm->name || realm->name->token.value != "Std")
                    continue;
                for (const auto& name : collectExportedSymbols(realm->statements))
                    moduleExportedSymbols.push_back("Std::" + name);
            }
        }
        metadataScope.stop();
        gAppData.moduleExportedSymbols[absolutePath] = moduleExportedSymbols;
        gAppData.moduleDeclaresTopLevelRealms[absolutePath] = moduleDeclaresTopLevelRealms;
        if (exportedSymbols)
            *exportedSymbols = moduleExportedSymbols;
        if (declaresTopLevelRealms)
            *declaresTopLevelRealms = moduleDeclaresTopLevelRealms;

        std::vector<NodePtr<Statement>> mergedStatements;

        for (auto& stmt : subProgram->statements)
        {
            if (stmt->is<UseStatement>())
            {
                auto useStmt = stmt->as<UseStatement>();
                if (useStmt->isStdLib)
                {
                    if (!gAppData.flags.get_NoBuiltin())
                    {
                        std::vector<std::string> childExportedSymbols;
                        bool childDeclaresTopLevelRealms = false;
                        auto childProgram = parseAndMerge(useStmt->modulePath, true, actualPath.parent_path(),
                                                          &childExportedSymbols, &childDeclaresTopLevelRealms);

                        if (!useStmt->aliasName.empty() && !useStmt->importAllIntoScope && !childDeclaresTopLevelRealms)
                        {
                            mergedStatements.push_back(wrapStatementsInAliasRealm(
                                useStmt->aliasName, std::move(childProgram->statements), useStmt->location()));
                        }
                        else
                        {
                            for (auto& childStmt : childProgram->statements)
                            {
                                mergedStatements.push_back(std::move(childStmt));
                            }

                            if (!useStmt->aliasName.empty() || useStmt->importAllIntoScope)
                            {
                                useStmt->importedSymbols = std::move(childExportedSymbols);
                                mergedStatements.push_back(std::move(stmt));
                            }
                        }
                    }
                }
                else
                {
                    if (!gAppData.flags.get_SingleFile())
                    {
                        if (useStmt->isCppHeader)
                        {
                            mergedStatements.push_back(std::move(stmt));
                        }
                        else
                        {
                            std::vector<std::string> childExportedSymbols;
                            bool childDeclaresTopLevelRealms = false;
                            auto childProgram =
                                parseAndMerge(useStmt->modulePath, useStmt->isStdLib, actualPath.parent_path(),
                                              &childExportedSymbols, &childDeclaresTopLevelRealms);

                            if (!useStmt->aliasName.empty() && !useStmt->importAllIntoScope &&
                                !childDeclaresTopLevelRealms && !isOwnedPackageImport(*useStmt, actualPath.parent_path()))
                            {
                                mergedStatements.push_back(wrapStatementsInAliasRealm(
                                    useStmt->aliasName, std::move(childProgram->statements), useStmt->location()));
                            }
                            else
                            {
                                for (auto& childStmt : childProgram->statements)
                                {
                                    mergedStatements.push_back(std::move(childStmt));
                                }

                                if (!useStmt->aliasName.empty() || useStmt->importAllIntoScope)
                                {
                                    useStmt->importedSymbols = std::move(childExportedSymbols);
                                    mergedStatements.push_back(std::move(stmt));
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                mergedStatements.push_back(std::move(stmt));
            }
        }

        return makeNodePtr<Program>(std::move(mergedStatements));
    }
} // namespace wio
