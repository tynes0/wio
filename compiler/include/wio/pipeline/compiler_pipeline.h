#pragma once

#include "wio/frontend/session.h"
#include "wio/wir/typed_ir_builder.h"
#include "wio/wir/lowering_pipeline.h"
#include "wio/codegen/wir_cpp_backend.h"
#include "wio/bytecode/compiler.h"

#include <variant>

namespace wio::pipeline
{
    enum class StopAfter
    {
        Analysis,
        TypedWir,
        LoweredWir,
        Cpp,
        Bytecode
    };

    enum class Stage
    {
        TypedBuild,
        TypedVerify,
        Lowering,
        CppGeneration,
        BytecodeCompilation,
        BytecodeVerification
    };

    struct Diagnostic
    {
        Stage stage;
        std::string code;
        std::string message;
        std::string pass;
        wir::SourceSpan source;
        bool warning = false;
    };

    struct Request
    {
        StopAfter stopAfter = StopAfter::LoweredWir;
        wir::typed::BuildOptions wir;
        codegen::WirCppBackendOptions cpp;
    };

    class Result final
    {
    public:
        [[nodiscard]] bool succeeded() const noexcept;
        [[nodiscard]] const std::vector<Diagnostic>& diagnostics() const noexcept
        {
            return diagnostics_;
        }
        // Actual attempted stages, including a stage that reports a failure.
        [[nodiscard]] const std::vector<Stage>& executedStages() const noexcept
        {
            return stages_;
        }
        [[nodiscard]] const wir::typed::Module& typed() const;
        [[nodiscard]] const wir::lowered::Module& lowered() const;
        [[nodiscard]] const bytecode::Module& bytecode() const;
        [[nodiscard]] const std::string& cpp() const;
        [[nodiscard]] std::string&& takeCpp();

    private:
        friend class CompilerPipeline;
        // IR contains value-owned types, symbols, source paths and metadata;
        // no borrowed AST/analyzer/type-context storage crosses this boundary.
        std::variant<std::monostate, wir::typed::Module, wir::lowered::Module, bytecode::Module, std::string> artifact_;
        std::vector<Diagnostic> diagnostics_;
        std::vector<Stage> stages_;
        bool validInput_ = true;
    };

    class CompilerPipeline final
    {
    public:
        [[nodiscard]] Result run(const frontend::AnalysisResult& analysis, const Request& request = {}) const;
        [[nodiscard]] Result generateCpp(const wir::lowered::Module& module,
                                         const codegen::WirCppBackendOptions& options = {}) const;
        [[nodiscard]] Result compileBytecode(const wir::lowered::Module& module) const;
    };
} // namespace wio::pipeline
