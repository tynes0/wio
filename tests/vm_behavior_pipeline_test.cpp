#include "wio/bytecode/codec.h"
#include "wio/bytecode/verifier.h"
#include "wio/vm/machine.h"

#include <iostream>

namespace
{
    namespace bc = wio::bytecode;
    namespace vm = wio::vm;

    bool expect(bool condition, const char* message)
    {
        if (!condition)
            std::cerr << message << '\n';
        return condition;
    }

    bc::Instruction instruction(bc::Opcode opcode)
    {
        bc::Instruction result;
        result.opcode = opcode;
        result.constant = 0;
        return result;
    }

    bc::Module module(bool twice = false)
    {
        bc::Module result;
        result.abiDescriptorVersion = 1;
        result.contract.callTableStableId = 1;
        result.strings = {"Wrapped", "Around", "proceed_result"};
        result.constants = {bc::Constant{}, bc::Constant{.kind = bc::ConstantKind::SignedInteger, .bits = 42}};
        result.types = {bc::Type{.kind = 1}, bc::Type{.kind = 5}, bc::Type{.kind = 28, .nominalKind = 2},
                        bc::Type{.kind = 29, .arguments = {2}}, bc::Type{.kind = 33, .arguments = {1}}};
        auto constant = instruction(bc::Opcode::Constant);
        constant.result = 0;
        constant.resultType = 1;
        constant.constant = 1;
        auto returned = instruction(bc::Opcode::Return);
        returned.operands = {0};
        bc::Function body;
        body.id = 0;
        body.returnType = 1;
        body.blocks = {{.id = 0, .instructions = {constant, returned}}};

        bc::Function around;
        around.id = 1;
        around.returnType = 1;
        around.parameters = {{.value = 0, .type = 3, .ownership = 1}, {.value = 1, .type = 4, .ownership = 2}};
        auto proceed = instruction(bc::Opcode::IndirectCall);
        proceed.result = 2;
        proceed.resultType = 1;
        proceed.operands = {1};
        proceed.signatureTypes = {4};
        returned.operands = {twice ? 3u : 2u};
        around.blocks = {{.id = 0, .instructions = {proceed}}};
        if (twice)
        {
            proceed.result = 3;
            around.blocks.front().instructions.push_back(proceed);
        }
        around.blocks.front().instructions.push_back(returned);
        result.functions = {body, around};
        bc::AttributeApplication attribute;
        attribute.stableId = 1;
        attribute.canonicalName = 0;
        attribute.targetFunction = 0;
        attribute.processors = {{.stableId = 2,
                                 .canonicalTypeName = 1,
                                 .hookName = 1,
                                 .hookMode = 2,
                                 .phase = 5,
                                 .processorType = 2,
                                 .hookFunction = 1,
                                 .valueType = 1}};
        result.contract.attributes = {attribute};
        return result;
    }
} // namespace

