#include "wio/bytecode/codec.h"
#include "wio/bytecode/verifier.h"
#include "wio/vm/machine.h"

#include <iostream>
#include <limits>
#include <utility>

namespace
{
    namespace bc = wio::bytecode;
    namespace vm = wio::vm;

    bc::Instruction intrinsic(std::uint32_t result, std::uint32_t type, std::uint32_t selector,
                              std::vector<std::uint32_t> operands, std::uint32_t index = 0)
    {
        bc::Instruction value;
        value.opcode = bc::Opcode::IntrinsicCall;
        value.result = result;
        value.resultType = type;
        value.selector = selector;
        value.operands = std::move(operands);
        value.intrinsicFamily = 13;
        value.projectionIndex = index;
        return value;
    }

    bc::Module module()
    {
        bc::Module value;
        value.abiDescriptorVersion = 1;
        value.contract.callTableStableId = 1;
        value.strings = {"Array", "Size", "Args[0]", "Args[1]"};
        value.constants = {bc::Constant{}};
        value.types = {bc::Type{.kind = 1},
                       bc::Type{.kind = 5},
                       bc::Type{.kind = 17},
                       bc::Type{.kind = 27, .arguments = {1, 2}},
                       bc::Type{.kind = 12},
                       bc::Type{.kind = 29, .arguments = {3}, .flags = 1},
                       bc::Type{.kind = 29, .arguments = {1}, .flags = 1},
                       bc::Type{.kind = 29, .arguments = {1}},
                       bc::Type{.kind = 27},
                       bc::Type{.kind = 27, .arguments = {1}},
                       bc::Type{.kind = 31, .arguments = {1}},
                       bc::Type{.kind = 27, .arguments = {10}},
                       bc::Type{.kind = 27, .arguments = {9}}};
        const auto add = [&](std::uint32_t resultType, std::vector<std::pair<std::uint32_t, std::uint32_t>> parameters,
                             std::vector<bc::Instruction> instructions, std::uint32_t returned)
        {
            instructions.push_back({.opcode = bc::Opcode::Return, .operands = {returned}});
            for (auto& instruction : instructions)
                instruction.constant = 0;
            bc::Function function;
            function.id = static_cast<std::uint32_t>(value.functions.size());
            function.returnType = resultType;
            for (const auto& [id, type] : parameters)
                function.parameters.push_back({.value = id, .type = type});
            function.blocks.push_back({.id = 0, .instructions = std::move(instructions)});
            value.functions.push_back(std::move(function));
        };
        add(3, {{0, 1}, {1, 2}}, {intrinsic(2, 3, 0, {0, 1})}, 2);
        add(4, {{0, 3}}, {intrinsic(1, 4, 1, {0})}, 1);
        add(1, {{0, 3}}, {intrinsic(1, 1, 2, {0}, 0)}, 1);
        add(2, {{0, 3}}, {intrinsic(1, 2, 3, {0}, 1)}, 1);
        add(1, {{0, 3}}, {intrinsic(1, 1, 2, {0}, std::numeric_limits<std::uint32_t>::max())}, 1);
        auto copied = intrinsic(1, 3, 0, {0});
        copied.targetType = 3;
        add(3, {{0, 3}}, {copied}, 1);
        add(3, {{0, 1}}, {intrinsic(1, 3, 0, {0})}, 1);
        add(8, {}, {intrinsic(0, 8, 0, {})}, 0);
        for (const auto borrowType : {6u, 7u})
        {
            add(1, {{0, 3}, {1, 1}},
                {{.opcode = bc::Opcode::LocalPlace, .result = 2, .resultType = 5},
                 {.opcode = bc::Opcode::PlaceInit, .operands = {2, 0}},
                 intrinsic(3, borrowType, 2, {2}),
                 {.opcode = bc::Opcode::Store, .operands = {3, 1}},
                 {.opcode = bc::Opcode::Load, .result = 4, .resultType = 1, .operands = {3}}},
                4);
        }

        auto single = intrinsic(1, 9, 0, {0});
        single.targetType = 9;
        add(9, {{0, 1}}, {single}, 1);
        add(9, {{0, 9}}, {single}, 1);
        auto nestedArray = intrinsic(1, 11, 0, {0});
        nestedArray.targetType = 11;
        add(11, {{0, 10}}, {nestedArray}, 1);
        auto nestedPack = intrinsic(1, 12, 0, {0});
        nestedPack.targetType = 12;
        add(12, {{0, 9}}, {nestedPack}, 1);
        add(9, {{0, 3}}, {single}, 1);
        return value;
    }

