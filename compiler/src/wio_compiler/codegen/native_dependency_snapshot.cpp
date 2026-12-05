#include "wio/codegen/native_dependency_snapshot.h"
#include "wio/codegen/native_cpp_cache_policy.h"

#include "std_hash.h"
#include "detail/sha256_state.h"
#include "std_serialization.h"
#include "wio/common/filesystem/filesystem.h"
#include "wio/common/profiling.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#else
#include <sys/stat.h>
#endif

namespace wio::codegen
{
    namespace
    {
        constexpr std::size_t FileLimit = 512 * 1024 * 1024;
        constexpr std::size_t TotalLimit = 1024 * 1024 * 1024;
        constexpr std::size_t DependencyLimit = 4 * 1024 * 1024;
        constexpr std::size_t InputLimit = 16384;

        class FileDigest final
        {
        public:
            FileDigest()
            {
#ifdef _WIN32
                struct Provider final
                {
                    BCRYPT_ALG_HANDLE handle = nullptr;
                    Provider()
                    {
                        if (BCryptOpenAlgorithmProvider(&handle, BCRYPT_SHA256_ALGORITHM, MS_PRIMITIVE_PROVIDER, 0) < 0)
                            handle = nullptr;
                    }
                    ~Provider()
                    {
                        if (handle)
                            BCryptCloseAlgorithmProvider(handle, 0);
                    }
                };
                static Provider provider;
                if (provider.handle && BCryptCreateHash(provider.handle, &hash_, nullptr, 0, nullptr, 0, 0) < 0)
                    hash_ = nullptr;
#endif
            }

            ~FileDigest()
            {
#ifdef _WIN32
                if (hash_)
                    BCryptDestroyHash(hash_);
#endif
            }

            bool update(std::string_view bytes)
            {
#ifdef _WIN32
                if (hash_)
                    return BCryptHashData(hash_, reinterpret_cast<PUCHAR>(const_cast<char*>(bytes.data())),
                                          static_cast<ULONG>(bytes.size()), 0) >= 0;
#endif
                portable_.update(bytes);
                return true;
            }

            bool finish(std::string& digest)
            {
#ifdef _WIN32
                if (hash_)
                {
                    std::array<unsigned char, 32> bytes{};
                    if (BCryptFinishHash(hash_, bytes.data(), static_cast<ULONG>(bytes.size()), 0) < 0)
                        return false;
                    constexpr char hex[] = "0123456789abcdef";
                    digest.clear();
                    digest.reserve(64);
                    for (const auto byte : bytes)
                    {
                        digest += hex[byte >> 4];
                        digest += hex[byte & 15];
                    }
                    return true;
                }
#endif
                digest = portable_.hexDigest();
                return true;
            }

        private:
            runtime::std_hash::detail::Sha256State portable_;
#ifdef _WIN32
            BCRYPT_HASH_HANDLE hash_ = nullptr;
#endif
        };

        bool preprocessingOptionTakesValue(std::string_view argument)
        {
            return argument == "-I" || argument == "-D" || argument == "-U" || argument == "-isystem" ||
                   argument == "-iquote" || argument == "-include" || argument == "-imacros" ||
                   argument == "-isysroot" || argument == "--sysroot" || argument == "-target" ||
                   argument == "--target";
        }

        std::pair<bool, std::string> environmentValue(const char* name)
        {
#ifdef _WIN32
            std::wstring key;
            for (const char* c = name; *c; ++c)
                key += static_cast<wchar_t>(*c);
            SetLastError(ERROR_SUCCESS);
            const auto required = GetEnvironmentVariableW(key.c_str(), nullptr, 0);
            if (required == 0)
                return {GetLastError() != ERROR_ENVVAR_NOT_FOUND, {}};
            std::wstring value(required, L'\0');
            const auto copied = GetEnvironmentVariableW(key.c_str(), value.data(), required);
            if (copied >= required)
                throw std::runtime_error("Native dependency environment changed while being read");
            value.resize(copied);
            return {true, common::filesystem::toUtf8(std::filesystem::path(value))};
#else
            const auto* value = std::getenv(name);
            return {value != nullptr, value ? value : ""};
#endif
        }

        std::string pathText(const std::filesystem::path& path)
        {
            return common::filesystem::toGenericUtf8(std::filesystem::absolute(path).lexically_normal());
        }

        std::string resolvedText(const std::filesystem::path& path)
        {
            std::error_code error;
            const auto resolved = std::filesystem::weakly_canonical(path, error);
            return error ? pathText(path) : pathText(resolved);
        }

        bool samePath(const std::filesystem::path& left, const std::filesystem::path& right)
        {
            std::error_code error;
            if (std::filesystem::equivalent(left, right, error) && !error)
                return true;
            auto a = resolvedText(left);
            auto b = resolvedText(right);
#ifdef _WIN32
            const auto lower = [](unsigned char c) { return static_cast<char>(std::tolower(c)); };
            std::ranges::transform(a, a.begin(), lower);
            std::ranges::transform(b, b.begin(), lower);
#endif
            return a == b;
        }

        struct FileIdentity final
        {
            std::uint64_t volume = 0;
            std::uint64_t file = 0;
            bool valid = false;
            bool missing = false;
        };

        FileIdentity fileIdentity(const std::filesystem::path& path)
        {
#ifdef _WIN32
            // Follow reparse points, just like filesystem::equivalent. Query
            // current identities, not identities saved by an earlier build.
            const auto handle =
                CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
            if (handle == INVALID_HANDLE_VALUE)
            {
                const auto error = GetLastError();
                return {0, 0, false, error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND};
            }
            BY_HANDLE_FILE_INFORMATION info{};
            const bool success = GetFileInformationByHandle(handle, &info) != 0;
            CloseHandle(handle);
            const auto file = (static_cast<std::uint64_t>(info.nFileIndexHigh) << 32) | info.nFileIndexLow;
            return {info.dwVolumeSerialNumber, file, success && file != 0, false};
#else
            struct stat info{};
            if (::stat(path.c_str(), &info) != 0)
                return {0, 0, false, errno == ENOENT || errno == ENOTDIR};
            return {static_cast<std::uint64_t>(info.st_dev), static_cast<std::uint64_t>(info.st_ino), info.st_ino != 0,
                    false};
#endif
        }

        struct ProtectedPath final
        {
            std::filesystem::path path;
            std::string resolved;
            FileIdentity identity;

            explicit ProtectedPath(const std::filesystem::path& value)
                : path(value), resolved(resolvedText(value)), identity(fileIdentity(value))
            {
#ifdef _WIN32
                std::ranges::transform(resolved, resolved.begin(),
                                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
#endif
            }

            bool aliases(const ProtectedPath& other) const
            {
                if (resolved == other.resolved)
                    return true;
                if (identity.valid && other.identity.valid)
                    return identity.volume == other.identity.volume && identity.file == other.identity.file;
                if (identity.missing || other.identity.missing)
                    return false;
                // Unsupported file identities or access errors must not weaken
                // the original equivalence check on unusual filesystems.
                std::error_code error;
                return std::filesystem::equivalent(path, other.path, error) && !error;
            }
        };

        std::string trim(std::string value)
        {
            const auto begin = value.find_first_not_of(" \r\n\t");
            if (begin == std::string::npos)
                return {};
            return value.substr(begin, value.find_last_not_of(" \r\n\t") - begin + 1);
        }

