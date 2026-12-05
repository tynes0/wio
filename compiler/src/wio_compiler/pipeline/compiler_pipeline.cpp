#include "wio/pipeline/compiler_pipeline.h"
#include "wio/bytecode/verifier.h"
#include "wio/common/profiling.h"
#include "wio/wir/typed_ir_verifier.h"

#include <algorithm>

namespace wio::pipeline
{
    bool Result::succeeded() const noexcept
    {
        return validInput_ && std::ranges::none_of(diagnostics_, [](const Diagnostic& d) { return !d.warning; });
    }

    const wir::typed::Module& Result::typed() const
    {
        return std::get<wir::typed::Module>(artifact_);
    }
    const wir::lowered::Module& Result::lowered() const
    {
        return std::get<wir::lowered::Module>(artifact_);
    }
    const bytecode::Module& Result::bytecode() const
    {
        return std::get<bytecode::Module>(artifact_);
    }
    const std::string& Result::cpp() const
    {
        return std::get<std::string>(artifact_);
    }
    std::string&& Result::takeCpp()
    {
        return std::get<std::string>(std::move(artifact_));
    }

    Result CompilerPipeline::run(const frontend::AnalysisResult& analysis, const Request& request) const
    {
        Result result;
        result.validInput_ = analysis.succeeded();
        if (!result.validInput_ || request.stopAfter == StopAfter::Analysis)
            return result;

        // Only the AST-to-Typed bridge needs this activation/owner. All
        // resulting IR and backend artifacts remain usable after its release.
        auto activation = analysis.activate();
        result.stages_.push_back(Stage::TypedBuild);
        common::profiling::Scope typedScope("WIR.Typed.Build");
        auto typed = wir::typed::Builder{}.build(analysis.program(), request.wir);
        typedScope.stop();
        for (const auto& d : typed.diagnostics())
            result.diagnostics_.push_back({Stage::TypedBuild, d.code, d.message, {}, d.source});
        if (!result.succeeded())
            return result;

        if (request.stopAfter == StopAfter::TypedWir)
        {
            result.stages_.push_back(Stage::TypedVerify);
            common::profiling::Scope verifyScope("WIR.Typed.Verify");
            auto verification = wir::typed::Verifier{}.verify(typed.module());
            for (const auto& d : verification.diagnostics())
                result.diagnostics_.push_back({Stage::TypedVerify, d.code, d.message, {}, d.source});
            if (result.succeeded())
                result.artifact_ = typed.takeModule();
            return result;
        }

        result.stages_.push_back(Stage::Lowering);
        common::profiling::Scope loweringScope("WIR.Lower");
        auto lowered = wir::LoweringPipeline{}.lower(typed.takeModule());
        loweringScope.stop();
        for (const auto& d : lowered.diagnostics())
            result.diagnostics_.push_back({Stage::Lowering, d.code, d.message, d.pass, d.source});
        if (!result.succeeded())
            return result;

        if (request.stopAfter == StopAfter::Cpp || request.stopAfter == StopAfter::Bytecode)
        {
            auto backend = request.stopAfter == StopAfter::Cpp ? generateCpp(lowered.module(), request.cpp)
                                                               : compileBytecode(lowered.module());
            result.stages_.insert(result.stages_.end(), backend.stages_.begin(), backend.stages_.end());
            result.diagnostics_.insert(result.diagnostics_.end(), backend.diagnostics_.begin(),
                                       backend.diagnostics_.end());
            result.artifact_ = std::move(backend.artifact_);
        }
        else
        {
            result.artifact_ = lowered.takeModule();
        }
        return result;
    }

    Result CompilerPipeline::generateCpp(const wir::lowered::Module& module,
                                         const codegen::WirCppBackendOptions& options) const
    {
        Result result;
        result.stages_.push_back(Stage::CppGeneration);
        common::profiling::Scope scope("Backend.Cpp.Generate");
        auto generation = codegen::WirCppBackend{}.generate(module, options);
        for (const auto& d : generation.diagnostics())
            result.diagnostics_.push_back({Stage::CppGeneration,
                                           d.code,
                                           d.message,
                                           {},
                                           d.source,
                                           d.severity == codegen::WirCppDiagnosticSeverity::Warning});
        if (result.succeeded())
            result.artifact_ = generation.takeCode();
        return result;
    }

    Result CompilerPipeline::compileBytecode(const wir::lowered::Module& module) const
    {
        Result result;
        result.stages_.push_back(Stage::BytecodeCompilation);
        auto compilation = bytecode::Compiler{}.compile(module);
        for (const auto& d : compilation.diagnostics())
            result.diagnostics_.push_back({Stage::BytecodeCompilation, d.code, d.message, {}, d.source});
        if (!result.succeeded())
            return result;
        result.stages_.push_back(Stage::BytecodeVerification);
        auto verification = bytecode::Verifier{}.verify(compilation.module());
        for (const auto& d : verification.diagnostics())
            result.diagnostics_.push_back({Stage::BytecodeVerification, d.code, d.message, {}, {}});
        if (result.succeeded())
            result.artifact_ = compilation.takeModule();
        return result;
    }
} // namespace wio::pipeline
