# Threads and synchronization

Async and parallel execution are different. A coroutine can suspend without
running on a new thread; a worker job can execute simultaneously with its caller.
Choose synchronization for shared mutable state, not merely a task-shaped wrapper.

## Transfer safety

Primitive and structurally transfer-safe component values can cross supported
executor boundaries. A borrowed `ref`/`view`, raw opaque handle, nested callable
or unsynchronized object is not automatically transferable. Explicit Send/Sync
markers express a type author's contract; they do not insert locks or repair
unsafe native code.

## Synchronization primitives

The current `concurrency` module provides mutex/condition/atomic/thread and
channel/future/promise surfaces. Read the concrete operation's ownership and
timeout contract. Lock/unlock and notify/wait ordering are distinct operations.
A successful notification is not proof a condition is true; recheck the protected
state as required by the primitive. Do not destroy a mutex while another thread
can still access it.

## Bounded executors

CPU/continuation, blocking and portable I/O pools have different jobs and bounded
queue policies. Sending every blocking operation to the continuation pool can
starve async progress. Queue saturation, shutdown and cancelled acceptance need
their documented behavior. Environment configuration must be set before the
runtime initializes; changing it afterward is not a live pool resize API.

## GUI and foreign threads

UI/render APIs commonly require their owner thread. Use the main executor or a
dispatcher and drain it on the owner; an arbitrary thread callback cannot bypass
affinity rules. Native callbacks arriving on foreign threads require an approved
entry adapter, live context and exception boundary.

## Shutdown and v1 qualification *

Stop accepting work, complete/cancel owned tasks and drain required cleanup
before releasing native dependencies. A task retaining an object after a DLL is
unloaded is unsafe even if its reference count is nonzero. Full stress/race/
unload acceptance remains `*`; the language does not promise deterministic
interleaving of unsynchronized writes.

## A joined atomic counter

```wio
use std::concurrency as threads;

fn Entry() -> i32 {
    let total = threads::AtomicI64(0i64);
    let first = threads::Thread(() => {
        mut index = 0;
        while (index < 100) {
            total.Add(1i64);
            index += 1;
        }
    });
    let second = threads::Thread(() => {
        mut index = 0;
        while (index < 100) {
            total.Add(1i64);
            index += 1;
        }
    });
    first.Join();
    second.Join();
    return total.Load() == 200i64 ? 0 : 1;
}
```

Both closures retain the same thread-safe atomic object, not a copied primitive
counter. Join establishes that both workers finished before the final read.
Replacing the atomic with an ordinary object field does not preserve safety.
Use the current [std signatures](stdlib.md) for atomic return/compare-exchange
semantics rather than assuming a C++ memory-order argument exists.

## Channels, futures and shutdown

Channel<T> is nonblocking queue-style coordination; BlockingChannel<T> can wait
for data. Close ends acceptance, while already queued values can still be
drained under that type's contract. A successful receive and a drained closed
channel are distinct. Current TryReceive/Receive compatibility outcomes may
be Option; do not apply Result call modifiers to them before migration.

Promise<T> publishes one completion to its Future<T>. A second Complete is not
a second result. AwaitFor timeout does not imply the producer stopped; join or
cancel the producer according to its own contract. For mutex/condition code,
protect the predicate, wait in a predicate-rechecking loop, and release locks
before joining a worker that needs those locks. Notify is not stored application
state. Stop producers, close channels, join workers, then release shared native
dependencies. These rules apply even if an earlier operation failed.
