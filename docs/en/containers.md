# Arrays and containers

Choose a container by its access and ownership contract, not only its method
names. A dynamic array, fixed array, ordered tree, hash dictionary, queue and
span solve different problems. Inspect the current std signatures for failures.

```wio
fn Entry() -> i32 {
    let values: i32[] = [2, 4, 6];
    let fixed: [i32; 3] = [2, 4, 6];
    return values[1] == fixed[1] ? 0 : 1;
}
```

## Dynamic and fixed arrays

`T[]` has a runtime length. `[T; N]` includes N in the type. In inferred-extent
declarations the compiler obtains N from a valid initializer; ordinary fixed
arrays do not require manually repeating an already inferable count in every
supported declaration context. A ragged nested array does not become a uniform
fixed matrix by wishful inference.

Empty array inference remains a v1 review item `*`: distinguish an explicit
element type, contextual expected type, a zero-length fixed array and an
untyped `[]` with no element evidence. Do not invent an element type when none
can be inferred. Indexing requires a valid index; out-of-range access is not
unchecked pointer arithmetic.

## Dictionaries, sets and queues

Hash and ordered containers differ in traversal/order guarantees and lookup
strategy. Never use unordered traversal as a stable serialization order.
A queue represents FIFO operations; check empty/dequeue behavior. A tuple groups
heterogeneous positions rather than a resizable sequence of one element type.

## Spans and buffers

A span views a bounded region without becoming an owner of independent contents.
The backing storage and mutation rules remain relevant. Byte buffers support
binary data and cursor/capacity operations; pools add reuse with owner/generation
checks. The std reference shows which operations mutate a receiver and which
return a copy.

## Checked retrieval *

V1 checked access converges on Result-first errors. Today's `Get`, `At`, `First`,
`TryGet` or Option-returning variants are not assumed to have identical contracts.
Until cleanup lands, read the exact declaration. A container reference is not
permission to use a stale index after mutation or retain a view beyond storage lifetime.
