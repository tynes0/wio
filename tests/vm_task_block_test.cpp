#include "wio/bytecode/codec.h"
#include "wio/bytecode/verifier.h"
#include "wio/vm/machine.h"
#include "execution_mutex_internal.h"

#include <array>
#include <atomic>
#include <future>
#include <iostream>
#include <thread>

namespace
{
    namespace bc = wio::bytecode;
    namespace vm = wio::vm;

    class BlockObserver final : public vm::DebugObserver
    {
    public:
        vm::DebugAction onInstruction(const vm::DebugEvent& event) override
        {
            if (event.opcode == bc::Opcode::IntrinsicCall && !observed.exchange(true))
                entered.set_value();
            return vm::DebugAction::Continue;
        }

        std::promise<void> entered;
        std::atomic_bool observed{false};
    };

    bool expect(bool value, const char* message)
    {
        if (!value)
            std::cerr << message << '\n';
        return value;
    }

    bc::Module module()
    {
        bc::Module output;
        output.abiDescriptorVersion = 1;
        output.contract.callTableStableId = 1;
        output.strings = {"Block"};
        output.constants = {bc::Constant{}};
        output.types = {bc::Type{.kind = 1}, bc::Type{.kind = 5}, bc::Type{.kind = 34, .arguments = {1}}};
        bc::Instruction block;
        block.opcode = bc::Opcode::IntrinsicCall;
        block.result = 1;
        block.resultType = 1;
        block.constant = 0;
        block.operands = {0};
        block.intrinsicFamily = 14;
        block.selector = 0;
        bc::Instruction returned;
        returned.opcode = bc::Opcode::Return;
        returned.constant = 0;
        returned.operands = {1};
        bc::Function function;
        function.id = 0;
        function.returnType = 1;
        function.parameters = {{.value = 0, .type = 2}};
        function.blocks = {{.id = 0, .instructions = {block, returned}}};
        output.functions = {function};
        return output;
    }
}

int main()
{
    bool ok = true;
    // A callback/eager coroutine may hold several levels. Suspension restores
    // every level even on exception.
    vm::detail::ExecutionMutex gate;
    std::unique_lock outer{gate};
    std::unique_lock inner{gate};
    std::future<void> entered;
    try
    {
        vm::detail::ExecutionMutex::Suspension release{gate};
        entered = std::async(std::launch::async, [&] { std::scoped_lock worker{gate}; });
        entered.get();
        throw 1;
    }
    catch (int)
    {
    }

    inner.unlock();
    outer.unlock();
    const auto decoded = bc::decode(bc::encode(module()));
    if (!decoded.succeeded() || !bc::Verifier{}.verify(decoded.module).succeeded())
        return 1;
    vm::Machine machine{decoded.module};
    const auto invoke = [&](const vm::Value& task)
    {
        const std::array args{task};
        return machine.invoke(0, args);
    };
    const auto ready = machine.makeExternalTask();
    ok &= expect(machine.complete(ready, vm::Value::signedInteger(42)), "Complete ready task");
    for (int repetition = 0; repetition < 2; ++repetition)
    {
        const auto value = invoke(ready);
        ok &= expect(value.succeeded() && value.value().asSignedInteger() == 42, "Block must not consume a result");
    }

    BlockObserver observer;
    vm::Machine pendingMachine{decoded.module, {.debugObserver = &observer}};
    const auto pending = pendingMachine.makeExternalTask();
    auto observed = observer.entered.get_future();
    auto result = std::async(std::launch::async, [&]
    {
        const std::array args{pending};
        return pendingMachine.invoke(0, args);
    });
    observed.get();
    ok &= expect(pendingMachine.complete(pending, vm::Value::signedInteger(17)), "Complete pending task from another thread");
    const auto completed = result.get();
    ok &= expect(completed.succeeded() && completed.value().asSignedInteger() == 17, "Block makes foreign-thread progress");

    const auto cancelled = machine.makeExternalTask();
    ok &= expect(machine.cancel(cancelled), "Cancel task");
    const auto cancellation = invoke(cancelled);
    ok &= expect(!cancellation.succeeded() && cancellation.error().code == "WVM1165", "Block preserves cancellation");

    const auto faulted = machine.makeExternalTask();
    ok &= expect(machine.fail(faulted, "TEST-FAULT", "original failure"), "Fail task");
    const auto failure = invoke(faulted);
    ok &= expect(!failure.succeeded() && failure.error().code == "TEST-FAULT" &&
                     failure.error().message == "original failure", "Block preserves original failure identity");

    // The main thread's TLS destructors run before static object teardown.
    // A statically owned VM must still be able to acquire its execution gate
    // during shutdown; the gate must not rely on a destroyed TLS container.
    static vm::Machine staticMachine{std::make_shared<const bc::Module>(decoded.module)};
    const auto staticTask = staticMachine.makeExternalTask();
    ok &= expect(staticMachine.complete(staticTask, vm::Value::signedInteger(9)), "Complete static owner task");
    const std::array staticArguments{staticTask};
    const auto staticResult = staticMachine.invoke(0, staticArguments);
    ok &= expect(staticResult.succeeded() && staticResult.value().asSignedInteger() == 9,
                 "Static owner remains valid through program teardown");
    return ok ? 0 : 1;
}
