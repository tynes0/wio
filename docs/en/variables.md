# Variables and initialization

`let` fixes a binding; `mut` permits assignment; `const` requires an initializer
that the compiler can evaluate as a constant. These are not interchangeable
performance hints. Binding immutability is also not deep immutability of a
managed object reached through the binding.

```wio
const Limit: i32 = 16;
let title = "counter";
mut count: i32 = 0;
count += 1;
mut message: string;
```

The typed declaration without an initializer uses the type's permitted default
initialization. It is not uninitialized C++ storage. A declaration with neither
a type nor a value cannot infer its type. A field's default initializer belongs
to construction; see [components](components.md) and [objects](objects.md).

## Inference and numeric literals

An initializer can supply the type. An expected type can also constrain a
literal, including array elements. Use explicit suffixes to choose an otherwise
ambiguous width, for example `let sequence = 3u64;`. Do not confuse an explicit
numeric conversion with literal inference: a general i64 value cannot silently
narrow to i8 just because the receiving binding is i8.

## Constants

Constant evaluation is bounded: the current implementation limits dependency/
expression depth to 128, visited nodes to 16,384 and folded text to 1 MiB.
A cycle or exhausted budget is a semantic error, not a generated-C++ surprise.

Constants support scalar values, enum/flagset values, `string` and Unicode `text`
within the compiler's bounded constant-expression rules:

```wio
const Product: string = "Wio " + "reference";
const Greeting: text = u"Merhaba 🌍";
```

A runtime function call, object allocation or ordinary mutable binding is not
automatically a constant expression. Use `let` for a runtime-computed value that
does not need reassignment. Dependency cycles and invalid constant expressions
are compilation errors, not lazy initialization.

## Lifetime and defaults

References need a valid target; default initialization does not create a safe
borrow of nonexistent storage. Object handles can be empty according to their
nullability contract; strings/components are not interchangeable with null.
Before accessing a nullable object, establish that it has a live value.
The remaining cross-feature initialization/lifetime conformance audit is `*`;
it must not silently replace a constructor or waive a borrow restriction.
