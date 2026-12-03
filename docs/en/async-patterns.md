# Async scopes, cancellation and deadlines

Read the [async model](async.md) first. A task handle represents eventual
completion, not a partially initialized result. The recipes below distinguish
task ownership, executor selection, timeout observation and cancellation.
They use the current millisecond APIs; the distinct duration migration is `*`.

## Own concurrent children

```wio
use std::async as tasks;

async fn Part(value: i32, milliseconds: u64) -> i32 {
    await tasks::Sleep(milliseconds);
    return value;
}

async fn Total() -> i32 {
    mut result = 0;
    async scope with deadline(1000u64) {
        let left = spawn Part(20, 2u64);
        let right = spawn Part(22, 1u64);
        result = (await left) + (await right);
    }

    return result;
}

async fn Entry() -> i32 {
    return (await Total()) == 42 ? 0 : 1;
}
```

This exits 0. Both tasks are created before either result is consumed. Awaiting
left does not prevent right from progressing. The nearest async scope owns its
spawned children and closes that ownership boundary before leaving. A return
inside a scope cannot simply discard required cleanup. A scope deadline is a
policy for the scope, not a promise of hard real-time termination.

## Choose an executor, not a different owner

`spawn worker Compute()` and `spawn blocking ReadForeignData()` retain lexical
scope ownership while selecting where the work runs. Use worker work for
computation/continuations, blocking work for unavoidable blocking operations.
Plain async calls begin eagerly on their caller until suspension; async does
not mean "create a new OS thread for every call."

`await main` requires a bound, pumped main executor. An application runner
provides its pump; a custom host must do so explicitly. A callable dispatched
to a worker needs valid captures and thread-transfer contracts. Copying an
owning object handle does not synchronize its mutable fields.

## Observe state without inventing a value

| Observation | What the consumer may do |
| --- | --- |
| Pending | Continue other work or await; there is no T payload yet |
| Ready | Consume the published result through the supported API |
| Failed | Inspect/propagate the failure, not a default-constructed T |
| Cancelled | Handle cancellation as a terminal outcome |

Current task Poll returns a status snapshot with an optional value/failure;
it does not reserve that a later observation is unchanged. `WaitFor` returning
false means its observation period ended, not that the task was forcibly killed.
`.Block()`/BlockOn are explicit synchronous waits. Do not block the executor
that the task itself needs for progress.

## Recoverable cancellation with the current library

```wio
use std::async as tasks;

async fn Slow() -> i32 {
    await tasks::Sleep(1000u64);
    return 42;
}

fn Entry() -> i32 {
    let source = tasks::CancellationSource();
    source.Cancel();
    let outcome = tasks::TryWithCancellation<i32>(Slow(), source.Token()).Block();
    let cancelled = outcome.IsNone() and source.IsCancelled();
    tasks::ShutdownRuntime();
    return cancelled ? 0 : 1;
}
```

This exits 0 on the native and VM backends. The current Try helper deliberately
returns an Option outcome. `.Block()` is an explicit synchronous wait and does
not consume the stored result; value payloads are copied, object handles keep
their identity. The separate task member status/control surface still has VM
gaps `*` (KI-034); see the [issue register](../WIO_KNOWN_ISSUES.md).
This is documentation of today's API, not the final Result-first name/signature.
Cancelling a token before the operation does not mean the argument `Slow()`
was never evaluated: arguments are evaluated before the helper receives them.
Do not place an irreversible side effect before a cancellation checkpoint and
expect cancellation to undo it.

## Timeouts, cleanup and detachment

Cancellation is cooperative. Supported waits can wake, but arbitrary native
syscalls/callbacks may need their own cancellation mechanism. Completion racing
with a cancellation request needs a defined terminal state; a late request
does not erase an already published value. Cleanup and exactly-once release
still apply to failed, cancelled and early-return paths.

`detach` deliberately removes lexical joining. It is not a performance synonym
for spawn: detached work needs process/application shutdown ownership and must
not capture expiring stack borrows. Select/race helpers choose a completion;
do not assume they cancel every loser unless that API explicitly says so.
Final Result-first APIs, duration units and complete cross-backend/host
qualification remain `*`; see the current [std signatures](stdlib.md).
