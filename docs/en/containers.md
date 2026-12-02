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

The current inferred placeholder is `[i32; _]` with a suitable array initializer;
`[i32;]` is rejected. This is array extent syntax, not the match fallback.
The target simplification removing a mandatory placeholder remains `*`; do not
claim a bare missing extent is already accepted in every context.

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

Empty and singleton tuples are valid. A positional member is available only
when its position exists: First/Last require one element; Second requires two.
The Replace variants have the same arity limits. Invalid positions are analysis
errors, not Option results. Count, Empty and Set also work on an empty tuple.

```wio
use std::tuple as tuples;

fn Entry() -> i32
{
    let empty = tuples::Make();
    let single = tuples::Make(7);
    single.ReplaceLast(9);
    return empty.Empty() and single.First() == 9 ? 0 : 1;
}
```

This applies to signatures indexed into a concrete generic owner pack, not just
Tuple. Applicable method slots retain their identities; required interface
contracts, invalid fields and invalid base types do not become optional.
Calling a method normally is distinct from binding `single.First` as a callable
value; the latter remains [KI-033](../WIO_KNOWN_ISSUES.md).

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

## Choose by ordering, mutation and failure

| Need | Surface and boundary |
| --- | --- |
| Homogeneous indexed data | T[] or [T; N]; do not retain stale indices/views after mutation |
| Keyed lookup without ordered traversal | Dict<K, V>; key/value types participate in identity |
| Sorted keyed traversal | Tree<K, V>; ordering requires a valid comparator/type contract |
| Uniqueness | Ordered/unordered sets; membership equality and iteration order are separate |
| FIFO work | Queue; inspect empty Peek/Dequeue outcomes |
| Heterogeneous fixed positions | Tuple; position types are concrete, not any |
| Bounded borrowed region | Span range plus valid backing storage |
| Binary output/reuse | Byte buffer/pool, not string formatting of every byte |

An empty dictionary literal needs an expected key/value type; heterogeneous
elements do not automatically invent a generic union container. Do not iterate
and structurally modify a collection unless its iterator contract permits it.
Sorting requires a consistent ordering; a comparator with contradictory answers
does not produce a meaningful stable order. StableSort preserves equivalent
element order; ordinary sort is not a stability promise.

Method signatures distinguish mutable receivers from returned copies. Clear/
Clone/Sorted/With-style names must be read with that signature; name similarity
is not enough. Missing lookup, an explicitly stored null, empty collection and
out-of-range access are different states. Current qualification boundaries and
remaining limitations are listed beside their APIs and in [known issues](../WIO_KNOWN_ISSUES.md).
