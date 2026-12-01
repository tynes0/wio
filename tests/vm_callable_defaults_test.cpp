#include "wio/bytecode/codec.h"
#include "wio/bytecode/verifier.h"
#include "wio/vm/machine.h"

#include <iostream>
#include <utility>
#include <vector>

namespace
{
    namespace bc = wio::bytecode;
    namespace vm = wio::vm;
    constexpr std::uint32_t I32 = 1;
    constexpr std::uint32_t Callable = 2;
    constexpr std::uint32_t MutableCallable = 3;
    constexpr std::uint32_t ReadOnlyCallable = 4;

    bc::Instruction op(const bc::Opcode code, const std::uint32_t result = bc::InvalidIndex,
                       const std::uint32_t type = bc::InvalidIndex, std::vector<std::uint32_t> operands = {})
    {
        bc::Instruction instruction;
        instruction.opcode = code;
        instruction.constant = 0;
        instruction.result = result;
        instruction.resultType = type;
        instruction.operands = std::move(operands);
        return instruction;
    }

    bc::Module module()
    {
        bc::Module result;
        result.abiDescriptorVersion = 1;
        result.contract.callTableStableId = 1;
        result.constants = {bc::Constant{.kind = bc::ConstantKind::SignedInteger, .bits = 42}};
        result.types = {bc::Type{.kind = 1}, bc::Type{.kind = 5}, bc::Type{.kind = 33, .arguments = {I32}},
                        bc::Type{.kind = 29, .arguments = {Callable}, .flags = 1},
                        bc::Type{.kind = 29, .arguments = {Callable}}};
        result.globals = {bc::Global{.id = 0, .type = Callable, .flags = 1}};
        const auto function = [&](const std::uint32_t returns, std::vector<bc::Instruction> instructions)
        {
            bc::Function fn;
            fn.id = static_cast<std::uint32_t>(result.functions.size());
            fn.returnType = returns;
            bc::Block block;
            block.id = 0;
            block.instructions = std::move(instructions);
            fn.blocks.push_back(std::move(block));
            result.functions.push_back(std::move(fn));
        };
        const auto indirect = [&](const std::uint32_t target)
        {
            auto instruction = op(bc::Opcode::IndirectCall, 2, I32, {target});
            instruction.signatureTypes = {Callable};
            return instruction;
        };
        auto reference = op(bc::Opcode::FunctionReference, 1, Callable);
        reference.callee = 2;
        auto global = op(bc::Opcode::GlobalPlace, 0, MutableCallable);
        global.global = 0;

        function(Callable, {op(bc::Opcode::DefaultValue, 0, Callable),
                            op(bc::Opcode::Return, bc::InvalidIndex, bc::InvalidIndex, {0})});
        function(I32, {op(bc::Opcode::DefaultValue, 0, Callable), indirect(0),
                       op(bc::Opcode::Return, bc::InvalidIndex, bc::InvalidIndex, {2})});
        function(I32,
                 {op(bc::Opcode::Constant, 0, I32), op(bc::Opcode::Return, bc::InvalidIndex, bc::InvalidIndex, {0})});
        result.functions.back().callableType = Callable;
        function(Callable, {global, reference, op(bc::Opcode::Replace, bc::InvalidIndex, bc::InvalidIndex, {0, 1}),
                            op(bc::Opcode::Load, 2, Callable, {0}),
                            op(bc::Opcode::Return, bc::InvalidIndex, bc::InvalidIndex, {2})});
        function(I32, {global, op(bc::Opcode::Load, 1, Callable, {0}), indirect(1),
                       op(bc::Opcode::Return, bc::InvalidIndex, bc::InvalidIndex, {2})});
        function(0, {op(bc::Opcode::LocalPlace, 0, MutableCallable), reference,
                     op(bc::Opcode::Store, bc::InvalidIndex, bc::InvalidIndex, {0, 1}), op(bc::Opcode::Return)});
        function(0, {op(bc::Opcode::LocalPlace, 0, ReadOnlyCallable), op(bc::Opcode::DefaultValue, 3, Callable),
                     op(bc::Opcode::PlaceInit, bc::InvalidIndex, bc::InvalidIndex, {0, 3}), reference,
                     op(bc::Opcode::Replace, bc::InvalidIndex, bc::InvalidIndex, {0, 1}), op(bc::Opcode::Return)});
        function(0, {op(bc::Opcode::LocalPlace, 0, MutableCallable), op(bc::Opcode::DefaultValue, 1, Callable),
                     op(bc::Opcode::PlaceInit, bc::InvalidIndex, bc::InvalidIndex, {0, 1}),
                     op(bc::Opcode::PlaceInit, bc::InvalidIndex, bc::InvalidIndex, {0, 1}), op(bc::Opcode::Return)});
        return result;
    }

    bool expect(const bool condition, const char* message)
    {
        if (!condition)
            std::cerr << message << '\n';
        return condition;
    }
} // namespace

int main()
{
    const auto decoded = bc::decode(bc::encode(module()));
    if (!decoded.succeeded())
        return 1;
    const auto verification = bc::Verifier{}.verify(decoded.module);
    if (!verification.succeeded())
    {
        for (const auto& diagnostic : verification.diagnostics())
            std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
        return 1;
    }
    vm::Machine machine{decoded.module};
    const auto empty = machine.invoke(0);
    bool ok = expect(empty.succeeded() && empty.value().kind() == vm::Value::Kind::Callable &&
                         empty.value().callableFunction() == bc::InvalidIndex && empty.value().captureCount() == 0,
                     "Default callable must be initialized and unbound, not an empty VM slot or null");
    const auto unbound = machine.invoke(1);
    ok &= expect(!unbound.succeeded() && unbound.error().code == "WVM1148",
                 "Calling an unbound default must fail explicitly without accessing an invalid function");
    const auto globalDefault = machine.invoke(4);
    ok &= expect(!globalDefault.succeeded() && globalDefault.error().code == "WVM1148",
                 "Default callable globals must be initialized before first assignment");
    const auto replaced = machine.invoke(3);
    ok &= expect(replaced.succeeded() && replaced.value().callableFunction() == 2,
                 "A default global callable must accept normal replacement");
    for (int iteration = 0; iteration < 3; ++iteration)
    {
        const auto called = machine.invoke(4);
        ok &= expect(called.succeeded() && called.value().asSignedInteger() == 42,
                     "Callable global state must persist across host invocations");
    }
    const auto uninitialized = machine.invoke(5);
    ok &= expect(!uninitialized.succeeded() && uninitialized.error().code == "WVM1042",
                 "The fix must not permit stores into uninitialized locals");
    const auto readonly = machine.invoke(6);
    ok &= expect(!readonly.succeeded() && readonly.error().code == "WVM1042",
                 "The fix must not permit replacement of initialized read-only locals");
    const auto twice = machine.invoke(7);
    ok &= expect(!twice.succeeded() && twice.error().code == "WVM1041", "The fix must not permit repeated PlaceInit");
    return ok ? 0 : 1;
}
