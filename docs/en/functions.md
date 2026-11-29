# Functions and callables

Declare a function with `fn`, typed parameters and an optional return arrow.
Omitting the arrow means no returned payload, not an inferred arbitrary type.
Arguments and return expressions must satisfy their declared contracts.

```wio
fn Twice(value: i32) -> i32 {
    return value * 2;
}

fn Apply(value: i32, transform: fn(i32) -> i32) -> i32 {
    return transform(value);
}

fn Entry() -> i32 {
    let answer = Apply(21, Twice);
    return answer == 42 ? 0 : 1;
}
```

## Overloads and defaults

Overloads are resolved from argument types, generic arguments and the expected
call contract. A parameter default supplies an omitted argument; it does not
authorize an ambiguous overload. The semantic analyzer fixes the chosen callable
and specialization before WIR reaches a backend. A backend must not independently
choose a different C++ overload based on emitted implementation details.

## Methods and extensions

Object methods have an object receiver. Component behavior is supplied by an
[extension](extensions.md), whose receiver is explicitly read-only or mutable.
`self` refers to the active receiver, not a global variable. Returning a borrowed
receiver requires a compatible lifetime; returning a component value requires
the value rather than silently leaking a reference.

## Lambda and capture

Lambda/function values carry their callable signature. A capture that owns an
object retains its identity; a borrowed capture cannot outlive its target.
Escaping callbacks need an explicit ownership/lifetime contract. Capturing a
stack reference and storing the callback in native code is not made safe by a
function-pointer cast. Unsupported capture/ABI combinations must reject explicitly.

## Native callbacks

A C-compatible callback ABI can differ from a managed callable value. Native
bridges need a thunk and, where the native API supports it, userdata for context.
Keep the callable alive for every possible callback, unregister before releasing
it, and respect foreign-thread entry rules. [Native integration](native.md) and
the [SDK](sdk.md) describe the two directions. Complete kit coverage remains `*`.

## Errors and async

`Function!(...)` and `Function?(...)` are checked-call modifiers, not overload
names. `async fn` produces asynchronous work; consuming its result is separate
from starting it. Read [errors](errors.md) and [async](async.md) rather than
assuming that every function call blocks or automatically unwraps its payload.
