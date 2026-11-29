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