    bool expect(bool condition, const char* message)
    {
        if (!condition)
            std::cerr << message << '\n';
        return condition;
    }

} // namespace

int main()
{
    const auto decoded = bc::decode(bc::encode(module()));
    if (!decoded.succeeded() || !bc::Verifier{}.verify(decoded.module).succeeded())
        return 1;
    vm::Machine machine{decoded.module};
    const vm::Value values[] = {vm::Value::signedInteger(42), vm::Value::string("Wio")};
    const auto constructed = machine.invoke(0, values);
    bool ok = expect(constructed.succeeded() && constructed.value().kind() == vm::Value::Kind::Array &&
                         constructed.value().elementCount() == 2,
                     "Heterogeneous pack construction failed");
    if (!ok)
        return 1;
    const vm::Value arguments[] = {constructed.value()};
    const auto size = machine.invoke(1, arguments);
    const auto first = machine.invoke(2, arguments);
    const auto second = machine.invoke(3, arguments);
    ok &= expect(size.succeeded() && size.value().asUnsignedInteger() == 2, "Pack size failed");
    ok &= expect(first.succeeded() && first.value().asSignedInteger() == 42, "First pack element failed");
    ok &= expect(second.succeeded() && second.value().asString() == "Wio", "Second pack element failed");
    const auto invalid = machine.invoke(4, arguments);
    ok &= expect(!invalid.succeeded() && invalid.error().code == "WVM1245", "Pack bounds were not rejected");
    const auto copied = machine.invoke(5, arguments);
    ok &= expect(copied.succeeded() && copied.value().elementCount() == 2 &&
                     copied.value().element(1)->asString() == "Wio",
                 "Pack storage copy failed");
    const auto malformed = machine.invoke(6, std::span{values, 1});
    ok &= expect(!malformed.succeeded() && malformed.error().code == "WVM1243", "Pack shape mismatch admitted");
    const auto empty = machine.invoke(7);
    ok &= expect(empty.succeeded() && empty.value().elementCount() == 0, "Empty raw pack storage failed");
    const vm::Value mutation[] = {constructed.value(), vm::Value::signedInteger(99)};
    const auto changed = machine.invoke(8, mutation);
    ok &= expect(changed.succeeded() && changed.value().asSignedInteger() == 99, "Pack element borrow write failed");
    const auto readonly = machine.invoke(9, mutation);
    ok &= expect(!readonly.succeeded() && readonly.error().code == "WVM1042", "Readonly pack borrow admitted a write");
    const auto singleton = machine.invoke(10, std::span{values, 1});
    ok &= expect(singleton.succeeded() && singleton.value().elementCount() == 1 &&
                     singleton.value().element(0)->asSignedInteger() == 42,
                 "Singleton scalar must be packed, not copied");
    if (!singleton.succeeded())
        return 1;
    const vm::Value singleArgument[] = {singleton.value()};
    const auto singleCopy = machine.invoke(11, singleArgument);
    ok &= expect(singleCopy.succeeded() && singleCopy.value().element(0)->asSignedInteger() == 42,
                 "Singleton pack copy must retain its shape");
    const vm::Value arrayArgument[] = {vm::Value::array({vm::Value::signedInteger(7), vm::Value::signedInteger(8)})};
    const auto arrayPack = machine.invoke(12, arrayArgument);
    ok &= expect(arrayPack.succeeded() && arrayPack.value().elementCount() == 1 &&
                     arrayPack.value().element(0)->elementCount() == 2,
                 "Array payload must not be flattened as pack storage");
    const auto nested = machine.invoke(13, singleArgument);
    ok &= expect(nested.succeeded() && nested.value().elementCount() == 1 &&
                     nested.value().element(0)->element(0)->asSignedInteger() == 42,
                 "Nested pack payload must not be mistaken for a same-shape copy");
    const auto wrongPayload = machine.invoke(14, arguments);
    ok &= expect(!wrongPayload.succeeded() && wrongPayload.error().code == "WVM1243",
                 "A mismatched pack cannot be wrapped as a scalar singleton payload");
    if (ok)
        std::cout << "VM pack storage: passed\n";
    return ok ? 0 : 1;
}
