#include "wio/codegen/native_dependency_snapshot.h"
#include "wio/common/filesystem/filesystem.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace
{
    class ScopedUnsetEnvironment final
    {
    public:
        explicit ScopedUnsetEnvironment(const char* name) : name_(name)
        {
            const auto* original = std::getenv(name);
            wasSet_ = original != nullptr;
            if (original)
                value_ = original;
            if (set(nullptr) != 0)
                throw std::runtime_error("Could not isolate snapshot fixture environment");
        }

        ~ScopedUnsetEnvironment()
        {
            set(wasSet_ ? value_.c_str() : nullptr);
        }

        ScopedUnsetEnvironment(const ScopedUnsetEnvironment&) = delete;
        ScopedUnsetEnvironment& operator=(const ScopedUnsetEnvironment&) = delete;

    private:
        int set(const char* value) const
        {
#ifdef _WIN32
            return _putenv_s(name_, value ? value : "");
#else
            return value ? setenv(name_, value, 1) : unsetenv(name_);
#endif
        }

        const char* name_;
        bool wasSet_ = false;
        std::string value_;
    };

    void require(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }
} // namespace

int main()
{
    using Snapshot = wio::codegen::NativeDependencySnapshot;
    try
    {
        std::vector<std::string> paths;
        require(Snapshot::parseMakeDependencies("target: main.cpp one\\ two.h \\\r\n unicode-İ.h\n", paths),
                "continuations, spaces and UTF-8");
        require(paths == std::vector<std::string>({"main.cpp", "one two.h", "unicode-İ.h"}), "dependency values");
        require(Snapshot::parseMakeDependencies(
                    "C:/out/artifact.tmp: C:/native/a.h C:\\native\\b.h x\\#y.h cash$$.h\nC:/native/a.h:\n", paths),
                "Windows drives and phony rules");
        require(paths == std::vector<std::string>({"C:/native/a.h", "C:\\native\\b.h", "cash$.h", "x#y.h"}),
                "Windows escaping");
        require(Snapshot::parseMakeDependencies("t: a.h a.h\ntwo: b.h\n", paths) && paths.size() == 2,
                "multiple rules must not lose inputs");
        require(!Snapshot::parseMakeDependencies("t: $(UNSUPPORTED)/a.h", paths), "reject Make variables");
        require(!Snapshot::parseMakeDependencies("t: a\\", paths), "reject dangling escape");
        require(!Snapshot::parseMakeDependencies("no rule", paths), "reject malformed rules");
        require(!Snapshot::parseMakeDependencies("t:\n", paths), "empty closure is not complete");
        require(!Snapshot::parseMakeDependencies(std::string("t: a\0b", 7), paths), "reject NUL");

        const std::string linkPath = R"(C:\Project İstanbul\native/libshadow.a)";
        require(Snapshot::parseGnuLinkDependencies("out.dll: \\\r\n  " + linkPath +
                                                       " \\\r\n  /native/last object.o\r\n\r\n" + linkPath + ":\r\n",
                                                   paths),
                "GNU ld raw paths, continuations and CRLF");
        require(paths == std::vector<std::string>({"/native/last object.o", linkPath}), "GNU ld path boundaries");
        require(!Snapshot::parseGnuLinkDependencies("out: \\\n  one.a \\\n", paths), "reject truncated ld inputs");
        require(!Snapshot::parseGnuLinkDependencies("out: \\\n  one.a\nunknown.a:\n", paths), "reject unknown ld rule");
        require(!Snapshot::parseGnuLinkDependencies("out: one.a two.a\n", paths), "do not guess alternate ld formats");

        std::vector<std::string> missing;
        std::string darwin;
        const auto record = [&](unsigned char opcode, std::string_view value)
        {
            darwin += static_cast<char>(opcode);
            darwin += value;
            darwin += '\0';
        };
        record(0x00, "ld64-test");
        record(0x10, "/native/a.o");
        record(0x11, "/native/absent.dylib");
        record(0x40, "/out/app.dylib");
        require(Snapshot::parseDarwinDependencies(darwin, paths, missing), "Darwin record stream");
        require(paths == std::vector<std::string>({"/native/a.o"}) &&
                    missing == std::vector<std::string>({"/native/absent.dylib"}),
                "Darwin input and negative lookup classification");
        darwin.pop_back();
        require(!Snapshot::parseDarwinDependencies(darwin, paths, missing), "reject truncated Darwin record");
        darwin += '\0';
        record(0x77, "unknown");
        require(!Snapshot::parseDarwinDependencies(darwin, paths, missing), "reject unknown Darwin opcode");
        require(!Snapshot::parseDarwinDependencies({}, paths, missing), "reject empty Darwin capture");

        wio::common::filesystem::BackendWorkspace fixtures;
        const auto tool = fixtures.file("tool");
        const auto header = fixtures.file("header");
        const auto source = fixtures.file("source");
        const auto artifact = fixtures.file("artifact");
        const auto write = [](const std::filesystem::path& path, std::string_view value)
        {
            std::ofstream stream(path, std::ios::binary);
            stream << value;
        };
        write(tool, "fixture compiler");
        write(header, "before");
        write(source, "fixture generated source");
        write(artifact, "fixture artifact");
        wio::codegen::NativeDependencyConfig config;
        config.compiler = std::filesystem::absolute(tool);
        config.generator = config.compiler;
        config.generatedSource = source;
        config.compileArguments = {"-std=c++20"};
        const auto runner = [&](const std::vector<std::string>& args) -> wio::codegen::NativeProbeResult
        {
            for (std::size_t i = 0; i + 1 < args.size(); ++i)
            {
                if (args[i] == "-MF")
                    write(wio::common::filesystem::fromUtf8(args[i + 1]),
                          "wio_native_inputs: " + wio::common::filesystem::toUtf8(header) + "\n");
                if (args[i] == "-o")
                    write(wio::common::filesystem::fromUtf8(args[i + 1]), "preprocessed fixture");
            }
            if (args.back().starts_with("-print-prog-name="))
                return {0, wio::common::filesystem::toUtf8(config.compiler)};
            return {0, "gcc fixture --dependency-file -dependency_info"};
        };
        Snapshot changed(config, runner);
        changed.captureBeforeBuild();
        require(changed.containsInput(header), "protect observed header destinations");
        const auto unrelated = fixtures.file("unrelated");
        write(unrelated, "not an input");
        const std::vector<std::filesystem::path> unrelatedTargets{unrelated, fixtures.file("missing-output")};
        require(!changed.containsAnyInput(unrelatedTargets), "batch ignores unrelated and missing destinations");
        const auto hardLink = fixtures.file("header-hard-link");
        std::filesystem::create_hard_link(header, hardLink);
        const std::vector<std::filesystem::path> aliasedTargets{unrelated, hardLink};
        require(changed.containsAnyInput(aliasedTargets), "batch protects a hard-link alias in any position");
        require(changed.containsInput(hardLink), "single-file guard protects hard-link aliases");
        // Observe identities anew on each guard: a formerly unrelated output
        // can become a hard link after dependency capture.
        std::filesystem::remove(unrelated);
        std::filesystem::create_hard_link(header, unrelated);
        require(changed.containsAnyInput(unrelatedTargets), "do not cache stale file identities across guards");
        const auto symbolicLink = fixtures.file("header-symbolic-link");
        std::error_code linkError;
        std::filesystem::create_symlink(std::filesystem::absolute(header), symbolicLink, linkError);
        if (!linkError)
        {
            require(changed.containsInput(symbolicLink), "follow symbolic-link aliases when supported");
            const auto relativeLink = fixtures.file("header-relative-symbolic-link");
            std::filesystem::create_symlink(header.filename(), relativeLink);
            require(changed.containsInput(relativeLink), "follow valid relative symbolic-link aliases");
        }
        require(!changed.containsAnyInput({}), "empty output batch is safe");
        write(header, "after");
        changed.captureAfterBuild(artifact);
        const auto json = changed.toJson();
        require(json.find("\"knownInputsStable\": false") != std::string::npos, "detect concurrent input changes");
        require(json.find("input-changed-during-build") != std::string::npos, "explain changed inputs");

        int linkerQueries = 0;
        int versionQueries = 0;
        const auto countingRunner = [&](const std::vector<std::string>& args)
        {
            linkerQueries += args.back() == "-print-prog-name=ld";
            versionQueries += args.back() == "--version";
            return runner(args);
        };
        Snapshot before(config, countingRunner);
        before.captureBeforeBuild();
        require(!before.linkerCaptureArguments().empty() && !before.linkerCaptureArguments().empty(),
                "repeated linker capture remains available");
        require(linkerQueries == 1 && versionQueries == 1, "query each tool option once per observation");
        Snapshot fresh(config, countingRunner);
        fresh.captureBeforeBuild();
        require(linkerQueries == 2 && versionQueries == 2, "post-build snapshot independently queries tools");
        before.captureAfterBuild(artifact, true, fresh);
        require(before.toJson().find("\"knownInputsStable\": true") != std::string::npos,
                "share fresh unchanged file observations");

        Snapshot changedBefore(config, runner);
        changedBefore.captureBeforeBuild();
        write(header, "changed after first observation");
        Snapshot changedFresh(config, runner);
        changedFresh.captureBeforeBuild();
        changedBefore.captureAfterBuild(artifact, true, changedFresh);
        require(changedBefore.toJson().find("\"knownInputsStable\": false") != std::string::npos,
                "fresh shared observations still detect content changes");
        if (!linkError)
        {
            const auto replacement = fixtures.file("replacement-header");
            write(replacement, "changed after first observation");
            auto aliasConfig = config;
            aliasConfig.explicitInputs.push_back(symbolicLink);
            Snapshot aliasBefore(aliasConfig, runner);
            aliasBefore.captureBeforeBuild();
            std::filesystem::remove(symbolicLink);
            std::filesystem::create_symlink(std::filesystem::absolute(replacement), symbolicLink);
            Snapshot aliasFresh(aliasConfig, runner);
            aliasFresh.captureBeforeBuild();
            aliasBefore.captureAfterBuild(artifact, true, aliasFresh);
            require(aliasBefore.toJson().find("\"knownInputsStable\": false") != std::string::npos,
                    "shared observations detect same-content symlink retargeting");
        }

        const auto extra = fixtures.file("extra-input");
        write(extra, "original extra input");
        auto extraConfig = config;
        extraConfig.explicitInputs.push_back(extra);
        Snapshot extraBefore(extraConfig, runner);
        extraBefore.captureBeforeBuild();
        Snapshot withoutExtra(config, runner);
        withoutExtra.captureBeforeBuild();
        write(extra, "changed extra input");
        extraBefore.captureAfterBuild(artifact, true, withoutExtra);
        require(extraBefore.toJson().find("\"knownInputsStable\": false") != std::string::npos,
                "unshared inputs receive a direct post-build check");

        Snapshot self(config, runner);
        self.captureBeforeBuild();
        write(header, "changed before self revalidation");
        self.captureAfterBuild(artifact, true, self);
        require(self.toJson().find("\"knownInputsStable\": false") != std::string::npos,
                "a snapshot cannot authorize its own stale observations");

        int retriedQueries = 0;
        Snapshot retry(config,
                       [&](const std::vector<std::string>& args)
                       {
                           if (args.back() == "-print-prog-name=ld" && ++retriedQueries == 1)
                               return wio::codegen::NativeProbeResult{1, "transient probe failure"};
                           return runner(args);
                       });
        retry.captureBeforeBuild();
        require(!retry.linkerCaptureArguments().empty() && retriedQueries == 2, "failed tool queries are not memoized");

#ifndef __APPLE__
        // A fresh GNU -### plan already identifies its compiler, assembler and
        // collect2. Skip only their redundant queries, not executable hashing.
        struct PlannedTools final
        {
            std::vector<std::filesystem::path> files;
            ~PlannedTools()
            {
                for (const auto& path : files)
                {
                    std::error_code ignored;
                    std::filesystem::remove(path, ignored);
                }
            }
        } plannedTools;
        for (const auto* name : {"cc1plus", "as", "collect2"})
        {
            auto file = fixtures.directory() / name;
#ifdef _WIN32
            file += ".exe";
#endif
            write(file, "planned executable");
            plannedTools.files.push_back(file);
        }
        int driverPlans = 0;
        int redundantQueries = 0;
        const auto plannedRunner = [&](const std::vector<std::string>& args)
        {
            if (std::ranges::find(args, "-###") != args.end())
            {
                ++driverPlans;
                std::ostringstream plan;
                for (std::size_t i = 0; i < plannedTools.files.size(); ++i)
                {
                    plan << std::quoted(wio::common::filesystem::toGenericUtf8(plannedTools.files[i]));
                    plan << (i == 2 ? " -lfixture\n" : " -o temporary\n");
                }
                return wio::codegen::NativeProbeResult{0, plan.str()};
            }
            for (const auto* name : {"cc1plus", "as", "collect2"})
                redundantQueries += args.back() == std::string("-print-prog-name=") + name;
            return runner(args);
        };
        auto plannedConfig = config;
        plannedConfig.enableCache = true;
        Snapshot plannedBefore(plannedConfig, plannedRunner);
        plannedBefore.captureBeforeBuild();
        require(redundantQueries == 0 && driverPlans == 1, "fresh plan avoids redundant GNU tool queries");
        for (const auto& file : plannedTools.files)
            require(plannedBefore.containsInput(file), "planned executables remain protected inputs");
        write(plannedTools.files[0], "changed planned executable");
        Snapshot plannedFresh(plannedConfig, plannedRunner);
        plannedFresh.captureBeforeBuild();
        require(redundantQueries == 0 && driverPlans == 2, "each observation independently captures its driver plan");
        plannedBefore.captureAfterBuild(artifact, true, plannedFresh);
        require(plannedBefore.toJson().find("\"knownInputsStable\": false") != std::string::npos,
                "fresh planned tool hashes detect concurrent changes");
        std::filesystem::remove(plannedTools.files[1]);
        Snapshot incompletePlan(plannedConfig, plannedRunner);
        incompletePlan.captureBeforeBuild();
        require(redundantQueries == 1, "missing/unrecognized planned tool retains its explicit query fallback");

        write(plannedTools.files[1], "restored assembler");
        // setup-python supplies LD_LIBRARY_PATH on hosted Linux. That is a
        // deliberate production cache bypass, not a classified fixture. Scope
        // only this fake-runner matrix to a clean loader environment, as the
        // real-driver test does; never relax production environment checks.
        const ScopedUnsetEnvironment noPreload("LD_PRELOAD");
        const ScopedUnsetEnvironment noLibraryPath("LD_LIBRARY_PATH");
        const ScopedUnsetEnvironment noDyldInsert("DYLD_INSERT_LIBRARIES");
        const ScopedUnsetEnvironment noDyldPath("DYLD_LIBRARY_PATH");
        const ScopedUnsetEnvironment noClangOverride("CCC_OVERRIDE_OPTIONS");
        const ScopedUnsetEnvironment noRcDebug("RC_DEBUG_OPTIONS");
        const auto libraryDirectory = fixtures.directory() / "libraries";
        std::filesystem::create_directories(libraryDirectory);
        const auto staticLibrary = libraryDirectory / "libfixture.a";
        const auto foreignLibrary = libraryDirectory / "libfixture.dylib";
        write(staticLibrary, "!<arch>\nstatic input");
        auto searchConfig = plannedConfig;
        std::string outputFormat = "elf64-x86-64";
        const auto searchRunner = [&](const std::vector<std::string>& args) -> wio::codegen::NativeProbeResult
        {
            if (args.back() == "--verbose")
                return {0, "OUTPUT_FORMAT(" + outputFormat + ")\nSEARCH_DIR(\"" +
                               wio::common::filesystem::toGenericUtf8(libraryDirectory) + "\");\n"};
            return plannedRunner(args);
        };
        Snapshot elfBefore(searchConfig, searchRunner);
        elfBefore.captureBeforeBuild();
        const auto elfKey = elfBefore.cacheKey();
        require(!elfKey.empty(), "classified ELF fixture authorizes a complete observation");
        require(elfBefore.toJson().find("\"candidateChecks\": 2}") != std::string::npos,
                "ELF observes only its two search candidates");
        write(foreignLibrary, "!<arch>\nnot an ELF search candidate");
        Snapshot elfForeign(searchConfig, searchRunner);
        elfForeign.captureBeforeBuild();
        require(elfForeign.cacheKey() == elfKey && !elfForeign.containsInput(foreignLibrary),
                "foreign suffix does not alter a classified ELF search");
        const auto sharedCandidate = libraryDirectory / "libfixture.so";
        write(sharedCandidate, "!<arch>\nnew higher-priority ELF candidate");
        Snapshot elfChanged(searchConfig, searchRunner);
        elfChanged.captureBeforeBuild();
        require(elfChanged.cacheKey() != elfKey && elfChanged.containsInput(sharedCandidate),
                "new shared candidate invalidates ELF reuse");
        const auto oldStatic = elfChanged.cacheKey();
        write(staticLibrary, "!<arch>\nchanged static bytes");
        Snapshot elfContent(searchConfig, searchRunner);
        elfContent.captureBeforeBuild();
        require(elfContent.cacheKey() != oldStatic, "static candidates remain content-hashed");

        outputFormat = "pei-x86-64";
        Snapshot peBefore(searchConfig, searchRunner);
        peBefore.captureBeforeBuild();
        const auto peKey = peBefore.cacheKey();
        require(!peKey.empty() && peBefore.toJson().find("\"candidateChecks\": 8}") != std::string::npos,
                "PE observes every import/direct-DLL candidate");
        write(foreignLibrary, "!<arch>\nchanged unrelated Darwin input");
        Snapshot peForeign(searchConfig, searchRunner);
        peForeign.captureBeforeBuild();
        require(peForeign.cacheKey() == peKey && !peForeign.containsInput(sharedCandidate),
                "foreign formats do not alter PE search validity");
        const auto importCandidate = libraryDirectory / "libfixture.dll.a";
        write(importCandidate, "!<arch>\nnew PE import candidate");
        Snapshot peChanged(searchConfig, searchRunner);
        peChanged.captureBeforeBuild();
        require(peChanged.cacheKey() != peKey && peChanged.containsInput(importCandidate),
                "new PE import candidate invalidates reuse");

        outputFormat = "unknown";
        Snapshot unknownFormat(searchConfig, searchRunner);
        unknownFormat.captureBeforeBuild();
        require(unknownFormat.containsInput(foreignLibrary) &&
                    unknownFormat.toJson().find("\"candidateChecks\": 11}") != std::string::npos,
                "unknown formats retain all previous candidates");
        outputFormat = "elf64-x86-64";
        searchConfig.explicitInputs.push_back(foreignLibrary);
        Snapshot explicitBefore(searchConfig, searchRunner);
        explicitBefore.captureBeforeBuild();
        write(foreignLibrary, "!<arch>\nchanged explicit foreign-suffix input");
        Snapshot explicitAfter(searchConfig, searchRunner);
        explicitAfter.captureBeforeBuild();
        require(explicitBefore.cacheKey() != explicitAfter.cacheKey() && explicitAfter.containsInput(foreignLibrary),
                "explicit inputs are never discarded by suffix policy");
#endif

        config.compileArguments.push_back("@untrusted-response-file");
        bool preprocessed = false;
        Snapshot unknown(config,
                         [&](const std::vector<std::string>& args)
                         {
                             for (const auto& arg : args)
                                 preprocessed |= arg == "-E";
                             return runner(args);
                         });
        unknown.captureBeforeBuild();
        require(!preprocessed, "do not forward unknown options into extra processes");
        require(unknown.linkerCaptureArguments().empty(), "do not change an unclassified link invocation");
        unknown.captureAfterBuild(artifact);
        require(unknown.toJson().find("unclassified-compile-option") != std::string::npos, "unknown input reason");
        config.compileArguments.pop_back();
        config.enableCache = true;
        bool guardedDateExpansion = false;
        Snapshot guarded(config,
                         [&](const std::vector<std::string>& args)
                         {
                             if (std::ranges::find(args, "-E") != args.end())
                                 guardedDateExpansion = std::ranges::find(args, "-Werror=date-time") != args.end();
                             return runner(args);
                         });
        guarded.captureBeforeBuild();
        require(guardedDateExpansion, "volatile date expansion must not authorize reuse");
        for (const auto* argument :
             {"-DONLY_LINK=1", "-Wl,@hidden.rsp", "-Wl,-T,hidden.ld", "-fplugin=hidden.so", "@hidden.rsp"})
        {
            config.linkArguments = {argument};
            bool planned = false;
            Snapshot unclassifiedLink(config,
                                      [&](const std::vector<std::string>& args)
                                      {
                                          planned |= std::ranges::find(args, "-###") != args.end();
                                          require(std::ranges::find(args, argument) == args.end(),
                                                  "unknown link flags are not probed");
                                          return runner(args);
                                      });
            unclassifiedLink.captureBeforeBuild();
            require(!planned && unclassifiedLink.cacheKey().empty(), "unclassified link context never reuses");
            require(unclassifiedLink.containsInput(header), "safe header observations remain available");
            require(unclassifiedLink.toJson().find("unclassified-link-option") != std::string::npos,
                    "explain link-only flag bypass");
        }
        config.linkArguments.clear();
        for (const auto* argument : {"-march=native", "-mtune=native", "-mcpu=native"})
        {
            config.compileArguments.push_back(argument);
            Snapshot cpu(config, runner);
            cpu.captureBeforeBuild();
            require(cpu.cacheKey().empty(), "host-dependent CPU expansion is not cacheable");
            require(cpu.toJson().find("host-cpu-option-unclassified") != std::string::npos,
                    "explain CPU context bypass");
            config.compileArguments.pop_back();
        }
        config.enableCache = false;
        config.compileArguments.insert(config.compileArguments.end(), {"-D", "PAIR_VALUE=1"});
        config.linkArguments = {"-D", "PAIR_VALUE=1"};
        Snapshot repeatedPair(config, runner);
        repeatedPair.captureBeforeBuild();
        require(!repeatedPair.linkerCaptureArguments().empty(), "complete repeated compile options are accepted");
        config.compileArguments.resize(1);
        config.linkArguments = {"-fuse-ld=custom"};
        Snapshot customLinker(config, runner);
        customLinker.captureBeforeBuild();
        require(customLinker.linkerCaptureArguments().empty(), "do not probe a different linker than the build uses");
#ifdef __APPLE__
        config.linkArguments = {"-Xlinker", "-install_name", "-Xlinker", "@rpath/fixture.dylib"};
        Snapshot installName(config, runner);
        installName.captureBeforeBuild();
        require(!installName.linkerCaptureArguments().empty(), "Apple install-name values are not response files");
#endif
        std::cout << "Native dependency codec checks passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
