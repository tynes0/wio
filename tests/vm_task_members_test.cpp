#include "wio/bytecode/codec.h"
#include "wio/bytecode/verifier.h"
#include "wio/vm/machine.h"

#include <array>
#include <iostream>
#include <limits>
#include <thread>

namespace
{
    namespace bc = wio::bytecode;
    namespace vm = wio::vm;
    enum Function : std::uint32_t
    {
        IsReady,
        IsCancelled,
        IsFaulted,
        Start,
        Cancel,
        Detach,
        WaitFor,
        Poll,
        Within,
        CancelAfter,
        WithinVoid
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
        output.strings = {"IsReady", "IsCancelled", "IsFaulted",   "Start",   "Cancel", "Detach", "WaitFor",
                          "Poll",    "Within",      "CancelAfter", "pending", "ready",  "failed", "cancelled"};
        output.constants = {bc::Constant{}};
        // void, bool, i32, u64, string, Task<i32>, Option<i32>, status, Poll<i32>, Task<Option<i32>>, Task<void>
        output.types = {bc::Type{.kind = 1},
                        bc::Type{.kind = 2},
                        bc::Type{.kind = 5},
                        bc::Type{.kind = 11},
                        bc::Type{.kind = 17},
                        bc::Type{.kind = 34, .arguments = {2}},
                        bc::Type{.kind = 28,
                                 .arguments = {2},
                                 .nominalKind = 2,
                                 .nominalValueModel = 3,
                                 .fields = {{.type = 1}, {.type = 2}}},
                        bc::Type{.kind = 28,
                                 .nominalKind = 4,
                                 .enumUnderlyingType = 2,
                                 .enumCases = {{.name = 10, .rawValue = 0},
                                               {.name = 11, .rawValue = 1},
                                               {.name = 12, .rawValue = 2},
                                               {.name = 13, .rawValue = 3}}},
                        bc::Type{.kind = 28, .nominalKind = 2, .fields = {{.type = 7}, {.type = 6}, {.type = 4}}},
                        bc::Type{.kind = 34, .arguments = {6}},
                        bc::Type{.kind = 34, .arguments = {0}},
                        bc::Type{.kind = 34, .arguments = {1}}};
        const std::array<std::uint32_t, 11> results{1, 1, 1, 5, 0, 0, 1, 8, 9, 10, 11};
        for (std::uint32_t index = 0; index < results.size(); ++index)
        {
            bc::Function function;
            function.id = index;
            function.returnType = results[index];
            function.parameters = {{.value = 0, .type = 5}};
            bc::Instruction call;
            call.opcode = bc::Opcode::IntrinsicCall;
            call.result = results[index] == 0 ? bc::InvalidIndex : 2;
            call.resultType = results[index];
            call.constant = 0;
            call.operands = {0};
            call.intrinsicFamily = 14;
            call.selector = index == WithinVoid ? Within : index;
            if (index == WaitFor || index == Within || index == CancelAfter || index == WithinVoid)
            {
                function.parameters.push_back({.value = 1, .type = 3});
                call.operands.push_back(1);
            }
            bc::Instruction returned;
            returned.opcode = bc::Opcode::Return;
            returned.constant = 0;
            if (results[index] != 0)
                returned.operands = {2};
            function.blocks = {{.id = 0, .instructions = {call, returned}}};
            output.functions.push_back(std::move(function));
        }
        return output;
    }
} // namespace

