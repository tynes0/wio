#pragma once

#include "wio/ast/ast.h"
#include "wio/common/build_target.h"
#include "wio/common/logger.h"
#include "wio/sema/type_context.h"

#include <memory>
#include <string>
#include <functional>

namespace wio::frontend
{
    struct AnalysisOptions
    {
        BuildTarget target = BuildTarget::Executable;
        bool canonicalAbiExports = true;
        bool warningsAsErrors = false;
        bool emitDiagnostics = false;
        // Value-owned callback (e.g. a captured immutable package context),
        // retained by the session/result. No driver/backend dependency.
        std::function<bool(const common::Location&, const common::Location&)> symbolVisibility;
    };

    namespace detail
    {
        struct AnalysisState;
    }

    // A scope is thread-bound and must not outlive its session/result owner.
    // Nested activations restore the caller's context, including on failure.
    class AnalysisScope final
    {
    public:
        AnalysisScope(sema::TypeContext& types, Logger& diagnostics) noexcept;
        AnalysisScope(const AnalysisScope&) = delete;
        AnalysisScope& operator=(const AnalysisScope&) = delete;

    private:
        sema::TypeContextScope types_;
        DiagnosticScope diagnostics_;
    };

    class AnalysisResult final
    {
    public:
        [[nodiscard]] bool succeeded() const noexcept;
        [[nodiscard]] const Ref<Program>& program() const noexcept;
        [[nodiscard]] const std::vector<DiagnosticRecord>& diagnostics() const noexcept;
        [[nodiscard]] sema::TypeContext& types() const noexcept;
        [[nodiscard]] AnalysisScope activate() const noexcept;

    private:
        friend class AnalysisSession;
        explicit AnalysisResult(std::shared_ptr<detail::AnalysisState> state);
        // Retains AST, analyzer scopes/symbols and their type context together.
        std::shared_ptr<detail::AnalysisState> state_;
    };

    // One semantic analysis per session. Use a fresh session for each request;
    // this is not the persistent/incremental language server planned for 0.22.
    class AnalysisSession final
    {
    public:
        explicit AnalysisSession(AnalysisOptions options = {});
        AnalysisSession(const AnalysisSession&) = delete;
        AnalysisSession& operator=(const AnalysisSession&) = delete;

        [[nodiscard]] AnalysisScope activate() const noexcept;

        // Accepts the caller's already resolved/merged import closure. Performs
        // exactly the existing semantic passes, not WIR/build/native validation.
        // Existing compiler exceptions propagate so CLI formatting is unchanged.
        [[nodiscard]] AnalysisResult analyze(Ref<Program> program);

        // Standalone source convenience API: ordinary source failures become
        // diagnostics. Does not discover manifests, import std or read headers.
        [[nodiscard]] AnalysisResult analyzeSource(std::string source, std::string sourceName = {});

    private:
        std::shared_ptr<detail::AnalysisState> state_;
    };

    [[nodiscard]] AnalysisResult analyzeSource(std::string source, std::string sourceName = {},
                                               AnalysisOptions options = {});
} // namespace wio::frontend
