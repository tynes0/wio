# Ownership and cleanup

Wio's native and VM backends share the same ownership contract. The backend may
represent a value differently, but cannot turn a value copy into an alias, lose
an object retain or release a native resource twice.

## Value, handle and borrow

Components and container values have value semantics according to their type.
An object handle owns a share of managed identity. `ref` and `view` borrow a
place without becoming owners. A component containing an object handle copies
the component storage while retaining that same object identity. "Deep copy"
is therefore not a useful blanket description for every Wio assignment.

## Scope cleanup

Cleanup runs when a value leaves scope, including `return`, loop exits and Result
propagation. Construction failures clean up the parts already acquired.
Moving an owned value transfers its cleanup obligation; it does not add a second
release. Copy/move decisions in WIR must preserve the source-language behavior.

## Native resources

An owned file/socket/process/foreign resource needs one release authority.
Borrowing a native pointer does not transfer that authority. Explicit `Close`
can be fallible and may be called before wrapper destruction; distinguish
"wrapper alive" from "resource open". Do not manually destroy a borrowed native
resource merely because the Wio wrapper goes out of scope.

## Collections and spans

A span/view needs its backing storage to remain valid. Resizing or replacing
that storage may invalidate borrowed addresses. A pool handle needs a valid
owner and generation; reusing a returned slot must not make an old handle valid.
Use the actual buffer/pool API rather than pointer arithmetic to bypass checks.

## Cycles and threads

Intrusive reference counting is not cycle collection. Break ownership cycles
deliberately. Thread transfer must also respect synchronization and ownership;
an atomic reference count is not an automatic lock for object fields.
Read [concurrency](concurrency.md) before sharing mutable data.

## Remaining v1 qualification *

The complete lifetime/initialization matrix, exactly-once cleanup under all
supported native exceptions/cancellation paths and cross-SDK coverage remain
acceptance work. These are conformance obligations, not permission for a
backend-specific ownership mode.
