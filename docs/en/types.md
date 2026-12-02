# Types and nullability

Wio distinguishes the representation and lifetime of a value from the spelling
of a variable. Type checking happens before either backend generates executable
code. `any` is a runtime typed value, not an instruction to disable type safety.

## Primitive and compound types

| Family | Types and meaning |
| --- | --- |
| Signed integer | `i8`, `i16`, `i32`, `i64`, `isize` |
| Unsigned integer | `u8`, `u16`, `u32`, `u64`, `usize` |
| Floating point | `f32`, `f64`; width affects rounding |
| Textual | `char`, `string`, Unicode `text` |
| Logical and erased | `bool`, `any` |
| Binary and character forms | `bit`, `byte`, `uchar`; use `text`/`u32` APIs for Unicode scalar values, not a platform wide-character assumption |
| No payload and native identity | `void`, `opaque` |
| Aggregate | component, tuple, array, dictionary, enum, flagset |
| Managed identity | object and interface handles |
| Borrow | `ref T` and read-only `view T` |
| Callable | for example `fn(i32) -> i32` |
| Native boundary | explicitly declared opaque/native types |

Pointer-sized integers depend on the target architecture. Do not serialize a
`usize` by assuming it is always 64 bits. Use a fixed width in a wire format.

## Null is not a universal value

Objects/interfaces have a managed-handle model. A component is a value; `string`
and `text` have an empty value rather than a null object identity. A nullable
handle and an empty string are different conditions. An empty array is also not
the same as a missing object. References cannot be used as dangling placeholders.
Check the declared category before choosing a missing-value representation.

`Option<T>` is available when the user explicitly chooses optional data.
`Result<T>` represents success or a failure with an error; it is not a nullable
T. V1's automatic Result-first standard-operation migration is `*`.

## Explicit nullable types

Object/interface handles, opaque handles, function values and borrows are
non-null unless explicitly written nullable. `null` converts to `T?` or `any`,
not to an arbitrary non-null T. Non-null T promotes to T?; the reverse needs a
proven non-null path. Primitives, components, string/text and containers cannot
be made nullable by adding `?`.

```wio
mut service: Service? = null;
let callback: (fn(i32) -> i32)? = null;
let observer: (view Service)? = null;
let slots: Service?[] = [Service(), null];
```

This fragment assumes Service exists. `Service?[]` means an array of nullable
handles; `Service[]?` is invalid because the array itself is not nullable.
`ref Service?` borrows nullable storage; `(ref Service)?` is a nullable borrow
of non-null storage. These are not interchangeable.

A direct nullable variable narrows in a successful non-null branch and after a
null early-return guard. Short-circuit conditions can prove the right operand
safe. Compound guards combine guarantees on each reachable path. Assignment
invalidates narrowing; arbitrary calls invalidate mutable/global proofs, so
recheck them or use a stable local snapshot. Member access outside a proven path is
a compile error. `Option<Service?>` can distinguish an absent Option from an
Option containing null; neither is an error Result.

## Aliases and nominal identity

`type Name = ExistingType;` gives a readable alias. A separately declared
component/object is a distinct nominal type, even if its fields happen to have
the same layout. Matching C++ layout does not make two native declarations
interchangeable. Generic specializations retain their concrete type identity.

## Enums, flags and flagsets

An enum selects named cases; a flag is a marker type; a flagset combines named
bits. Inspect their declared underlying representation before crossing a native
boundary. Use [reflection](reflection.md) for case/value operations. Empty std
marker components migrate to flags only where that preserves their contract `*`;
unit payloads are not mechanically replaced with a flag.

```wio
[Type(u8)]
enum Direction {
    North,
    East,
    South,
    West
}

[Type(u32)]
flagset Permission {
    Read = 1,
    Write = 2,
    Execute = 4
}

flag Dirty;
```

Cases are scoped: use `Direction::North`, not an unqualified global `North`.
`direction.Value()` returns the declared underlying integer; `direction.IsValid()`
asks whether that representation names a declared case. Native code may return
an unknown representation: its number remains observable even when its reflected
name is empty. Numeric order, declaration index and bit position are different.

For checked construction from an integer, current reflection provides
`TryFromValue<T>` (Option) and `FromValue<T>` (strict failure). Do not use `fit`
instead of validating external enum data. Flagset operations appear in
[built-in members](builtins.md). Copy-producing operations such as `Clear` do
not update a variable unless their result is assigned. A `flag` is a nominal
marker, not an integer mask.

## Array and callable spelling

`T[]` is a dynamic array; `[T; N]` has a compile-time extent. A function value is
written `fn(T1, T2) -> R`; its signature is part of its type. An array of object
handles shares those objects, not full copied object graphs. Dictionary key and
value types both participate in identity. See [containers](containers.md) for
indexing, empty literals, tuple and span rules.
