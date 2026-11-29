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

```wio
fn TwiceInteger<T>(value: T) -> T where T: std::traits::IsInteger {
    return value + value;
}
```

`where T: TraitA + TraitB` requires both predicates for T. A constraint row in
`[Apply(...)]` is conjunctive across fixed slots; multiple Apply rows are
alternatives. Defaults/deduction complete the candidate before constraint
checking. Rejected candidates do not participate in overload ranking. Unknown
or repeated generic parameter names reject. Generic arguments are invariant:
`Container<Derived>` is not `Container<Base>` merely because Derived has Base.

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

## Defaults, const parameters and packs

Fixed type parameters can have defaults such as `<T = i32, U = T>`. A default
may refer to an earlier parameter, not a later one. Explicit arguments bind
from the left, signature-driven deduction fills inferable slots, then defaults
fill the rest. After the first defaulted fixed parameter, subsequent fixed
parameters also need defaults. A trailing pack has no default.

```wio
component FixedBuffer<T, const N: usize = 4> {
    public values: [T; N];
}

fn Label<const Value: string = "unnamed">() -> string {
    return Value;
}

fn Count<Args...>(args: Args...) -> usize {
    return args.size;
}

type First<Ts...> = Ts[0usize];

component Values<Args...> {
    public pack data: Args...;
}
```

Integer, string and text const parameters take compatible compile-time values.
They participate in identity, substitution, defaults and specialization. Only
integers can be array extents. String/text const identity is invariant; runtime
text conversion does not merge instantiations. Native string/text const-template
transport is rejected until a portable ABI is specified.

A declaration has at most one trailing type pack. A function's value pack is
also trailing. `callee(args...)` expands it in trailing argument position.
Compile-time indexing, `.array`, `.size` and `ToStaticArray<T>()` have the
contracts in [built-in members](builtins.md). Stored pack fields allow supported
indexed writes; raw value packs are read-only, not arrays with `Push`.
Out-of-bounds constant indexing is a compile error. Pack functions do not accept
`when`/`else` guards. Richer compile-time pack transformations remain future work.

Use `[Apply(...)]` for supported constraints on the primary generic. Native and
exported pack functions use concrete `[Instantiate(...)]` rows for finite ABI
generation; an exported pack needs at least one row. Generic object methods are
supported; a generic interface does not imply generic interface-method support.

## Specialization ordering

An exact specialization outranks a partial one. A structurally more-specific
partial pattern wins; equally specific or incomparable matching patterns are
ambiguous, not source-order wins. The primary must already be visible in the
same merged scope. A specialization may define its own fields/constructors;
native component specialization does not invent a second incompatible C++
alias-template layout. Wio has no general static object/component method call
surface: use an instance or free function rather than guessing
`ArgumentConverter<T>::Convert(...)` from C++ syntax.

## Work through a specialization

The primary `ArgumentConverter<T>` owns its ordinary fields/constructor/methods.
Declare `[Specialize(i32)] object ArgumentConverter` in the same merged scope
after that primary to replace the i32 instantiation's implementation. Construct
`ArgumentConverter<i32>(value)` and call its instance method. The specialization
does not need to repeat a now-fixed T, and may have a different declared field
layout. Other concrete T values still use the primary. An undeclared primary,
duplicate exact specialization or incomparable partial matches is an error.

| Generic feature | Rule to check at the call site |
| --- | --- |
| Expected-type construction | Missing arguments must be deducible from an actual expected concrete type |
| Default type parameter | Applied after explicit arguments and supported deduction, in declaration order |
| Const parameter | Value is part of identity, not a runtime field silently stored in every instance |
| String/text const | Distinct kinds; runtime conversion cannot equate their identities |
| Type pack | One trailing pack; use compile-time size/index or trailing expansion |
| User trait | Explicit nominal assertion/implementation, not shape guessing |
| Apply rows | Each row is conjunctive; multiple candidate rows are alternatives |
| where A + B | Both predicates are required, not an overload preference |
| Native/export instantiation | Concrete ABI generation; not open-ended dynamic template execution |

See the worked [trait/reflection usage](reflection.md) and the source-aligned
meta/traits/tuple API entries for parameters and results. A generic diagnostic
should identify the concrete specialization and failed constraint; do not fix
it by casting an unrelated runtime value to the desired source name.
