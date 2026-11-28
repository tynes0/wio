#include "wio/codegen/native_adapter_cache.h"
#include "wio/codegen/native_cpp_cache_policy.h"
#include "wio/common/filesystem/backend_workspace.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace
{
    void require(bool value, const char* message)
    {
        if (!value)
            throw std::runtime_error(message);
    }

    void write(const std::filesystem::path& path, std::string_view value)
    {
        std::ofstream stream(path, std::ios::binary);
        stream << value;
        stream.close();
        require(bool(stream), "fixture write failed");
    }

    std::string read(const std::filesystem::path& path)
    {
        std::ifstream stream(path, std::ios::binary);
        return {std::istreambuf_iterator<char>(stream), {}};
    }
} // namespace

int main()
{
    namespace fs = std::filesystem;
    using namespace wio::codegen;
    try
    {
        using Policy = wio::codegen::NativeCppCachePolicy;
        const std::vector<std::vector<std::string>> firstPlan = {
            {"cc1plus", "-O2", "source.cpp", "-o", "/tmp/first.s"},
            {"as", "-o", "/tmp/first.o", "/tmp/first.s"},
            {"ld", "-plugin-opt=-fresolution=/tmp/first.res", "/tmp/first.o", "library.a", "-o", "a.out"}};
        auto secondPlan = firstPlan;
        secondPlan[0].back() = "/tmp/second.s";
        secondPlan[1] = {"as", "-o", "/tmp/second.o", "/tmp/second.s"};
        secondPlan[2][1] = "-plugin-opt=-fresolution=/tmp/second.res";
        secondPlan[2][2] = "/tmp/second.o";
        require(Policy::canonicalDriverPlan(firstPlan) == Policy::canonicalDriverPlan(secondPlan),
                "temporary driver outputs do not invalidate reuse");
        secondPlan[0][1] = "-O3";
        require(Policy::canonicalDriverPlan(firstPlan) != Policy::canonicalDriverPlan(secondPlan),
                "effective code-generation flags are part of the cache identity");
        secondPlan = firstPlan;
        secondPlan[2][3] = "other-library.a";
        require(Policy::canonicalDriverPlan(firstPlan) != Policy::canonicalDriverPlan(secondPlan),
                "named driver inputs must not be normalized away");
        for (const auto* cpp : {R"cpp(asm(".incbin file"))cpp", R"cpp(asm(".inc" /* gap */ "bin file"))cpp",
                                R"cpp(asm("\x2e" "incbin file"))cpp", R"cpp(asm("\056include file"))cpp",
                                R"cpp(asm(R"tag(.macro data)tag"))cpp", R"cpp(asm(".irp item,1,2"))cpp",
                                R"cpp(auto n=1'000; asm(".incbin file"))cpp"})
            require(Policy::hasExternalAssemblerInputs(cpp), "assembler external-input policy");
        for (const auto* cpp : {R"cpp(asm("pause"))cpp", R"cpp(char c='"'; const char* x="ok";)cpp",
                                R"cpp(auto n=1'000; auto c=u8'x'; asm("pause"))cpp",
                                R"cpp(/* asm(".incbin file") */ const char* x="safe";)cpp"})
            require(!Policy::hasExternalAssemblerInputs(cpp), "ordinary C++ does not bypass cache");
        wio::common::filesystem::BackendWorkspace fixture;
        const auto source = fixture.file("producer");
        const auto target = fixture.file("restored");
        const auto bytecode = fixture.file("bytecode");
        const auto root = fixture.directory() / "cache";
        const auto key = std::string(64, 'a');
        write(source, "native bytes");
        write(bytecode, "bytecode bytes");
        NativeAdapterCache cache(root);
        require(!cache.restore(key, target), "empty cache misses");
        cache.store(key, source);
        require(cache.restore(key, target) && read(target) == "native bytes", "verified cache hit");
        const auto sourceKey = NativeAdapterCache::sourceKey(key, source, "generator-options");
        require(!sourceKey.empty(), "source context identity");
        require(sourceKey != NativeAdapterCache::sourceKey(key, source, "changed-options"),
                "source context includes code-generation options");
        require(NativeAdapterCache::sourceKey("bad", source, "options").empty(), "reject invalid source identity");
        cache.storeSource(sourceKey, "valid generated C++");
        std::string cachedCpp;
        require(cache.restoreSource(sourceKey, cachedCpp) && cachedCpp == "valid generated C++", "verified source hit");
        write(root / "source-v1", "corrupt source");
        require(!cache.restoreSource(sourceKey, cachedCpp) && cachedCpp == "valid generated C++",
                "source corruption misses without exposing unchecked content");
        cache.storeSource(sourceKey, "valid generated C++");
        require(!cache.restore(std::string(64, 'b'), target), "changed context misses");
        write(root / "producer-v1", "corrupt");
        require(!cache.restore(key, target) && read(target) == "native bytes",
                "corruption misses without damaging output");
        cache.store(key, source);
        write(root / "entry-v1", "truncated");
        require(!cache.restore(key, target), "truncated commit record misses");
        require(!cache.restore("../bad", target), "malformed key misses");
        cache.store(key, source);
        write(source, "other native bytes");
        require(cache.restore(key, target) && read(target) == "native bytes", "cache owns a copy");

        const auto cohortRoot = fixture.directory() / "cohort";
        {
            NativeBuildCohort cohort(cohortRoot, "producer.dll");
            cohort.stage(target, bytecode);
            cohort.commit();
        }
        require(read(cohortRoot / "producer.dll") == "native bytes", "private producer copy");
        require(read(cohortRoot / "module.wiob") == "bytecode bytes", "private bytecode copy");
        require(read(cohortRoot / "receipt-v1").starts_with("wio-native-cohort-v1\n"), "cohort committed last");
        bool refused = false;
        try
        {
            NativeBuildCohort duplicate(cohortRoot, "producer.dll");
        }
        catch (const std::exception&)
        {
            refused = true;
        }
        require(refused, "existing cohorts are not overwritten");

        const auto abandoned = fixture.directory() / "abandoned";
        {
            NativeBuildCohort cohort(abandoned, "producer.dll");
            cohort.stage(target, bytecode);
        }
        require(!fs::exists(abandoned), "failed request removes only its own temporary files");

        const auto unowned = fixture.directory() / "unowned";
        fs::create_directory(unowned);
        write(unowned / "hand-written", "preserve");
        refused = false;
        try
        {
            NativeAdapterCache invalid(unowned);
        }
        catch (const std::exception&)
        {
            refused = true;
        }
        require(refused && read(unowned / "hand-written") == "preserve", "unowned directories are protected");

        for (const auto file : NativeAdapterCache::ownedFiles)
            fs::remove(root / file);
        fs::remove(root);
        fs::remove(fs::path(root.string() + ".build-lock"));
        fs::remove(fs::path(unowned.string() + ".build-lock"));
        fs::remove(unowned / "hand-written");
        fs::remove(unowned);
        for (const auto& file : {"producer.dll", "module.wiob", "receipt-v1"})
            fs::remove(cohortRoot / file);
        fs::remove(cohortRoot);
        std::cout << "Native adapter cache checks passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
