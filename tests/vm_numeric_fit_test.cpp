#include "wio/bytecode/codec.h"
#include "wio/bytecode/verifier.h"
#include "wio/vm/machine.h"
#include <fit.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <initializer_list>
#include <limits>
#include <span>
#include <type_traits>

namespace
{
    namespace bc = wio::bytecode;
    namespace vm = wio::vm;
    std::size_t checks = 0;

    bc::Module module()
    {
        bc::Module result;
        result.abiDescriptorVersion = 1;
        result.contract.callTableStableId = 1;
        result.constants = {bc::Constant{}};
        // Use semantic-enum ABI kinds as type indices for a compact raw-codec test.
        for (std::uint8_t kind = 0; kind <= 17; ++kind)
            result.types.push_back(bc::Type{.kind = kind == 0 ? std::uint8_t{1} : kind});
        for (std::uint32_t target = 3; target <= 16; ++target)
        {
            for (const std::uint32_t source : {6u, 11u, 14u})
            {
                bc::Function function;
                function.id = static_cast<std::uint32_t>(result.functions.size());
                function.returnType = target;
                function.parameters = {bc::Parameter{.value = 0, .type = source}};
                bc::Block block;
                block.id = 0;
                bc::Instruction convert;
                convert.opcode = bc::Opcode::Convert;
                convert.constant = 0;
                convert.result = 1;
                convert.resultType = target;
                convert.operands = {0};
                convert.conversionKind = 1; // NumericFit, not NumericWiden.
                bc::Instruction returned;
                returned.opcode = bc::Opcode::Return;
                returned.constant = 0;
                returned.operands = {1};
                block.instructions = {convert, returned};
                function.blocks.push_back(std::move(block));
                result.functions.push_back(std::move(function));
            }
        }
        return result;
    }

    template <typename Destination, typename Source>
    bool check(vm::Machine& machine, const std::uint32_t kind, const Source source, const Destination expected)
    {
        ++checks;
        std::uint32_t sourceIndex;
        vm::Value argument;
        if constexpr (std::is_floating_point_v<Source>)
        {
            sourceIndex = 2;
            argument = vm::Value::floating(source);
        }
        else if constexpr (std::is_signed_v<Source>)
        {
            sourceIndex = 0;
            argument = vm::Value::signedInteger(source);
        }
        else
        {
            sourceIndex = 1;
            argument = vm::Value::unsignedInteger(source);
        }
        const auto execution = machine.invoke((kind - 3) * 3 + sourceIndex, std::span{&argument, 1});
        const auto native = wio::FitNumeric<Destination>(source);
        bool ok = execution.succeeded() && native == expected;
        if (execution.succeeded())
        {
            if constexpr (std::is_floating_point_v<Destination>)
                ok &= execution.value().kind() == vm::Value::Kind::Float64 &&
                      execution.value().asFloat64() == static_cast<double>(expected) &&
                      std::signbit(execution.value().asFloat64()) == std::signbit(expected);
            else if constexpr (std::is_signed_v<Destination>)
                ok &= execution.value().kind() == vm::Value::Kind::SignedInteger &&
                      execution.value().asSignedInteger() == expected;
            else
                ok &= execution.value().kind() == vm::Value::Kind::UnsignedInteger &&
                      execution.value().asUnsignedInteger() == expected;
        }
        if (!ok)
            std::cerr << "fit failed: target=" << kind << ", source=" << source
                      << ", expected=" << static_cast<long double>(expected)
                      << ", native=" << static_cast<long double>(native)
                      << (execution.succeeded() ? "" : execution.error().code) << '\n';
        return ok;
    }