        std::string jsonArray(const std::vector<std::string>& values)
        {
            std::string out = "[";
            for (const auto& value : values)
            {
                if (out.size() != 1)
                    out += ',';
                out += runtime::std_serialization::JsonQuote(value);
            }
            return out + ']';
        }
    } // namespace

    NativeDependencySnapshot::NativeDependencySnapshot(NativeDependencyConfig config, Runner runner)
        : config_(std::move(config)), runner_(std::move(runner))
    {
        if (const auto resolved = resolveTool(common::filesystem::toUtf8(config_.compiler)); !resolved.empty())
            config_.compiler = resolved;
    }

    void NativeDependencySnapshot::reason(std::string message)
    {
        if (std::ranges::find(reasons_, message) == reasons_.end())
            reasons_.push_back(std::move(message));
    }

    bool NativeDependencySnapshot::readBounded(const std::filesystem::path& path, std::string& bytes,
                                               std::size_t limit) const
    {
        std::error_code error;
        const auto size = std::filesystem::file_size(common::filesystem::operationPath(path), error);
        if (error || size > limit)
            return false;
        bytes.resize(static_cast<std::size_t>(size));
        std::ifstream stream(common::filesystem::operationPath(path), std::ios::binary);
        if (!stream || !stream.read(bytes.data(), static_cast<std::streamsize>(bytes.size())))
            return false;
        // A file growing during the read is not a coherent observation either.
        return stream.peek() == std::char_traits<char>::eof();
    }

    bool NativeDependencySnapshot::hashBounded(const std::filesystem::path& path, std::string& digest,
                                               std::uintmax_t& bytes, std::size_t limit) const
    {
        std::error_code error;
        const auto size = std::filesystem::file_size(common::filesystem::operationPath(path), error);
        if (error || size > limit)
            return false;
        std::ifstream stream(common::filesystem::operationPath(path), std::ios::binary);
        if (!stream)
            return false;
        FileDigest state;
        std::array<char, 64 * 1024> buffer;
        auto remaining = size;
        while (remaining != 0)
        {
            const auto count = static_cast<std::size_t>(std::min<std::uintmax_t>(remaining, buffer.size()));
            if (!stream.read(buffer.data(), static_cast<std::streamsize>(count)))
                return false;
            if (!state.update(std::string_view(buffer.data(), count)))
                return false;
            remaining -= count;
        }
        // Preserve bounded-read behavior: a shrinking file fails a read and
        // growth beyond the initial size must not authorize an observation.
        if (stream.peek() != std::char_traits<char>::eof() || stream.bad())
            return false;
        if (!state.finish(digest))
            return false;
        bytes = size;
        return true;
    }

    void NativeDependencySnapshot::addInput(const std::filesystem::path& path, std::string_view role)
    {
        const auto key = pathText(path);
        if (inputs_.contains(key))
            return;
        if (observedPaths_.size() >= InputLimit)
        {
            reason("input-count-limit");
            return;
        }
        observedPaths_.push_back(path);
        std::string digest;
        std::uintmax_t bytes = 0;
        if (!hashBounded(path, digest, bytes, std::min(FileLimit, TotalLimit - hashedBytes_)))
        {
            reason("unreadable-or-oversized-input: " + key);
            return;
        }
        hashedBytes_ += static_cast<std::size_t>(bytes);
        inputs_.emplace(key, Input{key, resolvedText(path), std::move(digest), std::string(role), bytes});
    }

    std::filesystem::path NativeDependencySnapshot::resolveTool(const std::string& value) const
    {
        const auto name = common::filesystem::fromUtf8(trim(value));
        if (name.empty())
            return {};
        if (name.has_parent_path())
            return std::filesystem::absolute(name);
        std::vector<std::filesystem::path> directories{config_.compiler.parent_path()};
        const auto [hasPath, environment] = environmentValue("PATH");
        if (hasPath)
        {
            std::stringstream parts(environment);
            std::string part;
#ifdef _WIN32
            constexpr char separator = ';';
#else
            constexpr char separator = ':';
#endif
            while (std::getline(parts, part, separator))
                directories.push_back(part.empty() ? std::filesystem::current_path()
                                                   : common::filesystem::fromUtf8(part));
        }
        for (const auto& directory : directories)
        {
            auto candidate = directory / name;
#ifdef _WIN32
            if (!candidate.has_extension())
                candidate += ".exe";
#endif
            std::error_code error;
            if (std::filesystem::is_regular_file(candidate, error))
                return std::filesystem::absolute(candidate);
        }
        return {};
    }

    std::string NativeDependencySnapshot::probe(const std::string& argument)
    {
        // Only share successful queries inside this observation. The separate
        // post-build snapshot must query the current toolchain independently.
        if (const auto found = probeResults_.find(argument); found != probeResults_.end())
            return found->second;
        const auto result = runner_({common::filesystem::toUtf8(config_.compiler), argument});
        if (result.exitCode != 0 || result.output.size() > DependencyLimit)
        {
            reason("toolchain-probe-failed: " + argument);
            return {};
        }
        const auto value = trim(result.output);
        probes_[argument] = runtime::std_hash::Sha256(value);
        probeResults_[argument] = value;
        return value;
    }

    bool NativeDependencySnapshot::preprocessingArguments(std::vector<std::string>& result)
    {
        // Never forward unknown user flags to an extra process. In particular,
        // response files, plugins, dependency/output flags and modules can have
        // side effects or add inputs not represented by a Make dependency file.
        const auto& arguments = config_.compileArguments;
        bool safe = true;
        for (std::size_t i = 0; i < arguments.size(); ++i)
        {
            const auto& arg = arguments[i];
            if (preprocessingOptionTakesValue(arg))
            {
                if (++i == arguments.size())
                {
                    reason("missing-option-value: " + arg);
                    return false;
                }
                result.push_back(arg);
                result.push_back(arguments[i]);
            }
            else if (arg == "-shared" || arg == "-static" || arg == "-Wa,-mbig-obj")
            {
                // Recorded in the ordered invocation, not a preprocessor option.
            }
            else if (arg == "-march=native" || arg == "-mtune=native" || arg == "-mcpu=native")
            {
                // The same flag spelling can expand differently on another CPU.
                // Until that expansion is fingerprinted, retain one-shot builds.
                safe = false;
                reason("host-cpu-option-unclassified: " + arg);
            }
            else if (arg == "-pthread" || arg == "-fPIC" || arg == "-fpic" || arg == "-fPIE" ||
                     arg == "-fno-exceptions" || arg == "-fno-rtti" || arg == "-fexceptions" || arg == "-frtti" ||
                     arg == "-ffast-math" || arg == "-fno-fast-math" || arg == "-fwrapv" ||
                     arg == "-fno-strict-aliasing" || arg == "-pedantic" || arg == "-pedantic-errors" || arg == "-w" ||
                     arg == "-g" || arg == "-g0" || arg.starts_with("-std=") || arg.starts_with("--sysroot=") ||
                     arg.starts_with("--target=") || arg.starts_with("-march=") || arg.starts_with("-mtune=") ||
                     arg == "-m32" || arg == "-m64" || arg == "-O0" || arg == "-O1" || arg == "-O2" || arg == "-O3" ||
                     arg == "-Os" || arg == "-Oz" || arg == "-Ofast" || arg == "-Og" ||
                     (arg.size() > 2 && (arg.starts_with("-I") || arg.starts_with("-D") || arg.starts_with("-U"))) ||
                     (arg.starts_with("-W") && !arg.starts_with("-Wp,") && !arg.starts_with("-Wa,") &&
                      !arg.starts_with("-Wl,")))
            {
                result.push_back(arg);
            }
            else
            {
                safe = false;
                reason("unclassified-compile-option: " + arg);
            }
        }
        return safe;
    }

