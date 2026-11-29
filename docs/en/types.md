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
