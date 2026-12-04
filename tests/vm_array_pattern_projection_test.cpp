#include "wio/bytecode/codec.h"
#include "wio/bytecode/verifier.h"
#include "wio/vm/machine.h"

#include <array>
#include <iostream>
#include <limits>
#include <utility>

namespace
{
    namespace bc = wio::bytecode;
    namespace vm = wio::vm;
    constexpr std::uint32_t I32 = 1;
    constexpr std::uint32_t USize = 2;
    constexpr std::uint32_t IntArray = 3;
    constexpr std::uint32_t Payload = 4;
    constexpr std::uint32_t PayloadArray = 5;
    constexpr std::uint32_t NestedArray = 6;
    constexpr std::uint32_t Object = 7;
    constexpr std::uint32_t ObjectArray = 8;

    bool expect(bool value, const char* message)
    {
        if (!value)
            std::cerr << message << '\n';
        return value;
    }

    bc::Module module()
    {
        bc::Module result;
        result.abiDescriptorVersion = 1;
        result.contract.callTableStableId = 1;
        result.constants = {bc::Constant{}};
        result.types = {
            bc::Type{.kind = 1},
            bc::Type{.kind = 5},
            bc::Type{.kind = 12},
            bc::Type{.kind = 31, .arguments = {I32}},
            bc::Type{.kind = 28, .nominalKind = 1, .fields = {{.type = I32}}},
            bc::Type{.kind = 31, .arguments = {Payload}},
            bc::Type{.kind = 31, .arguments = {IntArray}},
            bc::Type{.kind = 28, .nominalKind = 2, .fields = {{.type = I32}}},
            bc::Type{.kind = 31, .arguments = {Object}},
        };
        const auto add = [&](std::uint32_t arrayType, std::uint32_t elementType, std::uint32_t index,
                             bool dynamic = false)
        {
            bc::Function function;
            function.id = static_cast<std::uint32_t>(result.functions.size());
            function.returnType = elementType;
            function.parameters = {{.value = 0, .type = arrayType}};
            bc::Instruction project;
            project.opcode = dynamic ? bc::Opcode::ArrayGet : bc::Opcode::ArrayElement;
            project.constant = 0;
            project.result = 2;
            project.resultType = elementType;
            project.operands = {0};
            project.projectionIndex = index;
            if (dynamic)
            {
                function.parameters.push_back({.value = 1, .type = USize});
                project.operands.push_back(1);
            }

            bc::Instruction returned;
            returned.opcode = bc::Opcode::Return;
            returned.constant = 0;
            returned.operands = {2};
            function.blocks = {{.id = 0, .instructions = {project, returned}}};
            result.functions.push_back(std::move(function));
        };
        add(IntArray, I32, 0);
        add(IntArray, I32, 1);
        add(IntArray, I32, (std::numeric_limits<std::uint32_t>::max)());
        add(PayloadArray, Payload, 0);
        add(NestedArray, IntArray, 0);
        add(ObjectArray, Object, 0);
        add(IntArray, I32, 0, true);
        return result;
    }
}

int main()
{
    const auto decoded = bc::decode(bc::encode(module()));
    if (!decoded.succeeded() || !bc::Verifier{}.verify(decoded.module).succeeded())
        return 1;
    vm::Machine machine{decoded.module};
    bool ok = true;
    const std::array two{vm::Value::array({vm::Value::signedInteger(20), vm::Value::signedInteger(22)})};
    const auto first = machine.invoke(0, two);
    const auto second = machine.invoke(1, two);
    ok &= expect(first.succeeded() && first.value().asSignedInteger() == 20 &&
                     second.succeeded() && second.value().asSignedInteger() == 22,
                 "ArrayElement must use its immediate projection index, not an absent SSA operand");
    for (const auto& values : {vm::Value::array({}), vm::Value::array({vm::Value::signedInteger(7)})})
    {
        const std::array args{values};
        const auto invalid = machine.invoke(1, args);
        ok &= expect(!invalid.succeeded() && invalid.error().code == "WVM1054", "Projection bounds remain checked");
    }

    const auto large = machine.invoke(2, two);
    ok &= expect(!large.succeeded() && large.error().code == "WVM1054", "Large encoded indices must not wrap");
    const std::array dynamicArgs{two[0], vm::Value::unsignedInteger(1)};
    const auto dynamic = machine.invoke(6, dynamicArgs);
    ok &= expect(dynamic.succeeded() && dynamic.value().asSignedInteger() == 22, "ArrayGet keeps dynamic SSA indexing");

    const auto component = vm::Value::component(Payload, {vm::Value::signedInteger(9)});
    const std::array components{vm::Value::array({component})};
    const auto copied = machine.invoke(3, components);
    ok &= expect(copied.succeeded() && copied.value().field(0)->asSignedInteger() == 9 &&
                     copied.value().field(0) != component.field(0), "Component pattern bindings must copy storage");
    const auto inner = vm::Value::array({vm::Value::signedInteger(11)});
    const std::array nested{vm::Value::array({inner})};
    const auto nestedCopy = machine.invoke(4, nested);
    ok &= expect(nestedCopy.succeeded() && nestedCopy.value().element(0)->asSignedInteger() == 11 &&
                     nestedCopy.value().element(0) != inner.element(0), "Nested array bindings must be snapshots");
    const auto object = vm::Value::object(Object, {vm::Value::signedInteger(13)});
    const std::array objects{vm::Value::array({object})};
    const auto shared = machine.invoke(5, objects);
    ok &= expect(shared.succeeded() && shared.value().field(0) == object.field(0), "Object bindings retain identity");

    auto malformed = decoded.module;
    malformed.functions[0].blocks[0].instructions[0].operands = {0, 0};
    if (bc::Verifier{}.verify(malformed).succeeded())
    {
        vm::Machine invalid{malformed};
        const auto rejected = invalid.invoke(0, two);
        ok &= expect(!rejected.succeeded() && rejected.error().code == "WVM1054",
                     "An extra operand must not reinterpret a projection as ordinary indexing");
    }

    return ok ? 0 : 1;
}
