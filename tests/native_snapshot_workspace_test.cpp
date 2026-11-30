#include "wio/codegen/native_dependency_snapshot.h"
#include "wio/common/filesystem/filesystem.h"
#include "std_hash.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <new>
#include <stdexcept>

namespace
{
    thread_local std::size_t largestAllocation = 0;
}

void* operator new(std::size_t size)
{
    largestAllocation = std::max(largestAllocation, size);
    if (auto* value = std::malloc(size ? size : 1))
        return value;
    throw std::bad_alloc();
}

void operator delete(void* value) noexcept
{
    std::free(value);
}

void operator delete(void* value, std::size_t) noexcept
{
    std::free(value);
}

int main()
{
    try
    {
        namespace filesystem = wio::common::filesystem;
        using wio::codegen::NativeDependencySnapshot;
        filesystem::BackendWorkspace files;
        const auto tool = files.file("large-tool");
        const auto source = files.file("source");
        const auto artifact = files.file("artifact");
        struct Archive final
        {
            std::filesystem::path path;
            ~Archive()
            {
                std::error_code ignored;
                std::filesystem::remove(path, ignored);
            }
        } archive{files.directory() / "large-input.a"};
        {
            std::ofstream output(tool, std::ios::binary);
            const std::string block(4096, 'x');
            for (std::size_t i = 0; i < 2048; ++i)
                output.write(block.data(), static_cast<std::streamsize>(block.size()));
            output.seekp(0);
            output << "!<arch>\n";
        }
        std::ofstream(source) << "int fixture;\n";
        std::filesystem::copy_file(tool, artifact);
        std::filesystem::copy_file(tool, archive.path);
        auto expectedInput = std::string(8 * 1024 * 1024, 'x');
        expectedInput.replace(0, 8, "!<arch>\n");
        const auto expected = wio::runtime::std_hash::Sha256(expectedInput);
        expectedInput.clear();
        expectedInput.shrink_to_fit();
        wio::codegen::NativeDependencyConfig config;
        config.compiler = std::filesystem::absolute(tool);
        config.generator = config.compiler;
        config.generatedSource = source;
        config.compileArguments = {"-std=c++20"};
        config.linkArguments = {filesystem::toGenericUtf8(archive.path)};
        const auto runner = [&](const std::vector<std::string>& args) -> wio::codegen::NativeProbeResult
        {
            for (std::size_t i = 0; i + 1 < args.size(); ++i)
            {
                if (args[i] == "-MF")
                    std::ofstream(filesystem::fromUtf8(args[i + 1]))
                        << "fixture: " << filesystem::toGenericUtf8(source) << '\n';
                if (args[i] == "-o")
                    std::ofstream(filesystem::fromUtf8(args[i + 1])) << "fixture preprocessed\n";
            }
            if (args.back().starts_with("-print-prog-name="))
                return {0, filesystem::toGenericUtf8(config.compiler)};
            return {0, "gcc fixture"};
        };
        largestAllocation = 0;
        NativeDependencySnapshot snapshot(config, runner);
        snapshot.captureBeforeBuild();
        snapshot.captureAfterBuild(artifact);
        const auto maximum = largestAllocation;
        const auto report = snapshot.toJson();
        if (maximum > 128 * 1024)
            throw std::runtime_error("dependency/artifact hashing allocated an input-sized buffer");
        if (report.find(expected) == std::string::npos ||
            report.find("\"knownInputsStable\": true") == std::string::npos)
            throw std::runtime_error("streamed dependency/artifact digest mismatch");
        std::ofstream(tool, std::ios::binary | std::ios::app) << "changed";
        snapshot.captureAfterBuild(artifact);
        if (snapshot.toJson().find("\"knownInputsStable\": false") == std::string::npos)
            throw std::runtime_error("streamed revalidation missed changed input size/content");
        std::cout << "8 MiB input/artifact largest_allocation_bytes=" << maximum
                  << "; unchanged digest and changed-file rejection passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