int main()
{
    const auto decoded = bc::decode(bc::encode(module()));
    if (!decoded.succeeded() || !bc::Verifier{}.verify(decoded.module).succeeded())
        return 1;
    vm::Machine machine{decoded.module};
    const auto invoke = [&](Function function, const vm::Value& task, std::uint64_t milliseconds = 0)
    {
        const std::array args{task, vm::Value::unsignedInteger(milliseconds)};
        return machine.invoke(
            function, std::span<const vm::Value>{args}.first(function == WaitFor || function == Within ||
                                                                     function == CancelAfter || function == WithinVoid
                                                                 ? 2
                                                                 : 1));
    };
    bool ok = true;
    const auto pending = machine.makeExternalTask();
    ok &= expect(!invoke(IsReady, pending).value().asBoolean(), "Pending is not ready");
    auto poll = invoke(Poll, pending);
    ok &= expect(poll.succeeded() && poll.value().field(0)->asSignedInteger() == 0 &&
                     !poll.value().field(1)->field(0)->asBoolean(),
                 "Poll pending has no value");
    ok &= expect(!invoke(WaitFor, pending).value().asBoolean(), "Zero wait does not block pending work");
    const auto within = invoke(Within, pending, 1);
    const auto timeout = machine.wait(within.value());
    ok &= expect(timeout.succeeded() && !timeout.value().field(0)->asBoolean(), "Within timeout returns None");
    ok &= expect(pending.taskState() == vm::AsyncTaskState::Cancelled, "Within cancels underlying pending task");

    const auto ready = machine.makeExternalTask();
    (void)machine.complete(ready, vm::Value::signedInteger(42));
    for (int repeat = 0; repeat < 2; ++repeat)
    {
        poll = invoke(Poll, ready);
        const auto completed = machine.wait(invoke(Within, ready).value());
        ok &= expect(poll.succeeded() && poll.value().field(0)->asSignedInteger() == 1 &&
                         poll.value().field(1)->field(1)->asSignedInteger() == 42 && completed.succeeded() &&
                         completed.value().field(1)->asSignedInteger() == 42,
                     "Poll/Within do not consume ready payloads");
    }
    ok &=
        expect(invoke(Start, ready).value() == ready && invoke(Detach, ready).succeeded(), "Start preserves identity");
    (void)invoke(Cancel, ready);
    ok &= expect(invoke(IsReady, ready).value().asBoolean() && !invoke(IsCancelled, ready).value().asBoolean(),
                 "Late cancel does not erase completion");
    ok &= expect(invoke(WaitFor, ready, std::numeric_limits<std::uint64_t>::max()).value().asBoolean(),
                 "Huge wait on ready task is bounded without signed overflow");

    const auto faulted = machine.makeExternalTask();
    (void)machine.fail(faulted, "TEST-FAULT", "original failure");
    poll = invoke(Poll, faulted);
    ok &= expect(invoke(IsReady, faulted).value().asBoolean() && invoke(IsFaulted, faulted).value().asBoolean() &&
                     poll.value().field(0)->asSignedInteger() == 2 &&
                     poll.value().field(2)->asString() == "original failure",
                 "Fault status retains failure text");
    const auto failedWithin = machine.wait(invoke(Within, faulted).value());
    ok &= expect(!failedWithin.succeeded() && failedWithin.error().code == "TEST-FAULT",
                 "Within retains failure identity");

    const auto cancelled = machine.makeExternalTask();
    (void)machine.cancel(cancelled);
    poll = invoke(Poll, cancelled);
    ok &= expect(invoke(IsReady, cancelled).value().asBoolean() && invoke(IsCancelled, cancelled).value().asBoolean() &&
                     !invoke(IsFaulted, cancelled).value().asBoolean() && poll.value().field(0)->asSignedInteger() == 3,
                 "Cancellation is a completed, distinguishable state");
    const auto completedVoid = machine.wait(invoke(WithinVoid, cancelled).value());
    ok &= expect(completedVoid.succeeded() && completedVoid.value().asBoolean(),
                 "Void Within preserves the existing completion-only native contract");

    const auto foreign = machine.makeExternalTask();
    std::thread producer{[&] { (void)machine.complete(foreign, vm::Value::signedInteger(17)); }};
    ok &= expect(invoke(WaitFor, foreign, 1000).value().asBoolean(), "WaitFor permits foreign completion");
    producer.join();
    const auto deadline = machine.makeExternalTask();
    ok &= expect(machine.wait(invoke(CancelAfter, deadline, 1).value()).succeeded() &&
                     deadline.taskState() == vm::AsyncTaskState::Cancelled,
                 "CancelAfter completes and cancels source");
    const auto notCancelled = machine.makeExternalTask();
    const auto timer = invoke(CancelAfter, notCancelled, 1000).value();
    (void)machine.cancel(timer);
    ok &= expect(notCancelled.taskState() == vm::AsyncTaskState::Pending, "Cancelling deadline removes its timer");
    (void)machine.cancel(notCancelled);
    auto malformed = decoded.module;
    malformed.types[6].fields.pop_back();
    vm::Machine invalid{malformed};
    const std::array args{ready};
    const auto rejected = invalid.invoke(Poll, args);
    ok &= expect(!rejected.succeeded() && rejected.error().code == "WVM1164", "Malformed Poll storage is rejected");
    return ok ? 0 : 1;
}
