#include "wio/frontend/session.h"

#include "wio/common/exception.h"
#include "wio/lexer/lexer.h"
#include "wio/parser/parser.h"
#include "wio/sema/analyzer.h"

#include <stdexcept>
#include <utility>

namespace wio::frontend
{
    namespace detail
    {
        struct AnalysisState
        {
            explicit AnalysisState(AnalysisOptions settings) : diagnostics(settings.emitDiagnostics), options(settings)
            {
                diagnostics.setWarningsAsErrors(settings.warningsAsErrors);
            }

            // Destruction order matters: the analyzer releases symbol/scope
            // graphs before the AST and its canonical types are destroyed.
            sema::TypeContext types;
            Logger diagnostics;
            AnalysisOptions options;
            Ref<Program> program;
            std::unique_ptr<sema::SemanticAnalyzer> analyzer;
            bool started = false;
            bool successful = false;
        };
    } // namespace detail

    AnalysisScope::AnalysisScope(sema::TypeContext& types, Logger& diagnostics) noexcept
        : types_(types), diagnostics_(diagnostics)
    {
    }

    AnalysisResult::AnalysisResult(std::shared_ptr<detail::AnalysisState> state) : state_(std::move(state))
    {
    }

    bool AnalysisResult::succeeded() const noexcept
    {
        return state_->successful;
    }

    const Ref<Program>& AnalysisResult::program() const noexcept
    {
        return state_->program;
    }

    const std::vector<DiagnosticRecord>& AnalysisResult::diagnostics() const noexcept
    {
        return state_->diagnostics.diagnostics();
    }

    sema::TypeContext& AnalysisResult::types() const noexcept
    {
        return state_->types;
    }

    AnalysisScope AnalysisResult::activate() const noexcept
    {
        return {state_->types, state_->diagnostics};
    }

    AnalysisSession::AnalysisSession(AnalysisOptions options) : state_(std::make_shared<detail::AnalysisState>(options))
    {
    }

    AnalysisScope AnalysisSession::activate() const noexcept
    {
        return {state_->types, state_->diagnostics};
    }

    AnalysisResult AnalysisSession::analyze(Ref<Program> program)
    {
        if (state_->started)
            throw std::logic_error("a frontend session can analyze only one import closure");
        if (!program)
            throw std::invalid_argument("frontend analysis requires a program");
        state_->started = true;
        state_->program = std::move(program);
        auto scope = activate();
        if (state_->diagnostics.getErrorCount() != 0)
            return AnalysisResult{state_};
        state_->analyzer = std::make_unique<sema::SemanticAnalyzer>(state_->options.target);
        state_->analyzer->setCanonicalAbiExports(state_->options.canonicalAbiExports);
        state_->analyzer->setSymbolVisibility(state_->options.symbolVisibility);
        state_->analyzer->analyze(state_->program);
        state_->successful = state_->diagnostics.getErrorCount() == 0;
        return AnalysisResult{state_};
    }

    AnalysisResult AnalysisSession::analyzeSource(std::string source, std::string sourceName)
    {
        if (state_->started)
            throw std::logic_error("a frontend session can analyze only one import closure");
        auto scope = activate();
        try
        {
            Lexer lexer{std::move(source), std::move(sourceName)};
            Parser parser{lexer.lex()};
            return analyze(parser.parseProgram());
        }
        catch (const CompilationError& error)
        {
            if (state_->diagnostics.diagnostics().empty())
                state_->diagnostics.addError("{}", error.what());
        }
        catch (const common::ExceptionWithLocation& error)
        {
            state_->diagnostics.addError("Error [{}]: {}", error.location().toDiagnosticString(), error.what());
        }
        catch (const common::Exception& error)
        {
            state_->diagnostics.addError("{}", error.what());
        }
        state_->started = true;
        return AnalysisResult{state_};
    }

    AnalysisResult analyzeSource(std::string source, std::string sourceName, AnalysisOptions options)
    {
        AnalysisSession session{options};
        return session.analyzeSource(std::move(source), std::move(sourceName));
    }
} // namespace wio::frontend
