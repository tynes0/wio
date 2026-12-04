# Async and coroutines

`async fn` separates a task handle from its eventual value. Calling it yields
`coroutine<T>` (also exposed as `Task<T>`); inside the function `return` returns
T. A task is not a T temporarily containing zero or null while work is pending.

```wio
use std::async as tasks;

async fn ReadScore() -> i32 {
    await tasks::Sleep(2u64);
    return 42;
}

async fn Entry() -> i32 {
    let work = ReadScore();
    let score = await work;
    return score == 42 ? 0 : 1;
}
```

## Start, suspend and complete

An async call starts eagerly on the calling thread until its first suspension.
`await` consumes the completion contract without blocking a worker just to wait.
Code after suspension may resume on another executor thread. Copying the task
handle shares completion state; it does not restart work. Multiple awaiters can
observe the same result according to its value/ownership contract.

Pending, ready, failed and cancelled are distinct states. Polling does not wait.
An explicit blocking operation such as Block/BlockOn is a synchronous boundary
and can block the caller. Async Entry bridges that boundary at process entry.
Do not block the main executor while waiting for work that needs it to progress.

## Task member operations

`Start()` returns another handle to the same task; `Detach()` starts it without
returning a handle. Neither restarts completed work. `IsReady()` means terminal
completion, including failure or cancellation. `IsCancelled()` distinguishes
cancellation; `IsFaulted()` reports a non-cancellation failure.

`WaitFor(milliseconds)` is a synchronous, main-executor-pumping wait. It returns
whether the task completed, not whether it succeeded, and does not cancel on
timeout. `Poll()` never blocks: its status is pending/ready/failed/cancelled,
with an optional value and failure text where applicable. Repeated `Poll()` and
`Block()` do not consume the stored result: value payloads are snapshots and
object handles preserve identity.

`Within(milliseconds)` returns a new task. A timeout cancels the source and
returns `None<T>` (or `false` for void); completion returns `Some<T>` (or `true`
for void). The current void completion form reports completion, not success;
use `Poll()`/`Block()` when the failure outcome matters. A value-task failure
propagates through the derived task. `CancelAfter(milliseconds)` returns a
timer task that cancels an unfinished source when its delay expires; a zero
delay is immediate. Late cancellation cannot erase a published result.

These are current APIs, not the future Result-first/duration migration.

## Structured ownership

`async scope` owns spawned children; normal scope exit joins required children,
and abandoned/failing paths cancel and clean up according to scope policy.
`spawn worker` selects CPU/continuation work; `spawn blocking` selects the bounded
blocking executor. Deliberately detached work escapes that ownership and needs
a clear shutdown policy. Raw borrowed captures cannot be made safe by detaching.

## Main thread and cancellation

`await main` resumes the same coroutine on the bound main executor. An application
runner pumps it at lifecycle/update boundaries; a custom host must bind and drain
it itself. Cancellation is cooperative: it can wake supported waits but does
not forcibly kill a native syscall or arbitrary C++ callback. Cancellation after
completion does not erase an already published result.

## Durations and standardization *

Current sleep/deadline helpers include unsigned millisecond APIs. A canonical
duration value and contextual numeric literal sugar are planned; conversion
units/rounding still need a frozen contract. Current timeout helpers may return
Option or readiness snapshots. Result-first migration must preserve pending as
a normal state rather than inventing a failure for "not ready".