    bool NativeDependencySnapshot::linkArgumentsUnderstood()
    {
        const auto& arguments = config_.linkArguments;
        for (std::size_t i = 0; i < arguments.size(); ++i)
        {
            const auto& arg = arguments[i];
#ifdef __APPLE__
            if (i + 3 < arguments.size() && arg == "-Xlinker" && arguments[i + 1] == "-install_name" &&
                arguments[i + 2] == "-Xlinker" && arguments[i + 3].starts_with("@rpath/") &&
                arguments[i + 3].find_first_of(",\r\n") == std::string::npos)
            {
                i += 3;
                continue;
            }
#endif
            if (arg == "-L" || arg == "-l")
            {
                if (++i < arguments.size() && !arguments[i].empty() && !arguments[i].starts_with('-'))
                    continue;
                reason("missing-link-option-value: " + arg);
                return false;
            }
            if ((arg.starts_with("-L") || arg.starts_with("-l")) && arg.size() > 2)
                continue;
            if (!arg.starts_with('-') && !arg.starts_with('@'))
            {
                const auto file = common::filesystem::fromUtf8(arg);
                if (std::ranges::any_of(config_.sources, [&](const auto& source) { return samePath(file, source); }))
                    continue;
                const auto extension = common::filesystem::toUtf8(file.extension());
                if (extension == ".a" || extension == ".lib" || extension == ".so" || extension == ".dylib" ||
                    extension == ".dll" || extension == ".o" || extension == ".obj")
                {
                    addInput(file, "explicit-link-input");
                    captureLinkScript(file);
                    continue;
                }
            }
            // Driver compile options are repeated on the final link invocation.
            // Accept only complete options already used to compile every object;
            // a macro/plugin/response file supplied through linkLibraries must
            // never silently change semantics in the separate-object cache path.
            bool repeated = false;
            if (arg.starts_with('-'))
            {
                for (std::size_t j = 0; j < config_.compileArguments.size(); ++j)
                {
                    if (config_.compileArguments[j] != arg)
                        continue;
                    if (preprocessingOptionTakesValue(arg))
                    {
                        if (i + 1 >= arguments.size() || j + 1 >= config_.compileArguments.size() ||
                            arguments[i + 1] != config_.compileArguments[j + 1])
                            continue;
                        ++i;
                    }
                    repeated = true;
                    break;
                }
            }
            if (!repeated)
            {
                reason("unclassified-link-option: " + arg);
                return false;
            }
        }
        return true;
    }

    void NativeDependencySnapshot::captureBeforeBuild()
    {
        common::profiling::Scope captureScope("Native.CaptureBefore");
        addInput(config_.compiler, "compiler");
        addInput(config_.generator, "wio-generator");
        addInput(config_.generatedSource, "generated-source");
        for (const auto& source : config_.sources)
            addInput(source, "native-source");
        for (const auto& input : config_.explicitInputs)
            addInput(input, "explicit-native-input");
        for (const char* key : {"PATH",
                                "CPATH",
                                "CPLUS_INCLUDE_PATH",
                                "C_INCLUDE_PATH",
                                "LIBRARY_PATH",
                                "COMPILER_PATH",
                                "GCC_EXEC_PREFIX",
                                "SDKROOT",
                                "DEVELOPER_DIR",
                                "INCLUDE",
                                "LIB",
                                "LANG",
                                "LC_ALL",
                                "LC_CTYPE",
                                "SOURCE_DATE_EPOCH",
                                "MACOSX_DEPLOYMENT_TARGET",
                                "LD_PRELOAD",
                                "LD_LIBRARY_PATH",
                                "DYLD_INSERT_LIBRARIES",
                                "DYLD_LIBRARY_PATH",
                                "CCC_OVERRIDE_OPTIONS",
                                "RC_DEBUG_OPTIONS",
                                "CLANG_CONFIG_FILE_USER_DIR",
                                "CLANG_CONFIG_FILE_SYSTEM_DIR"})
        {
            const auto [present, value] = environmentValue(key);
            environment_[key] = present ? runtime::std_hash::Sha256(std::string("set:") + value) : "unset";
        }
        const auto version = probe("--version");
        const bool clang = version.find("clang") != std::string::npos;
        probe("-dumpmachine");
        probe("-print-search-dirs");
        if (clang)
            probe("-print-resource-dir");
        else
        {
            probe("-print-sysroot");
            probe("-dumpspecs");
        }
        std::vector<std::string> arguments;
        const bool compileOptionsUnderstood = preprocessingArguments(arguments);
        const bool linkOptionsUnderstood = linkArgumentsUnderstood();
        optionsUnderstood_ = compileOptionsUnderstood && linkOptionsUnderstood;
        bool usePlannedTools = config_.enableCache && optionsUnderstood_ && !clang;
#ifdef __APPLE__
        usePlannedTools = false;
#endif
        const auto observeTool = [&](const char* tool)
        {
            const auto value = probe(std::string("-print-prog-name=") + tool);
            const auto path = resolveTool(value);
            if (path.empty())
                reason(std::string("unresolved-tool: ") + tool);
            else
                addInput(path, "toolchain-tool");
        };
        for (const char* tool : {"cc1plus", "as", "ld", "collect2"})
        {
            if (clang && (std::string_view(tool) == "cc1plus" || std::string_view(tool) == "collect2"))
                continue;
            // The fresh effective driver plan observes these exact executable
            // paths below. Defer redundant GNU queries, never their hashing.
            if (usePlannedTools && std::string_view(tool) != "ld")
                continue;
            observeTool(tool);
        }
        if (!compileOptionsUnderstood)
            return;
        auto sources = config_.sources;
        sources.insert(sources.begin(), config_.generatedSource);
        for (std::size_t i = 0; i < sources.size(); ++i)
        {
            const auto dependencies = workspace_.file("preprocessor-dependencies", i);
            const auto preprocessed = workspace_.file("preprocessed", i);
            std::vector<std::string> command{common::filesystem::toUtf8(config_.compiler)};
            command.insert(command.end(), arguments.begin(), arguments.end());
            // A timestamp expanded again during compilation need not equal the
            // probe's expansion. Keep these valid programs on the one-shot
            // path instead of caching, or failing post-build revalidation.
            if (config_.enableCache)
                command.emplace_back("-Werror=date-time");
            for (const auto& argument : {"-E", "-P", "-MD", "-MF"})
                command.emplace_back(argument);
            command.push_back(common::filesystem::toUtf8(dependencies));
            command.insert(command.end(), {"-MT", "wio_native_inputs", "-o", common::filesystem::toUtf8(preprocessed),
                                           common::filesystem::toUtf8(sources[i])});
            const auto result = runner_(command);
            std::string bytes;
            std::vector<std::string> paths;
            if (result.exitCode != 0 || !readBounded(dependencies, bytes, DependencyLimit) ||
                !parseMakeDependencies(bytes, paths))
            {
                reason("preprocessor-dependency-capture-failed: " + pathText(sources[i]));
                continue;
            }
            for (const auto& path : paths)
                addInput(common::filesystem::fromUtf8(path), "preprocessor-input");
            if (readBounded(preprocessed, bytes, FileLimit))
            {
                preprocessed_.push_back(runtime::std_hash::Sha256(bytes));
                if (config_.enableCache && NativeCppCachePolicy::hasExternalAssemblerInputs(bytes))
                    reason("assembler-external-inputs-unclassified: " + pathText(sources[i]));
            }
            else
                reason("preprocessed-output-unreadable-or-oversized: " + pathText(sources[i]));
        }
        if (config_.enableCache && optionsUnderstood_)
            captureLinkContext();
        if (usePlannedTools)
            for (const char* tool : {"cc1plus", "as", "collect2"})
                if (!plannedTools_.contains(tool))
                    observeTool(tool);
    }

