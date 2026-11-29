# Reflection and type traits

Reflection describes types and declarations. Traits express compile-time facts
or constraints. Neither should be confused with runtime string-based dispatch
or permission to ignore visibility and lifetime.

```wio
use std::reflect;

component Position {
    public x: f64;
    public y: f64;
}

fn Entry() -> i32 {
    let name = std::reflect::TypeName<Position>();
    let fields = std::reflect::FieldCount<Position>();
    return fields == 2usize ? 0 : 1;
}
```

## Type descriptors

The current reflect module exposes type name/kind, size/alignment, field and
method descriptions, bases, generic parameters/arguments and attribute data.
Field and method descriptors preserve their access information. A descriptor
that lists a private field is not an automatic writable reference to it.
Behavioral pipeline metadata describes selected processors/phases/hooks, not
an invitation to run an arbitrary compile-time processor at runtime.

## Enums and flagsets

Reflection exposes declared case names, indices, values and underlying integer
types. Use the actual conversion API when an enum's integer representation is
needed; an enum's declaration order and numeric value can differ. A flagset
contains bits and supports operations such as Has/With/Without/Toggle according
to its type. Unknown values and empty/combined flags need their declared rules,
not a guessed array index.

## User traits

The current model allows an empty generic interface as a user trait, an
implementation for a concrete type and `[Apply(...)]` on a constrained declaration.
Compiler-known integer/numeric/type-category traits additionally use compiler
facts. A user's trait assertion cannot redefine the size or representation of
a primitive. Check the `traits`, `meta` and `attribute` inventories for the
concrete declarations and parameter types.

## Exported metadata *

Stable cross-module descriptor identity, complete SDK accessors and all nested
generic/export/reflection combinations remain part of SDK/product closure.
Feature negotiation must reject unsupported metadata access rather than guessing
from product version or reusing a stale descriptor after module unload/reload.

## Inspect a descriptor without bypassing access

```wio
let info = std::reflect::Describe<Position>();
let fields = info.fields;
for (field in fields) {
    // field.name, field.typeName and field.access describe the declaration.
}
```

This fragment follows the Position declaration above. Describe returns a TypeInfo
with name/kind/size/alignment, generic parameter/argument names, fields, methods
and bases. These are descriptions, not mutable pointers into a particular
instance. Method signatures and behavioralPipeline records identify selected
hooks; runtime code does not re-run a compile-time validator merely by reading
them. TypeAttributes gives display strings; TypeAttributeInfo preserves typed
argument names, defaults, retention and composition origin. See the complete
[composition example](attribute-recipes.md).

For a user trait, declare an empty generic interface such as Serializable<T>,
declare a concrete object relationship `[From(Serializable<Profile>)]`, and put
`[Apply(Serializable<T>)]` on the consuming generic. This is a compile-time
constraint, not an extra runtime field. Compiler-known category queries remain
compiler facts. For host invocation, use [SDK descriptor operations](sdk-hosting.md)
instead of treating this source reflection data as a C++ vtable.
