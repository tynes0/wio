# Components and value semantics

A component is a nominal value type. It carries its fields inline rather than
an object identity. A local component can live in stack storage; a component
field lives inside its containing value/object. "Component" does not mean
every instance is always a separate stack allocation.

```wio
component Point {
    public x: f64;
    public y: f64;
}

fn Entry() -> i32 {
    let original = Point(2.0, 3.0);
    mut copy = original;
    copy.x = 9.0;
    return original.x == 2.0 ? 0 : 1;
}
```

## Copying a component

An owned value copy has independent component storage. Changing `copy.x` must
not mutate `original.x`. Nested component/container value storage follows its
value contract; an object field still contains a managed handle to the same
object, not an automatic deep clone of that object. A deliberate `ref` or `view`
is a borrow and can refer to the original storage.

## Construction and cleanup

Field defaults and constructors establish the component's initial state.
Required cleanup follows the value's lifetime, including early returns and
failed construction. A component carrying an owned native resource needs an
explicit ownership contract; trivial native POD and owning resources are not
interchangeable just because both have a small layout.

## Behavior through extensions

Use an [extension](extensions.md) to expose component operations as member-like
calls. A `view` operation reads the receiver; a `ref` operation can mutate it.
The extension does not add an object header, heap identity or virtual table to
the component. It lowers to an external callable with an explicit receiver.

Operator/lifecycle declarations are special member contracts; current std values
such as Version declare comparison operators inside a component. Do not infer
that arbitrary object-style member behavior or virtual identity is therefore
added to every component.

## Native components

`[Native, CppName(...)]` can bind a supported C++ POD-style layout. Size,
alignment, field types and concrete generic arguments must agree. A C++ reference
parameter can be exposed through a compatible native extension; the adapter
must preserve aliasing and lifetime. Consult [native integration](native.md)
before treating a C++ class with hidden invariants as a component.