    std::vector<std::string> NativeDependencySnapshot::linkerCaptureArguments()
    {
        for (const auto& argument : config_.linkArguments)
        {
#ifdef __APPLE__
            const auto index = static_cast<std::size_t>(&argument - config_.linkArguments.data());
            // This is an ld install-name value, not a driver response file.
            if (argument.starts_with("@rpath/") && index >= 3 && config_.linkArguments[index - 1] == "-Xlinker" &&
                config_.linkArguments[index - 2] == "-install_name" && config_.linkArguments[index - 3] == "-Xlinker")
                continue;
#endif
            if (argument.starts_with("-fuse-ld") || argument.starts_with("--ld-path") || argument.starts_with("-B") ||
                argument.starts_with("-specs") || argument.starts_with("--specs") || argument.starts_with("@"))
            {
                reason("linker-capture-skipped-for-tool-selection-option: " + argument);
                return {};
            }
        }
        if (!optionsUnderstood_)
        {
            reason("linker-capture-skipped-for-unclassified-options");
            return {};
        }
        const auto tool = resolveTool(probe("-print-prog-name=ld"));
        if (tool.empty())
        {
            reason("linker-dependency-capture-unavailable");
            return {};
        }
#ifdef __APPLE__
        const auto help = runner_({common::filesystem::toUtf8(tool), "-help"});
        // Apple ld does not consistently advertise this established diagnostic
        // option in -help. Recognize its own version identity as well; do not
        // assume that every executable named ld is Apple's linker.
        const auto version = runner_({common::filesystem::toUtf8(tool), "-v"});
        if (help.output.find("-dependency_info") != std::string::npos ||
            version.output.find("PROJECT:ld") != std::string::npos)
        {
            linkerFormat_ = "darwin-dependency-info";
            linkerDependencies_ = workspace_.file("linker-dependencies");
            return {"-Xlinker", "-dependency_info", "-Xlinker", common::filesystem::toUtf8(linkerDependencies_)};
        }
#else
        const auto help = runner_({common::filesystem::toUtf8(tool), "--help"});
        if (help.output.find("--dependency-file") != std::string::npos)
        {
            linkerFormat_ = "gnu-make";
            linkerDependencies_ = workspace_.file("linker-dependencies");
            return {"-Xlinker", "--dependency-file=" + common::filesystem::toUtf8(linkerDependencies_)};
        }
#endif
        reason("linker-dependency-format-unsupported");
        return {};
    }

    void NativeDependencySnapshot::captureAfterBuild(const std::filesystem::path& artifact, bool reused)
    {
        finishAfterBuild(artifact, reused, nullptr);
    }

    void NativeDependencySnapshot::captureAfterBuild(const std::filesystem::path& artifact, bool reused,
                                                     const NativeDependencySnapshot& revalidated)
    {
        finishAfterBuild(artifact, reused, &revalidated == this ? nullptr : &revalidated);
    }