    template <typename Destination> bool integral(vm::Machine& machine, const std::uint32_t kind)
    {
        using Limits = std::numeric_limits<Destination>;
        bool ok = true;
        const auto signedCase = [&](const std::int64_t value)
        {
            if constexpr (std::is_signed_v<Destination>)
                ok &= check(machine, kind, value,
                            static_cast<Destination>(std::clamp(value, static_cast<std::int64_t>(Limits::lowest()),
                                                                static_cast<std::int64_t>(Limits::max()))));
            else
                ok &= check(
                    machine, kind, value,
                    static_cast<Destination>(
                        value < 0 ? 0 : std::min(static_cast<std::uint64_t>(value), std::uint64_t{Limits::max()})));
        };
        for (const std::int64_t value : std::initializer_list<std::int64_t>{
                 INT64_MIN, -4294967297LL, -2147483649LL, -65536LL,     -32769LL,     -129LL,
                 -128LL,    -1LL,          0LL,           1LL,          127LL,        128LL,
                 255LL,     256LL,         500LL,         32767LL,      32768LL,      65535LL,
                 65536LL,   2147483647LL,  2147483648LL,  4294967295LL, 4294967296LL, INT64_MAX})
            signedCase(value);
        for (const std::uint64_t value :
             std::initializer_list<std::uint64_t>{0ULL, 127ULL, 128ULL, 255ULL, 256ULL, 32767ULL, 32768ULL, 65535ULL,
                                                  65536ULL, 2147483647ULL, 2147483648ULL, 4294967295ULL, 4294967296ULL,
                                                  9223372036854775807ULL, 9223372036854775808ULL, UINT64_MAX})
            ok &= check(machine, kind, value,
                        static_cast<Destination>(std::min(value, static_cast<std::uint64_t>(Limits::max()))));
        const double lower = static_cast<double>(Limits::lowest());
        const double upperExclusive = std::ldexp(1.0, Limits::digits);
        for (const double value :
             {-1.0e300, lower, std::nextafter(lower, -INFINITY), std::nextafter(lower, INFINITY), -129.75, -3.75, -0.0,
              0.0, 3.75, 127.99, 255.99, std::nextafter(upperExclusive, -INFINITY), upperExclusive, 1.0e300})
        {
            const Destination expected = value <= lower            ? Limits::lowest()
                                         : value >= upperExclusive ? Limits::max()
                                                                   : static_cast<Destination>(value);
            ok &= check(machine, kind, value, expected);
        }
        return ok;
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
    bool ok = integral<std::int8_t>(machine, 3);
    ok &= integral<std::int16_t>(machine, 4);
    ok &= integral<std::int32_t>(machine, 5);
    ok &= integral<std::int64_t>(machine, 6);
    ok &= integral<std::int64_t>(machine, 7);
    ok &= integral<std::uint8_t>(machine, 8);
    ok &= integral<std::uint16_t>(machine, 9);
    ok &= integral<std::uint32_t>(machine, 10);
    ok &= integral<std::uint64_t>(machine, 11);
    ok &= integral<std::uint64_t>(machine, 12);
    ok &= integral<std::uint8_t>(machine, 15);
    ok &= integral<std::uint8_t>(machine, 16);
    ok &= check(machine, 13, 1.0e300, std::numeric_limits<float>::max());
    ok &= check(machine, 13, -1.0e300, std::numeric_limits<float>::lowest());
    ok &= check(machine, 13, -0.0, -0.0f);
    ok &= check(machine, 13, std::uint64_t{9223372586610589697ULL},
                static_cast<float>(std::uint64_t{9223372586610589697ULL}));
    ok &= check(machine, 14, UINT64_MAX, static_cast<double>(UINT64_MAX));
    const vm::Value nan = vm::Value::floating(std::numeric_limits<double>::quiet_NaN());
    const auto invalid = machine.invoke(2, std::span{&nan, 1});
    ok &= !invalid.succeeded() && invalid.error().code == "WVM1026";
    ok &= static_cast<unsigned char>(wio::FitNumeric<char>(500)) == 255;
    ok &= wio::FitNumeric<std::uint32_t>(static_cast<char>(255)) == 255;
    ok &= wio::FitNumeric<char>(-5) == 0;
    std::cout << checks << " finite native/VM fit checks\n";
    return ok ? 0 : 1;
}
