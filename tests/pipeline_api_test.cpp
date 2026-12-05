#include "wio/pipeline/compiler_pipeline.h"
#include "wio/wir/typed_ir_printer.h"
#include "wio/wir/lowered_ir_printer.h"
#include "wio/bytecode/codec.h"

#include <future>
#include <iostream>
#include <stdexcept>

namespace
{
    using namespace wio;
    void require(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    pipeline::Result build(pipeline::StopAfter stop)
    {
        auto analysis = frontend::analyzeSource(R"(
fn Echo<T>(value: T) -> T { return value; }
fn Entry() -> i32 { return Echo<i32>(7); }
)",
                                                "detached-source.wio");
        require(analysis.succeeded(), "valid pipeline fixture failed analysis");
        pipeline::Request request;
        request.stopAfter = stop;
        request.wir.logicalModuleName = "owned-stage-test";
        return pipeline::CompilerPipeline{}.run(analysis, request);
    }

    void stageStops()
    {
        auto check = build(pipeline::StopAfter::Analysis);
        require(check.succeeded() && check.executedStages().empty(), "analysis started later phases");
        auto typed = build(pipeline::StopAfter::TypedWir);
        require(typed.succeeded() &&
                    typed.executedStages() == std::vector{pipeline::Stage::TypedBuild, pipeline::Stage::TypedVerify},
                "typed stop ran lowering/backend");
        require(!wir::typed::Printer{}.print(typed.typed()).empty(), "typed IR lost owned metadata");
        auto lowered = build(pipeline::StopAfter::LoweredWir);
        require(lowered.succeeded() &&
                    lowered.executedStages() == std::vector{pipeline::Stage::TypedBuild, pipeline::Stage::Lowering},
                "lowered stop ran a backend");
        require(!wir::lowered::Printer{}.print(lowered.lowered()).empty(), "lowered IR lost source data");
        auto cpp = build(pipeline::StopAfter::Cpp);
        require(cpp.succeeded() && cpp.executedStages().back() == pipeline::Stage::CppGeneration &&
                    cpp.cpp().find("#include") != std::string::npos,
                "C++ emission failed");
        auto bytecode = build(pipeline::StopAfter::Bytecode);
        require(bytecode.succeeded() && bytecode.executedStages().back() == pipeline::Stage::BytecodeVerification,
                "bytecode emission failed");
        for (auto stage : bytecode.executedStages())
            require(stage != pipeline::Stage::CppGeneration, "bytecode unexpectedly generated C++");
        require(!bytecode::encode(bytecode.bytecode()).empty(), "bytecode was not independently serializable");
    }

    void detachedOwnership()
    {
        auto typed = build(pipeline::StopAfter::TypedWir);
        // The frontend session, source lexer, analyzer and canonical type
        // context are all destroyed. Lowering is entirely value-based.
        auto lowered = wir::LoweringPipeline{}.lower(typed.typed());
        require(lowered.succeeded(), "lowering retained frontend storage");
        auto otherThread =
            std::async(std::launch::async,
                       [module = lowered.takeModule()]()
                       {
                           pipeline::CompilerPipeline pipeline;
                           auto cpp = pipeline.generateCpp(module);
                           auto bytes = pipeline.compileBytecode(module);
                           return cpp.succeeded() && bytes.succeeded() && !bytecode::encode(bytes.bytecode()).empty();
                       });
        require(otherThread.get(), "detached IR/backend generation depends on the former thread context");
    }

    void failedInputDoesNotAdvance()
    {
        auto invalid = frontend::analyzeSource("fn Entry() -> i32 { return missing; }", "bad.wio");
        for (auto stop : {pipeline::StopAfter::Analysis, pipeline::StopAfter::TypedWir, pipeline::StopAfter::LoweredWir,
                          pipeline::StopAfter::Cpp, pipeline::StopAfter::Bytecode})
        {
            auto result = pipeline::CompilerPipeline{}.run(invalid, {.stopAfter = stop});
            require(!result.succeeded() && result.executedStages().empty(), "invalid frontend advanced downstream");
        }
    }
} // namespace

int main()
{
    try
    {
        stageStops();
        detachedOwnership();
        failedInputDoesNotAdvance();
        std::cout << "pipeline-api: owned IR, independent backends and stage stops passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