    void NativeDependencySnapshot::finishAfterBuild(const std::filesystem::path& artifact, bool reused,
                                                    const NativeDependencySnapshot* revalidated)
    {
        common::profiling::Scope captureScope("Native.CaptureAfter");
        // Validate files observed before the compiler/linker ran. This detects
        // ordinary concurrent changes, not arbitrary A->B->A filesystem races.
        for (const auto& [key, input] : inputs_)
        {
            if (revalidated)
            {
                const auto found = revalidated->inputs_.find(key);
                if (found != revalidated->inputs_.end())
                {
                    const auto& current = found->second;
                    if (current.sha256 != input.sha256 || current.resolvedPath != input.resolvedPath)
                    {
                        knownInputsStable_ = false;
                        reason("input-changed-during-build: " + key);
                    }
                    continue;
                }
            }
            std::string digest;
            std::uintmax_t bytes = 0;
            const auto path = common::filesystem::fromUtf8(key);
            if (!hashBounded(path, digest, bytes, FileLimit) || resolvedText(path) != input.resolvedPath ||
                digest != input.sha256)
            {
                knownInputsStable_ = false;
                reason("input-changed-during-build: " + key);
            }
        }
        if (!reused && !linkerDependencies_.empty())
        {
            std::string bytes;
            std::vector<std::string> paths;
            const bool read = readBounded(linkerDependencies_, bytes, DependencyLimit);
            const bool parsed = read && (linkerFormat_ == "gnu-make" ? parseGnuLinkDependencies(bytes, paths)
                                                                     : parseDarwinDependencies(bytes, paths, missing_));
            if (!parsed)
                reason("linker-dependency-capture-malformed");
            else
                for (const auto& path : paths)
                {
                    std::filesystem::path file;
                    try
                    {
                        file = common::filesystem::fromUtf8(path);
                    }
                    catch (const std::filesystem::filesystem_error&)
                    {
#ifdef _WIN32
                        // MinGW ld can write its dependency file through the
                        // Windows ANSI API, unlike the compiler's UTF-8 output.
                        // Only accept that fallback for an already observed
                        // input; an undecodable new input must disable reuse.
                        const auto size = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, path.data(),
                                                              static_cast<int>(path.size()), nullptr, 0);
                        if (size > 0)
                        {
                            std::wstring decoded(size, L'\0');
                            if (MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, path.data(),
                                                    static_cast<int>(path.size()), decoded.data(), size) == size)
                                file = std::filesystem::path(decoded);
                        }
                        const bool observed = !file.empty() && inputs_.contains(pathText(file));
#else
                        const bool observed = false;
#endif
                        if (!observed)
                        {
                            reason("linker-dependency-path-encoding-unclassified");
                            continue;
                        }
                    }
                    if (std::ranges::any_of(config_.derivedObjects,
                                            [&](const auto& derived) { return samePath(file, derived); }))
                        continue;
                    if (config_.enableCache && !inputs_.contains(pathText(file)))
                        reason("unpredicted-linker-input: " + pathText(file));
                    addInput(file, "linker-input");
                    if (auto found = inputs_.find(pathText(file));
                        found != inputs_.end() && found->second.role == "link-library-candidate")
                        found->second.role = "linker-input";
                }
        }
        std::uintmax_t artifactBytes = 0;
        if (!hashBounded(artifact, artifactSha256_, artifactBytes, FileLimit))
            reason("artifact-unreadable-or-oversized");
        captureFinished_ = true;
    }

    void NativeDependencySnapshot::setCacheStatus(std::string status)
    {
        cacheStatus_ = std::move(status);
    }

    void NativeDependencySnapshot::setBuildWork(NativeBuildWork work)
    {
        buildWork_ = std::move(work);
    }

    std::string NativeDependencySnapshot::cacheKey() const
    {
        if (!config_.enableCache || !optionsUnderstood_ || !reasons_.empty() || !knownInputsStable_ ||
            searchState_.empty())
            return {};
        std::string key = "wio-native-adapter-key-v1\n";
        const auto append = [&](std::string_view value)
        {
            key += std::to_string(value.size()) + ':';
            key += value;
        };
        append(config_.requirementsSha256);
        append(config_.version);
        append(config_.target);
        append(pathText(std::filesystem::current_path()));
        append(jsonArray(config_.compileArguments));
        append(jsonArray(config_.linkArguments));
        append(jsonArray(preprocessed_));
        for (const auto* map : {&probes_, &environment_, &searchState_})
            for (const auto& [name, value] : *map)
            {
                append(name);
                append(value);
            }
        for (const auto& [name, input] : inputs_)
        {
            append(name);
            append(input.resolvedPath);
            append(input.sha256);
        }
        return runtime::std_hash::Sha256(key);
    }

    void NativeDependencySnapshot::captureLinkScript(const std::filesystem::path& path)
    {
        if (!inspectedScripts_.insert(pathText(path)).second)
            return;
        std::ifstream prefix(path, std::ios::binary);
        if (!prefix)
            return;
        std::array<char, 8> magic;
        prefix.read(magic.data(), static_cast<std::streamsize>(magic.size()));
        const std::string_view signature(magic.data(), static_cast<std::size_t>(prefix.gcount()));
        // Archives, ELF, PE and Mach-O are binary linker inputs. Text-based
        // Darwin stubs are themselves hashed; external references are handled
        // conservatively by the actual-link dependency closure check.
        if (signature.starts_with("!<arch>\n") ||
            signature.starts_with("\x7f"
                                  "ELF") ||
            signature.starts_with("MZ") || signature.starts_with("---") ||
            (signature.size() >= 4 &&
             (static_cast<unsigned char>(signature[0]) == 0xcf || static_cast<unsigned char>(signature[0]) == 0xce ||
              static_cast<unsigned char>(signature[0]) == 0xfe || static_cast<unsigned char>(signature[0]) == 0xca)))
            return;
        // Binary inputs have already been hashed in full by addInput. Only a
        // possible text linker script needs another complete read for parsing.
        std::string bytes;
        if (!readBounded(path, bytes, FileLimit))
            return;
        if (bytes.find('\0') != std::string::npos)
            return;
        if (bytes.find("SEARCH_DIR") != std::string::npos || bytes.find("INCLUDE") != std::string::npos)
        {
            reason("link-script-search-unclassified: " + pathText(path));
            return;
        }
        // The common GNU libc/libm GROUP scripts reference absolute inputs.
        // Reject relative file searches rather than guessing ld's resolution.
        bytes = std::regex_replace(bytes, std::regex(R"(/\*[\s\S]*?\*/)"), " ");
        bytes = std::regex_replace(bytes, std::regex(R"(OUTPUT_FORMAT\s*\([^)]*\))"), " ");
        std::istringstream tokens(bytes);
        std::string token;
        while (tokens >> token)
        {
            for (char& c : token)
                if (c == '(' || c == ')' || c == ';' || c == ',')
                    c = ' ';
            std::istringstream parts(token);
            std::string part;
            while (parts >> part)
            {
                if (part == "GROUP" || part == "INPUT" || part == "AS_NEEDED")
                    continue;
                if (part.starts_with("-l") && part.size() > 2)
                {
                    captureLibraryCandidates(part.substr(2));
                    continue;
                }
                const auto input = common::filesystem::fromUtf8(part);
                if (!input.is_absolute())
                {
                    if (input.has_parent_path())
                    {
                        reason("link-script-input-unclassified: " + pathText(path));
                        return;
                    }
                    bool found = false;
                    // GNU script bare inputs use the same search directories.
                    // Include cwd explicitly, without making it a general -l dir.
                    auto directories = cacheSearchDirectories_;
                    directories.push_back(std::filesystem::current_path());
                    for (const auto& directory : directories)
                    {
                        const auto file = directory / input;
                        std::error_code error;
                        const bool exists = std::filesystem::is_regular_file(file, error);
                        searchState_["script-input:" + pathText(file)] = exists ? resolvedText(file) : "missing";
                        if (exists)
                        {
                            found = true;
                            addInput(file, "link-script-input");
                            captureLinkScript(file);
                        }
                    }
                    if (!found)
                        reason("link-script-input-unresolved: " + part);
                    continue;
                }
                const bool observed = inputs_.contains(pathText(input));
                addInput(input, "link-script-input");
                if (!observed)
                    captureLinkScript(input);
            }
        }
    }

    void NativeDependencySnapshot::captureLibraryCandidates(const std::string& library)
    {
        const auto candidates = NativeCppCachePolicy::libraryCandidates(librarySearchKind_, library, dllSearchPrefix_);
        if (candidates.empty())
        {
            reason("library-search-name-unclassified: " + library);
            return;
        }
        for (const auto& directory : cacheSearchDirectories_)
            for (const auto& candidate : candidates)
            {
                const auto file = directory / common::filesystem::fromUtf8(candidate);
                ++libraryCandidateChecks_;
                std::error_code error;
                const auto status = std::filesystem::symlink_status(file, error);
                if (error && error != std::errc::no_such_file_or_directory && error != std::errc::not_a_directory)
                {
                    reason("link-library-candidate-unreadable: " + pathText(file));
                    continue;
                }
                if (searchState_.size() >= InputLimit)
                {
                    reason("link-library-candidate-limit");
                    return;
                }
                auto& state = searchState_["library-candidate:" + pathText(file)];
                if (!std::filesystem::exists(status))
                    state = "missing";
                else if (std::filesystem::is_regular_file(file, error))
                {
                    state = resolvedText(file);
                    addInput(file, "link-library-candidate");
                    captureLinkScript(file);
                }
                else
                {
                    state = "non-regular";
                    reason("link-library-candidate-unclassified: " + pathText(file));
                }
            }
    }

    void NativeDependencySnapshot::captureLinkContext()
    {
        common::profiling::Scope captureScope("Native.LinkContext");
        for (const auto& arg : config_.compileArguments)
            if (arg.starts_with("-std=") && arg != "-std=c++20" && arg != "-std=gnu++20")
                reason("cache-language-mode-unclassified: " + arg);
        for (const auto* name : {"LD_PRELOAD", "LD_LIBRARY_PATH", "DYLD_INSERT_LIBRARIES", "DYLD_LIBRARY_PATH",
                                 "CCC_OVERRIDE_OPTIONS", "RC_DEBUG_OPTIONS"})
        {
            const auto [present, value] = environmentValue(name);
            if (present && !value.empty())
                reason(std::string("tool-loader-environment-unclassified: ") + name);
        }
#ifdef __APPLE__
        // The Apple rpath/re-export closure is not a classified cache contract
        // yet. Keep native builds working without promising unsafe reuse.
        reason("apple-toolchain-cache-reuse-pending");
        return;
#endif
        std::vector<std::string> command{common::filesystem::toUtf8(config_.compiler), "-###"};
        command.insert(command.end(), config_.compileArguments.begin(), config_.compileArguments.end());
        command.push_back(common::filesystem::toUtf8(config_.generatedSource));
        command.insert(command.end(), config_.linkArguments.begin(), config_.linkArguments.end());
        const auto planned = runner_(command);
        if (planned.exitCode != 0 || planned.output.size() > DependencyLimit)
        {
            reason("driver-link-plan-unavailable");
            return;
        }
        const auto words = [](std::string_view line)
        {
            std::vector<std::string> result;
            std::string word;
            char quote = 0;
            for (std::size_t i = 0; i < line.size(); ++i)
            {
                const char c = line[i];
                if (c == '\\' && i + 1 < line.size() &&
                    (line[i + 1] == '\\' || line[i + 1] == '"' || line[i + 1] == '\'' || line[i + 1] == ' '))
                    word += line[++i];
                else if (quote)
                {
                    if (c == quote)
                        quote = 0;
                    else
                        word += c;
                }
                else if (c == '"' || c == '\'')
                    quote = c;
                else if (std::isspace(static_cast<unsigned char>(c)))
                {
                    if (!word.empty())
                    {
                        result.push_back(word);
                        word.clear();
                    }
                }
                else
                    word += c;
            }
            if (!word.empty())
                result.push_back(word);
            if (quote)
                result.clear();
            return result;
        };
        std::set<std::string> libraries;
        std::set<std::filesystem::path> directories;
        std::set<std::filesystem::path> tools;
        std::vector<std::vector<std::string>> phases;
        std::string sysroot;
        std::string dllPrefix = "cyg";
        bool foundLinker = false;
        std::istringstream lines(planned.output);
        std::string line;
        while (std::getline(lines, line))
        {
            auto args = words(line);
            if (args.empty())
                continue;
            if (args.front().starts_with("COLLECT_GCC="))
            {
                const auto tool = resolveTool(args.front().substr(12));
                if (!tool.empty())
                {
                    tools.insert(tool);
                    addInput(tool, "toolchain-implementation");
                }
            }
            const auto program = common::filesystem::fromUtf8(args.front());
            const auto name = common::filesystem::toUtf8(program.filename());
            const bool link = name == "ld" || name == "ld.exe" || name.starts_with("ld.") || name == "collect2" ||
                              name == "collect2.exe";
            foundLinker |= link;
            std::error_code programError;
            if (program.is_absolute() && std::filesystem::is_regular_file(program, programError))
            {
                phases.push_back(args);
                auto toolName = name;
                if (toolName.ends_with(".exe"))
                    toolName.resize(toolName.size() - 4);
                plannedTools_.insert(std::move(toolName));
            }
            for (std::size_t i = 0; i < args.size(); ++i)
            {
                const auto& arg = args[i];
                if (!link && (arg.starts_with("-fplugin") || arg.starts_with("-fpass-plugin") ||
                              arg.starts_with("-fprofile") || arg.starts_with("-fauto-profile") || arg == "-load" ||
                              arg == "-mllvm" || arg.starts_with("-ivfsoverlay") || arg.starts_with("-fmodule-file") ||
                              arg.starts_with("-fprebuilt-module-path")))
                    reason("effective-compiler-extension-inputs-unclassified: " + arg);
                if (arg == "-o")
                {
                    ++i;
                    continue;
                }
                std::error_code error;
                const auto file = common::filesystem::fromUtf8(arg);
                if (file.is_absolute() && std::filesystem::is_regular_file(file, error))
                {
                    addInput(file, i == 0 ? "toolchain-implementation" : "driver-input");
                    if (i == 0)
                        tools.insert(file);
                }
                if (!link)
                    continue;
                if ((arg == "-L" || arg == "-l" || arg == "-syslibroot" || arg == "--sysroot") && i + 1 < args.size())
                {
                    const auto value = args[++i];
                    if (arg == "-L")
                        directories.insert(common::filesystem::fromUtf8(value));
                    else if (arg == "-l")
                        libraries.insert(value);
                    else
                        sysroot = value;
                }
                else if (arg.starts_with("-L") && arg.size() > 2)
                    directories.insert(common::filesystem::fromUtf8(arg.substr(2)));
                else if (arg.starts_with("-l") && arg.size() > 2)
                    libraries.insert(arg.substr(2));
                else if (arg.starts_with("--sysroot="))
                    sysroot = arg.substr(10);
                else if (arg.starts_with("--dll-search-prefix="))
                    dllPrefix = arg.substr(20);
                else if (arg == "-framework" || arg == "-weak_framework")
                    reason("framework-link-search-unclassified");
            }
        }
        if (!foundLinker || libraries.empty() || phases.empty())
        {
            reason("driver-link-plan-unrecognized");
            return;
        }
        // Configuration/spec files can change effective code-generation flags
        // without changing preprocessing. Retain the actual driver phases,
        // normalizing only named temporary outputs rather than user inputs.
        probes_["effective-driver-plan"] = runtime::std_hash::Sha256(NativeCppCachePolicy::canonicalDriverPlan(phases));
        const auto linker = resolveTool(probe("-print-prog-name=ld"));
        if (linker.empty())
        {
            reason("linker-search-context-unavailable");
            return;
        }
#ifdef __APPLE__
        directories.insert(common::filesystem::fromUtf8(sysroot + "/usr/lib"));
        const auto platform = runner_({"/usr/bin/sw_vers", "-buildVersion"});
        if (platform.exitCode != 0)
            reason("host-platform-context-unavailable");
        else
            probes_["host-platform-build"] = runtime::std_hash::Sha256(platform.output);
#else
        const auto script = runner_({common::filesystem::toUtf8(linker), "--verbose"});
        if (script.output.find("SEARCH_DIR(") == std::string::npos || script.output.size() > DependencyLimit)
        {
            reason("linker-search-context-unclassified");
            return;
        }
        probes_["linker-default-script"] = runtime::std_hash::Sha256(script.output);
        if (const auto version = probeResults_.find("--version"); version != probeResults_.end())
            librarySearchKind_ = NativeCppCachePolicy::librarySearchKind(version->second, script.output);
        if (sysroot.empty())
            sysroot = probe("-print-sysroot");
        const std::regex directoryPattern(R"wio(SEARCH_DIR\("([^"]*)"\))wio");
        for (auto i = std::sregex_iterator(script.output.begin(), script.output.end(), directoryPattern);
             i != std::sregex_iterator(); ++i)
        {
            auto value = (*i)[1].str();
            if (value.starts_with('='))
                value = sysroot + value.substr(1);
            directories.insert(common::filesystem::fromUtf8(value));
        }
#endif
        cacheSearchDirectories_.assign(directories.begin(), directories.end());
        dllSearchPrefix_ = dllPrefix;
        for (const auto& directory : directories)
        {
            std::error_code error;
            const auto status = std::filesystem::status(directory, error);
            if (error && error != std::errc::no_such_file_or_directory)
            {
                reason("link-search-directory-unreadable: " + pathText(directory));
                continue;
            }
            // Track qualified library candidates below, not every directory
            // entry. Our private workspaces and unrelated build outputs must
            // not invalidate -L searches, while a higher-priority library must.
            searchState_[pathText(directory)] = runtime::std_hash::Sha256(
                resolvedText(directory) + (std::filesystem::is_directory(status) ? "directory" : "missing"));
        }
        for (const auto& library : libraries)
            captureLibraryCandidates(library);
        for (const auto& input : config_.explicitInputs)
            captureLinkScript(input);
        // Compiler implementation dependencies in a bundled Windows toolchain
        // can change independently of g++.exe. Fingerprint its adjacent DLLs.
#ifdef _WIN32
        std::wstring system(MAX_PATH, L'\0');
        const auto length = GetSystemDirectoryW(system.data(), static_cast<UINT>(system.size()));
        if (length == 0 || length >= system.size())
            reason("host-platform-context-unavailable");
        else
        {
            system.resize(length);
            for (const auto* library : {L"kernel32.dll", L"kernelbase.dll", L"ntdll.dll", L"ucrtbase.dll"})
            {
                const auto file = std::filesystem::path(system) / library;
                std::error_code error;
                if (std::filesystem::is_regular_file(file, error))
                    addInput(file, "host-platform-library");
            }
        }
        tools.insert(config_.compiler);
        std::set<std::filesystem::path> toolDirectories;
        for (const auto& tool : tools)
            toolDirectories.insert(tool.parent_path());
        for (const auto& directory : toolDirectories)
        {
            std::error_code error;
            for (std::filesystem::directory_iterator iterator(directory, error), end; !error && iterator != end;
                 iterator.increment(error))
            {
                auto extension = common::filesystem::toUtf8(iterator->path().extension());
                std::ranges::transform(extension, extension.begin(),
                                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (extension == ".dll")
                    addInput(iterator->path(), "toolchain-library");
            }
            if (error)
                reason("toolchain-directory-unreadable");
        }
#else
        for (const auto& tool : tools)
        {
#ifdef __APPLE__
            const auto dependencies = runner_({"/usr/bin/otool", "-L", common::filesystem::toUtf8(tool)});
#else
            const auto dependencies = runner_({"ldd", common::filesystem::toUtf8(tool)});
#endif
            if (dependencies.exitCode != 0)
            {
                if (dependencies.output.find("not a dynamic executable") == std::string::npos &&
                    dependencies.output.find("statically linked") == std::string::npos)
                    reason("toolchain-dynamic-dependencies-unclassified: " + pathText(tool));
                continue;
            }
            std::istringstream entries(dependencies.output);
            std::string entry;
            while (std::getline(entries, entry))
            {
                if (entry.find("not found") != std::string::npos)
                    reason("toolchain-dynamic-dependency-unresolved");
                if (const auto arrow = entry.find("=>"); arrow != std::string::npos)
                    entry = entry.substr(arrow + 2);
                if (const auto bracket = entry.find(" ("); bracket != std::string::npos)
                    entry.resize(bracket);
                entry = trim(entry);
                const auto file = common::filesystem::fromUtf8(entry);
                if (file.is_absolute())
                {
                    std::error_code error;
                    if (std::filesystem::is_regular_file(file, error))
                        addInput(file, "toolchain-library");
#ifdef __APPLE__
                    else if (!entry.starts_with("/usr/lib/") && !entry.starts_with("/System/Library/"))
                        reason("toolchain-dynamic-dependency-unresolved: " + entry);
#endif
                }
                else if (entry.starts_with("@"))
                    reason("toolchain-dynamic-dependency-unresolved: " + entry);
            }
        }
#endif
    }

    bool NativeDependencySnapshot::containsInput(const std::filesystem::path& path) const
    {
        return containsAnyInput(std::span(&path, 1));
    }

    bool NativeDependencySnapshot::containsAnyInput(std::span<const std::filesystem::path> paths) const
    {
        common::profiling::Scope guardScope("Native.InputProtection");
        if (paths.empty())
            return false;
        std::vector<ProtectedPath> destinations;
        destinations.reserve(paths.size());
        for (const auto& path : paths)
            destinations.emplace_back(path);

        // One current observation per distinct input for the entire batch.
        // A header can occur in inputs_, observedPaths_ and config_.sources;
        // repeatedly canonicalizing every pair makes a warm build I/O-bound.
        std::set<std::string> visited;
        const auto contains = [&](const std::filesystem::path& path)
        {
            if (path.empty() || !visited.insert(pathText(path)).second)
                return false;
            const ProtectedPath input(path);
            return std::ranges::any_of(destinations, [&](const auto& target) { return input.aliases(target); });
        };
        if (contains(config_.generatedSource) || contains(config_.generator) || contains(config_.compiler))
            return true;
        for (const auto& [key, input] : inputs_)
            if (contains(common::filesystem::fromUtf8(key)))
                return true;
        for (const auto& input : observedPaths_)
            if (contains(input))
                return true;
        for (const auto& source : config_.sources)
            if (contains(source))
                return true;
        for (const auto& input : config_.explicitInputs)
            if (contains(input))
                return true;
        return false;
    }

    std::string NativeDependencySnapshot::toJson() const
    {
        using runtime::std_serialization::JsonQuote;
        std::string out = "{\n  \"schemaVersion\": 1,\n  \"kind\": \"wio-native-dependencies\",\n"
                          "  \"algorithm\": \"sha256\",\n  \"cacheReuseEnabled\": " +
                          std::string(config_.enableCache ? "true" : "false") +
                          ",\n"
                          "  \"requiresFreshPreprocessing\": true,\n  \"requiresFreshLinkResolution\": true,\n"
                          "  \"hermeticBuild\": false,\n  \"observationComplete\": ";
        out += captureFinished_ && reasons_.empty() ? "true" : "false";
        out += ",\n  \"knownInputsStable\": " + std::string(knownInputsStable_ ? "true" : "false");
        out += ",\n  \"cacheStatus\": " + JsonQuote(cacheStatus_);
        out += ",\n  \"buildWork\": {\"sourceCacheStatus\": " + JsonQuote(buildWork_.sourceCacheStatus) +
               ", \"cppGenerationInvocations\": " + std::to_string(buildWork_.cppGenerationInvocations) +
               ", \"preprocessingInvocations\": " + std::to_string(buildWork_.preprocessingInvocations) +
               ", \"toolchainQueryInvocations\": " + std::to_string(buildWork_.toolchainQueryInvocations) +
               ", \"objectCompilationInvocations\": " + std::to_string(buildWork_.objectCompilationInvocations) +
               ", \"linkInvocations\": " + std::to_string(buildWork_.linkInvocations) +
               ", \"compileLinkInvocations\": " + std::to_string(buildWork_.compileLinkInvocations) + '}';
        out += ",\n  \"cacheKey\": " + JsonQuote(cacheKey());
        const auto searchPolicy = librarySearchKind_ == NativeLibrarySearchKind::GnuElf  ? "gnu-elf"
                                  : librarySearchKind_ == NativeLibrarySearchKind::GnuPe ? "gnu-pe"
                                                                                         : "conservative";
        out += ",\n  \"librarySearch\": {\"policy\": " + JsonQuote(searchPolicy) +
               ", \"candidateChecks\": " + std::to_string(libraryCandidateChecks_) + '}';
        out += ",\n  \"requirementsSha256\": " + JsonQuote(config_.requirementsSha256);
        out += ",\n  \"artifactSha256\": " + JsonQuote(artifactSha256_);
        out += ",\n  \"wioVersion\": " + JsonQuote(config_.version);
        out += ",\n  \"target\": " + JsonQuote(config_.target);
        out += ",\n  \"workingDirectory\": " + JsonQuote(pathText(std::filesystem::current_path()));
        out += ",\n  \"compileArguments\": " + jsonArray(config_.compileArguments);
        out += ",\n  \"linkArguments\": " + jsonArray(config_.linkArguments);
        out += ",\n  \"preprocessedSha256\": " + jsonArray(preprocessed_);
        out += ",\n  \"linkerFormat\": " + JsonQuote(linkerFormat_);
        out += ",\n  \"missingLinkerInputs\": " + jsonArray(missing_);
        out += ",\n  \"incompleteReasons\": " + jsonArray(reasons_);
        const auto object = [&](std::string_view name, const auto& values)
        {
            out += ",\n  " + JsonQuote(name) + ": {";
            bool first = true;
            for (const auto& [key, value] : values)
            {
                if (!first)
                    out += ',';
                first = false;
                out += '\n' + std::string("    ") + JsonQuote(key) + ": " + JsonQuote(value);
            }
            out += "\n  }";
        };
        object("toolchainProbeSha256", probes_);
        object("environmentSha256", environment_);
        object("linkSearchStateSha256", searchState_);
        out += ",\n  \"inputs\": [";
        bool first = true;
        for (const auto& [key, input] : inputs_)
        {
            if (!first)
                out += ',';
            first = false;
            out += "\n    {\"path\": " + JsonQuote(input.path) +
                   ", \"resolvedPath\": " + JsonQuote(input.resolvedPath) + ", \"role\": " + JsonQuote(input.role) +
                   ", \"bytes\": " + std::to_string(input.bytes) + ", \"sha256\": " + JsonQuote(input.sha256) + '}';
        }
        return out + "\n  ]\n}\n";
    }

    bool NativeDependencySnapshot::parseGnuLinkDependencies(std::string_view text, std::vector<std::string>& paths)
    {
        paths.clear();
        if (text.size() > DependencyLimit || text.find('\0') != std::string_view::npos)
            return false;
        // GNU ld emits one raw filename per line, not Make-escaped words.
        // Splitting this as compiler -MD output corrupts spaces and backslashes.
        std::istringstream lines{std::string(text)};
        std::string line;
        const auto next = [&]
        {
            if (!std::getline(lines, line))
                return false;
            if (line.ends_with('\r'))
                line.pop_back();
            return true;
        };
        if (!next() || !line.ends_with(": \\"))
            return false;
        std::set<std::string> inputs;
        bool complete = false;
        while (next())
        {
            if (complete)
            {
                if (line.empty())
                    continue;
                if (!line.ends_with(':') || !inputs.contains(line.substr(0, line.size() - 1)))
                    return false;
                continue;
            }
            if (!line.starts_with("  "))
                return false;
            const bool continuation = line.ends_with(" \\");
            if (line.size() <= 2 + (continuation ? 2u : 0u))
                return false;
            auto path = line.substr(2, line.size() - 2 - (continuation ? 2 : 0));
            if (path.empty() || inputs.size() >= InputLimit)
                return false;
            inputs.insert(std::move(path));
            complete = !continuation;
        }
        if (!complete || inputs.empty())
            return false;
        paths.assign(inputs.begin(), inputs.end());
        return true;
    }

    bool NativeDependencySnapshot::parseMakeDependencies(std::string_view text, std::vector<std::string>& paths)
    {
        paths.clear();
        if (text.size() > DependencyLimit || text.find('\0') != std::string_view::npos)
            return false;
        std::string joined;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            if (text[i] == '\\' && i + 1 < text.size())
            {
                if (text[i + 1] == '\n')
                {
                    joined += ' ';
                    ++i;
                    continue;
                }
                if (text[i + 1] == '\r' && i + 2 < text.size() && text[i + 2] == '\n')
                {
                    joined += ' ';
                    i += 2;
                    continue;
                }
            }
            joined += text[i];
        }
        std::istringstream lines(joined);
        std::string line;
        bool rule = false;
        while (std::getline(lines, line))
        {
            if (trim(line).empty())
                continue;
            std::size_t colon = std::string::npos;
            for (std::size_t i = 0; i < line.size(); ++i)
            {
                if (line[i] == '\\' && i + 1 < line.size() &&
                    (line[i + 1] == ':' || line[i + 1] == ' ' || line[i + 1] == '\\'))
                {
                    ++i;
                    continue;
                }
                // Drive-letter colons are not Make rule delimiters.
                if (line[i] == ':' &&
                    !(i > 0 && i + 1 < line.size() && std::isalpha(static_cast<unsigned char>(line[i - 1])) &&
                      (i == 1 || std::isspace(static_cast<unsigned char>(line[i - 2]))) &&
                      (line[i + 1] == '/' || line[i + 1] == '\\')))
                {
                    colon = i;
                    break;
                }
            }
            if (colon == std::string::npos || trim(line.substr(0, colon)).empty())
                return false;
            rule = true;
            std::string token;
            const auto flush = [&]()
            {
                if (!token.empty())
                {
                    paths.push_back(token);
                    token.clear();
                }
            };
            for (std::size_t i = colon + 1; i < line.size(); ++i)
            {
                const char c = line[i];
                if (std::isspace(static_cast<unsigned char>(c)))
                    flush();
                else if (c == '#')
                    break;
                else if (c == '$')
                {
                    if (i + 1 == line.size() || line[++i] != '$')
                        return false;
                    token += '$';
                }
                else if (c == '\\')
                {
                    if (i + 1 == line.size())
                        return false;
                    const char next = line[i + 1];
                    if (next == ' ' || next == '\t' || next == '#' || next == ':' || next == '\\')
                    {
                        token += next;
                        ++i;
                    }
                    else
                        token += c;
                }
                else
                    token += c;
            }
            flush();
            if (paths.size() > InputLimit)
                return false;
        }
        std::ranges::sort(paths);
        paths.erase(std::unique(paths.begin(), paths.end()), paths.end());
        return rule && !paths.empty();
    }

    bool NativeDependencySnapshot::parseDarwinDependencies(std::string_view bytes, std::vector<std::string>& paths,
                                                           std::vector<std::string>& missing)
    {
        paths.clear();
        missing.clear();
        if (bytes.size() > DependencyLimit)
            return false;
        bool version = false;
        for (std::size_t i = 0; i < bytes.size();)
        {
            const auto opcode = static_cast<unsigned char>(bytes[i++]);
            const auto end = bytes.find('\0', i);
            if (end == std::string_view::npos)
                return false;
            const auto value = std::string(bytes.substr(i, end - i));
            i = end + 1;
            if (value.empty())
                return false;
            if (opcode == 0x00)
                version = true;
            else if (opcode == 0x10)
                paths.push_back(value);
            else if (opcode == 0x11)
                missing.push_back(value);
            else if (opcode != 0x40)
                return false;
            if (paths.size() + missing.size() > InputLimit)
                return false;
        }
        return version && !paths.empty();
    }
} // namespace wio::codegen