int main()
{
    bool ok = true;
    const auto source = module();
    const auto verification = bc::Verifier{}.verify(source);
    for (const auto& diagnostic : verification.diagnostics())
        std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
    ok &= expect(verification.succeeded(), "Behavior bytecode must verify");
    const auto decoded = bc::decode(bc::encode(source));
    ok &= expect(decoded.succeeded(), "Behavior metadata must round-trip");
    if (!ok)
        return 1;
    vm::Machine machine{decoded.module};
    for (int invocation = 0; invocation < 2; ++invocation)
    {
        const auto result = machine.invoke(0);
        if (!result.succeeded())
            std::cerr << result.error().code << ": " << result.error().message << '\n';
        ok &= expect(result.succeeded() && result.value().asSignedInteger() == 42,
                     "Around Proceed must execute the VM body exactly once per invocation");
    }

    const auto duplicate = module(true);
    vm::Machine duplicateMachine{duplicate};
    const auto calledTwice = duplicateMachine.invoke(0);
    ok &= expect(!calledTwice.succeeded() && calledTwice.error().code == "WVM1251",
                 "Malformed bytecode cannot invoke Proceed twice");

    vm::Machine instructionBound{decoded.module, {.instructionLimit = 3}};
    const auto limited = instructionBound.invoke(0);
    ok &= expect(!limited.succeeded() && limited.error().code == "WVM1008",
                 "Around/hook/body invocations must share one instruction budget");

    vm::Machine depthBound{decoded.module, {.callDepthLimit = 2}};
    const auto tooDeep = depthBound.invoke(0);
    ok &= expect(!tooDeep.succeeded() && tooDeep.error().code == "WVM1005",
                 "Around/hook/body frames must share one call-depth budget");

    auto invalid = module();
    invalid.contract.attributes.front().processors.front().processorType = 1;
    vm::Machine invalidProcessor{invalid};
    const auto badType = invalidProcessor.invoke(0);
    ok &= expect(!badType.succeeded() && badType.error().code == "WVM1250",
                 "Scalar processor metadata must fail without unsafe object construction");

    auto recursive = module();
    auto call = instruction(bc::Opcode::Call);
    call.result = 0;
    call.resultType = 1;
    call.callee = 0;
    auto returned = instruction(bc::Opcode::Return);
    returned.operands = {0};
    recursive.functions.front().blocks.front().instructions = {call, returned};
    vm::Machine recursiveMachine{recursive};
    const auto recursion = recursiveMachine.invoke(0);
    ok &= expect(!recursion.succeeded() && recursion.error().code == "WVM1005",
                 "Recursive Around dispatch must fail within VM limits, not overflow the host stack");

    auto exhausted = module();
    exhausted.strings.push_back("none");
    exhausted.types.push_back(bc::Type{.kind = 29, .arguments = {1}, .flags = 1});
    exhausted.constants.push_back(bc::Constant{.kind = bc::ConstantKind::SignedInteger, .bits = 1});
    exhausted.globals = {{.id = 0, .type = 1, .flags = 1}};
    auto loop = instruction(bc::Opcode::Jump);
    loop.targets = {{.block = 0}};
    exhausted.functions.front().blocks.front().instructions = {loop};
    auto global = instruction(bc::Opcode::GlobalPlace);
    global.result = 1;
    global.resultType = 5;
    global.global = 0;
    auto one = instruction(bc::Opcode::Constant);
    one.result = 2;
    one.resultType = 1;
    one.constant = 2;
    auto store = instruction(bc::Opcode::Store);
    store.operands = {1, 2};
    bc::Function finally;
    finally.id = 2;
    finally.returnType = 0;
    finally.parameters = {{.value = 0, .type = 3, .ownership = 1}};
    finally.blocks = {{.id = 0, .instructions = {global, one, store, instruction(bc::Opcode::Return)}}};
    exhausted.functions.push_back(finally);
    auto descriptor = exhausted.contract.attributes.front().processors.front();
    descriptor.stableId = 3;
    descriptor.hookMode = 3;
    descriptor.phase = 4;
    descriptor.hookFunction = 2;
    descriptor.valueType = 0;
    exhausted.contract.attributes.front().processors.push_back(descriptor);
    bc::Function read;
    read.id = 3;
    read.returnType = 1;
    global.result = 0;
    auto load = instruction(bc::Opcode::Load);
    load.result = 1;
    load.resultType = 1;
    load.operands = {0};
    returned.operands = {1};
    read.blocks = {{.id = 0, .instructions = {global, load, returned}}};
    exhausted.functions.push_back(read);
    vm::Machine fuelBound{exhausted, {.instructionLimit = 10}};
    const auto exhaustedResult = fuelBound.invoke(0);
    const auto cleaned = fuelBound.invoke(3);
    if (exhaustedResult.error().code != "WVM1008")
        std::cerr << exhaustedResult.error().code << ": " << exhaustedResult.error().message << '\n';
    ok &= expect(!exhaustedResult.succeeded() && exhaustedResult.error().code == "WVM1008" && cleaned.succeeded() &&
                     cleaned.value().asSignedInteger() == 1,
                 "Instruction exhaustion must retain bounded fuel for exactly-once Finally cleanup");
    // Bypass source's no-escape rule: a stale copied capability must not become
    // usable when a later invocation reuses the same internal dispatch slot.
    auto stale = module();
    stale.types[4].cleanup = 2;
    stale.types.push_back(bc::Type{.kind = 29, .arguments = {4}, .flags = 1});
    stale.globals = {{.id = 0, .type = 4, .flags = 1}};
    auto savedPlace = instruction(bc::Opcode::GlobalPlace);
    savedPlace.result = 2;
    savedPlace.resultType = 5;
    savedPlace.global = 0;
    auto save = instruction(bc::Opcode::Store);
    save.operands = {2, 4};
    auto copy = instruction(bc::Opcode::Retain);
    copy.result = 4;
    copy.resultType = 4;
    copy.operands = {1};
    copy.resultOwnership = 2;
    auto& savingHook = stale.functions[1].blocks.front().instructions;
    savingHook.front().result = 3;
    savingHook.back().operands = {3};
    savingHook.insert(savingHook.begin(), {savedPlace, copy, save});
    bc::Function expiredHook = stale.functions[1];
    expiredHook.id = 2;
    auto saved = instruction(bc::Opcode::Load);
    saved.result = 3;
    saved.resultType = 4;
    saved.operands = {2};
    auto oldCall = instruction(bc::Opcode::IndirectCall);
    oldCall.result = 4;
    oldCall.resultType = 1;
    oldCall.operands = {3};
    oldCall.signatureTypes = {4};
    returned.operands = {4};
    expiredHook.blocks.front().instructions = {savedPlace, saved, oldCall, returned};
    stale.functions.push_back(expiredHook);
    auto secondBody = stale.functions.front();
    secondBody.id = 3;
    stale.functions.push_back(secondBody);
    auto secondAttribute = stale.contract.attributes.front();
    secondAttribute.stableId = 3;
    secondAttribute.targetFunction = 3;
    secondAttribute.processors.front().hookFunction = 2;
    stale.contract.attributes.push_back(secondAttribute);
    vm::Machine staleMachine{stale};
    const auto firstStored = staleMachine.invoke(0);
    if (!firstStored.succeeded())
        std::cerr << firstStored.error().code << ": " << firstStored.error().message << '\n';
    ok &= expect(firstStored.succeeded(), "Store the first invocation capability in malformed bytecode");
    const auto expired = staleMachine.invoke(3);
    ok &= expect(!expired.succeeded() && expired.error().code == "WVM1251" &&
                     expired.error().message.find("not active") != std::string::npos,
                 "An old capability cannot acquire a reused invocation slot");
    ok &= expect(staleMachine.invoke(0).succeeded(), "A rejected stale capability must not poison later calls");
    return ok ? 0 : 1;
}
