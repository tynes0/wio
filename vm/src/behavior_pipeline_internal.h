#pragma once

#include "wio/vm/machine.h"

#include <functional>
#include <vector>

namespace wio::vm::detail
{
    using BehaviorPipeline = std::vector<const bytecode::AttributeProcessor*>;

    struct BehaviorBudget
    {
        std::uint64_t instructions = 0;
        std::size_t frames = 0;
        std::size_t hostDepth = 0;
        std::uintptr_t stackBase = 0;
    };

    struct BehaviorServices
    {
        std::function<ExecutionResult(std::uint32_t)> construct;
        std::function<ExecutionResult(std::uint32_t, std::vector<Value>&)> invoke;
        std::function<ExecutionResult(std::uint32_t, std::vector<Value>&)> invokeCleanup;
        std::function<void(Value&, ExecutionError&)> cleanup;
        std::function<Value(const Value&)> borrowObject;
        std::function<Value(std::function<ExecutionResult()>)> makeProceed;
        std::function<void(const Value&)> retireProceed;
    };

    // State belongs to the invocation, not a Machine facade: async frames can
    // resume through another facade after their original caller has returned.
    class BehaviorInvocation final
    {
    public:
        BehaviorInvocation(const bytecode::Module& module, const BehaviorPipeline& pipeline, Value receiver);
        [[nodiscard]] bool hasAround() const noexcept;
        [[nodiscard]] bool skipped() const noexcept;
        [[nodiscard]] ExecutionResult initialize(BehaviorServices& services);
        [[nodiscard]] ExecutionResult enter(BehaviorServices& services);
        [[nodiscard]] ExecutionResult finish(BehaviorServices& services, const Value& result);
        [[nodiscard]] ExecutionResult around(BehaviorServices& services, std::function<ExecutionResult()> body);
        void unwind(BehaviorServices& services, ExecutionError& error);
        void cleanup(BehaviorServices& services, ExecutionError& error);

    private:
        struct Processor
        {
            const bytecode::AttributeProcessor* descriptor;
            Value instance;
            bool finalized = false;
        };

        [[nodiscard]] ExecutionResult hook(BehaviorServices& services, Processor& processor,
                                           const Value* argument = nullptr, bool unwinding = false);
        [[nodiscard]] ExecutionResult finalize(BehaviorServices& services, bool succeeded);
        [[nodiscard]] ExecutionResult aroundAt(BehaviorServices& services, std::size_t index,
                                               const std::function<ExecutionResult()>& body);

        const bytecode::Module& module_;
        std::vector<Processor> processors_;
        Value receiver_;
        bool entered_ = false;
        bool finished_ = false;
        bool skipped_ = false;
        bool aroundComplete_ = false;
    };

    [[nodiscard]] std::vector<BehaviorPipeline> collectBehaviorPipelines(const bytecode::Module& module);
} // namespace wio::vm::detail
