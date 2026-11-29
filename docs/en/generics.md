# Generics and specialization

Generic declarations describe a family of concrete types or functions. A type
parameter is not a runtime `any`; the compiler resolves its operations in a
concrete instantiation. Const-generic arguments participate in type identity.

```wio
component Slot<T> {
    public value: T;
}

fn Identity<T>(value: T) -> T {
    return value;
}

fn Entry() -> i32 {
    let item = Slot<i32>(Identity<i32>(42));
    return item.value == 42 ? 0 : 1;
}
```

## Inference and defaults

Argument types can infer generic parameters where the declaration supports it.
Explicit arguments disambiguate otherwise unresolved parameters. A default type
argument applies when an argument is omitted; it does not make all concrete
instantiations interchangeable. Array extents and other const parameters must
be valid compile-time values, not arbitrary runtime variables.

## Explicit specialization

`[Specialize(...)]` selects a concrete specialization. It is not C++ text pasted
into the backend, and an unrelated default body must not be silently emitted
instead. The selected specialization has its own members/layout when declared
that way. Existing tests cover an `ArgumentConverter<T>` primary and an i32
specialization. Use the concrete type's constructor and methods, not a guessed
static invocation surface.

## Constraints and traits

Constraints describe which operations/type relationships a generic requires.
User-defined trait specializations are distinct from compiler-owned facts such
as the width of i32. [Reflection and traits](reflection.md) explains their
roles. Do not emulate a constraint with a runtime type-name string comparison.

## Native templates and exports

A native generic component binds a supported concrete C++ template layout;
an open template is not a universal runtime ABI. Each exported/bridged concrete
instantiation needs compatible metadata and adapters. Unsupported shapes reject
explicitly. Complete generic SDK export coverage and compatibility qualification
remain `*`; generic Wio support does not imply every C++ template can cross a DLL.
