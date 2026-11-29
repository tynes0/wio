# Operators and conversions

Arithmetic, comparison, assignment and logical operators are typed operations.
The selected overload and result type are fixed before backend emission. Choose
parentheses when a mixed expression would otherwise obscure intent.

```wio
mut count: i32 = 2;
count += 3;
let positive = count > 0;
let label = positive ? "positive" : "other";
let bounded = 500 fit i8;
```

## Numeric behavior

Ordinary integer arithmetic uses deterministic modular behavior at the declared
width. Division and remainder by zero raise a runtime error. Use checked or
saturating numeric APIs when wraparound is not the desired contract. Current
checked numeric helpers may return `Option`; their Result-first migration is `*`.

`f32` operations round at the f32 boundary. Widening that result to f64 must not
recover precision already lost. Native and VM comparisons must not hide a width
error with a tolerance. Numerical applications should choose an algorithm's own
error tolerance explicitly, separately from backend conformance.

## fit

`expression fit Type` is the implemented explicit conversion form. Numeric
narrowing uses the supported clamping/truncation contract, not unchecked memory
reinterpretation. For example `500 fit i8` yields 127. A textual number is parsed
through a string/convert API; `"42" fit i32` is not string parsing.

Object/interface conversions and `is` tests use dynamic identity. A conditional
binding such as `if (value is SomeInterface fit selected)` combines a test with
a value in the successful branch. It does not make arbitrary component layouts
interchangeable.

## fit and cast separation *

V1 separates conversion intents, but the complete `cast`/`fit` matrix still needs
to freeze. Numeric overflow, non-finite values, failed object casts, `any`,
nullable values and references must each have an explicit rule. `cast` is not
documented as an unchecked pointer escape hatch. Until that decision lands, use
the current `fit` form and checked std conversions rather than guessed syntax.

## Mutation and evaluation

Increment/decrement require mutable storage. Prefix and postfix forms have
different produced values even when they update the same place. Compound
assignment evaluates its target as a place; it must not duplicate an indexed
receiver's side effects. Logical conditions use `and`, `or` and `not`. See
[functions](functions.md) for operator overloads and [errors](errors.md) for
the distinct call modifiers `!` and `?`.

## Binding order and pipelines

Current groups from tighter to looser are: `fit`; access/call/index; prefix
(`ref`, `deref`, `await`, `spawn`, `detach`, `not`, `!`, `~`, increment/decrement);
multiplication/division/remainder; addition/subtraction; shifts; range;
relational; equality/`is`; bitwise `&`, then `^`, then `|`; logical and, then or;
pipeline; assignment. Assignment is right-associative. Parsing is not proof of
semantic support, including general `in` membership. Parenthesize mixed
conversions and conditional expressions instead of assuming C++ precedence.

`value |> F` and `F <| value` call `F(value)`. With existing arguments,
`value |> F(a, b)` inserts value first; `F(a, b) <| value` appends it last.
The value is evaluated once. `|>` associates left-to-right, `<|` right-to-left.
Overload and generic checking are ordinary call checking, not shell piping.
`condition ? yes : no` evaluates only the selected arm; it is distinct from
error-propagation call forms.
