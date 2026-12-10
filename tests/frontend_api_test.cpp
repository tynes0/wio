#include "wio/frontend/session.h"
#include "wio/common/exception.h"
#include "wio/lexer/lexer.h"
#include "wio/parser/parser.h"
#include "wio/sema/symbol.h"

#include <future>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace
{
    using namespace wio;

    void require(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    bool containsError(const frontend::AnalysisResult& result, const std::string& text)
    {
        for (const auto& diagnostic : result.diagnostics())
            if (diagnostic.severity == DiagnosticSeverity::Error && diagnostic.message.find(text) != std::string::npos)
                return true;
        return false;
    }

    void lifetimeAndScopes()
    {
        auto result = frontend::analyzeSource("fn Entry() -> i32 { return 42; }", "entry.wio");
        require(result.succeeded() && result.diagnostics().empty(), "valid source failed frontend analysis");
        require(result.program() && !result.program()->statements.empty(), "result lost the AST");
        auto* declaration = result.program()->statements.front()->as<FunctionDeclaration>();
        require(declaration && declaration->name->referencedSymbol.Lock() &&
                    declaration->name->referencedSymbol.Lock()->type,
                "result lost semantic symbols");
        require(result.types().getVoid()->isVoid() && result.types().getUnknown()->isUnknown(),
                "type classification depends on a different active context");
        auto* fallback = &sema::TypeContext::current();
        auto* defaultLogger = &Logger::get();
        {
            auto scope = result.activate();
            require(&sema::TypeContext::current() == &result.types(), "result activation lost its owned context");
            auto nested = frontend::analyzeSource("fn Entry() -> i32 { return 0; }", "nested.wio");
            require(nested.succeeded() && &nested.types() != &result.types(),
                    "nested analysis shares canonical storage");
            require(&sema::TypeContext::current() == &result.types(), "nested activation was not restored");
        }
        require(&sema::TypeContext::current() == fallback && &Logger::get() == defaultLogger,
                "analysis scope leaked into its caller");
    }

    void diagnosticsAndTargets()
    {
        auto bad = frontend::analyzeSource("fn Entry() -> i32 { return missing; }", "bad.wio");
        require(!bad.succeeded() && containsError(bad, "missing"), "semantic failure did not retain diagnostics");
        auto syntax = frontend::analyzeSource("fn Entry( {", "syntax.wio");
        require(!syntax.succeeded() && !syntax.diagnostics().empty(), "parser failure was swallowed");
        auto lexical = frontend::analyzeSource("fn Entry() { let x = \"unfinished", "lexical.wio");
        require(!lexical.succeeded() && !lexical.diagnostics().empty(), "lexer failure was swallowed");
        auto library = frontend::analyzeSource("fn Utility() -> i32 { return 7; }", "library.wio",
                                               {.target = BuildTarget::StaticLibrary});
        require(library.succeeded(), "library analysis incorrectly requires Entry");
        auto executable = frontend::analyzeSource("fn Utility() -> i32 { return 7; }", "exe.wio");
        require(!executable.succeeded() && containsError(executable, "Entry"), "executable Entry contract was lost");
        auto good = frontend::analyzeSource("fn Entry() -> i32 { return 1; }", "good.wio");
        require(good.succeeded() && good.diagnostics().empty(), "prior request contaminated a valid analysis");
    }

    void warningPolicy()
    {
        Logger ordinary{false};
        Logger strict{false};
        strict.setWarningsAsErrors(true);
        {
            DiagnosticScope first{ordinary};
            Logger::get().addWarning("warning {}", 7);
            {
                DiagnosticScope second{strict};
                Logger::get().addWarning("strict warning");
                Logger::get().beginDiagnosticProbe();
                Logger::get().addError("speculative failure");
                require(Logger::get().endDiagnosticProbe() == 1, "probe count changed");
            }
            require(&Logger::get() == &ordinary, "diagnostic activation was not restored");
        }
        require(ordinary.getWarningCount() == 1 && ordinary.getErrorCount() == 0, "normal warning policy changed");
        require(strict.getErrorCount() == 1 && strict.diagnostics().size() == 1, "strict/probe diagnostics leaked");
    }

    void concurrentRequests()
    {
        std::vector<std::future<bool>> tasks;
        for (int i = 0; i < 8; ++i)
            tasks.push_back(std::async(
                std::launch::async,
                [i]
                {
                    auto result = frontend::analyzeSource(i % 2 == 0 ? "fn Entry() -> i32 { return 3; }"
                                                                     : "fn Entry() -> i32 { return absent; }",
                                                          "parallel-" + std::to_string(i) + ".wio");
                    return result.succeeded() == (i % 2 == 0) &&
                           (i % 2 == 0 ? result.diagnostics().empty() : containsError(result, "absent"));
                }));
        for (auto& task : tasks)
            require(task.get(), "concurrent frontend requests contaminated each other");
    }

    void mergedClosureAndGenerics()
    {
        Lexer libraryLexer{"fn Add(value: i32) -> i32 { return value + 1; }", "dependency.wio"};
        Parser libraryParser{libraryLexer.lex()};
        auto closure = libraryParser.parseProgram();
        Lexer entryLexer{"fn Entry() -> i32 { return Add(4); }", "main.wio"};
        Parser entryParser{entryLexer.lex()};
        auto entry = entryParser.parseProgram();
        for (auto& statement : entry->statements)
            closure->statements.push_back(std::move(statement));
        frontend::AnalysisSession session;
        auto merged = session.analyze(closure);
        require(merged.succeeded(), "caller-owned merged import closure did not resolve");
        bool rejectedReuse = false;
        try
        {
            (void)session.analyze(closure);
        }
        catch (const std::logic_error&)
        {
            rejectedReuse = true;
        }
        require(rejectedReuse, "session silently reused old diagnostic/type state");

        auto generic = frontend::analyzeSource(R"WIO(
object Box<T>
{
    public value: T;
    OnConstruct(value: T) { self.value = value; }
    public fn Read() -> T { return self.value; }
}
fn Echo<T>(value: T) -> T { return value; }
fn Entry() -> i32
{
    let owner = Box<i32>(7);
    let read = owner.Read;
    return Echo<i32>(read());
}
)WIO",
                                               "generic.wio");
        require(generic.succeeded(), "generic-owner bound method failed independent semantic analysis");
        auto native = frontend::analyzeSource(R"WIO(
[Native, CppName(frontend_probe::Read)]
fn Read() -> i32;
fn Entry() -> i32 { return Read(); }
)WIO",
                                              "native-declarations.wio");
        require(native.succeeded(), "native declaration analysis tried to require a C++ backend");
    }
    void declarationOrder()
    {
        auto result = frontend::analyzeSource(R"WIO(
realm Forward {
    type Cardinal = u64;
    component AliasedConst<const N: Cardinal = 4> { data: [i32; N]; }
    type Scalar = i32;
    component Specialized<T> { public value: T; }
    [Specialize(Scalar)] component Specialized { public value: i32; public selected: bool; }
    fn Echo(value: Later) -> Later { return value; }
    object First { public field: Later?; public fn Echo(value: Later) -> Later { return value; } }
    type Alias = Later;
    object Box<T = Alias> { public field: T; }
    component Fixed<const N: u64 = Length> { data: [i32; N]; }
    const Length: Count = 4;
    type Count = u64;
    object Later {}
}
fn Entry() -> i32 { return 0; }
)WIO", "forward-signatures.wio");
        if (!result.succeeded())
        {
            for (const auto& diagnostic : result.diagnostics())
                std::cerr << diagnostic.message << '\n';
        }
        require(result.succeeded(), "forward declarations/defaults did not resolve independently of order");

        frontend::AnalysisSession session;
        auto active = session.activate();
        Lexer groupedLexer(R"WIO(
fn Make() -> Later { return Later(7); }
component Later { public value: i32; }
fn Entry() -> i32 { return Make().value - 7; }
)WIO", "grouped-forward-constructor.wio");
        Parser groupedParser(groupedLexer.lex());
        auto groupedProgram = groupedParser.parseProgram();
        std::vector<NodePtr<Statement>> declarations;
        declarations.push_back(std::move(groupedProgram->statements.front()));
        groupedProgram->statements.front() = makeNodePtr<DeclarationGroup>(std::move(declarations));
        auto grouped = session.analyze(groupedProgram);
        if (!grouped.succeeded())
            for (const auto& diagnostic : grouped.diagnostics())
                std::cerr << diagnostic.message << '\n';
        require(grouped.succeeded(), "declaration groups analyzed a function body before later layouts/constructors");
    }
} // namespace

int main()
{
    try
    {
        lifetimeAndScopes();
        diagnosticsAndTargets();
        warningPolicy();
        concurrentRequests();
        mergedClosureAndGenerics();
        declarationOrder();
        std::cout << "frontend-api: independent link, owned semantic lifetime, diagnostics and isolation passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
