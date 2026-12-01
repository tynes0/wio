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
    constexpr std::uint32_t I32 = 2;
    constexpr std::uint32_t Array = 4;
    constexpr std::uint32_t Option = 5;

    bc::Module module()
    {
        bc::Module result;
        result.abiDescriptorVersion = 1;
        result.contract.callTableStableId = 1;
        result.strings = {"Get", "At"};
        result.constants = {bc::Constant{}};
        result.types = {bc::Type{.kind = 1},
                        bc::Type{.kind = 2},
                        bc::Type{.kind = 5},
                        bc::Type{.kind = 12},
                        bc::Type{.kind = 31, .arguments = {I32}},
                        bc::Type{.kind = 28,
                                 .arguments = {I32},
                                 .nominalKind = 2,
                                 .nominalValueModel = 3,
                                 .fields = {{.type = 1}, {.type = I32}}}};
        for (std::uint32_t index = 0; index < 3; ++index)
        {
            bc::Function function;
            function.id = index;
            function.returnType = index == 0 ? Option : I32;
            function.parameters = {{.value = 0, .type = Array}, {.value = 1, .type = 3}};
            bc::Instruction get;
            get.opcode = index == 2 ? bc::Opcode::ArrayGet : bc::Opcode::IntrinsicCall;
            get.result = 2;
            get.resultType = function.returnType;
            get.operands = {0, 1};
            get.constant = 0;
            get.intrinsicFamily = 1;
            get.selector = index == 1 ? 1 : 0;
            bc::Instruction returned;
            returned.opcode = bc::Opcode::Return;
            returned.constant = 0;
            returned.operands = {2};
            bc::Block block;
            block.id = 0;
            block.instructions = {get, returned};
            function.blocks.push_back(std::move(block));
            result.functions.push_back(std::move(function));
        }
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
    if (!decoded.succeeded() || !bc::Verifier{}.verify(decoded.module).succeeded())
        return 1;
    vm::Machine machine{decoded.module};
    bool ok = true;
    for (const std::uint64_t index : {std::uint64_t{0}, std::uint64_t{1}, std::numeric_limits<std::uint64_t>::max()})
    {
        const vm::Value arguments[] = {vm::Value::array({vm::Value::signedInteger(42)}),
                                       vm::Value::unsignedInteger(index)};
        const auto value = machine.invoke(0, arguments);
        ok &= expect(value.succeeded() && value.value().kind() == vm::Value::Kind::Object &&
                         value.value().aggregateType() == Option && value.value().fieldCount() == 2 &&
                         value.value().field(0)->kind() == vm::Value::Kind::Boolean &&
                         value.value().field(0)->asBoolean() == (index == 0) &&
                         value.value().field(1)->asSignedInteger() == (index == 0 ? 42 : 0),
                     "Get must produce concrete Some/None object storage, not a raw element or bounds failure");
        if (index != 0)
        {
            const auto at = machine.invoke(1, arguments);
            const auto strict = machine.invoke(2, arguments);
            ok &= expect(!at.succeeded() && at.error().code == "WVM1096", "At remains bounds checked");
            ok &= expect(!strict.succeeded() && strict.error().code == "WVM1054", "ArrayGet remains bounds checked");
        }
    }
    const vm::Value empty[] = {vm::Value::array({}), vm::Value::unsignedInteger(0)};
    const auto none = machine.invoke(0, empty);
    ok &= expect(none.succeeded() && !none.value().field(0)->asBoolean(), "Empty arrays must produce None");
    auto malformed = decoded.module;
    malformed.types[Option].fields.pop_back();
    vm::Machine invalid{malformed};
    const auto rejected = invalid.invoke(0, empty);
    ok &= expect(!rejected.succeeded() && rejected.error().code == "WVM1188",
                 "Malformed canonical Option metadata must fail explicitly");
    return ok ? 0 : 1;
}
