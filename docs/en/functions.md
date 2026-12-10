# Functions and callables

Declare a function with `fn`, typed parameters and an optional return arrow.
Omitting the arrow means no returned payload, not an inferred arbitrary type.
Arguments and return expressions must satisfy their declared contracts.

Global/realm function signatures, method signatures and field types can refer
to nominal types declared later in the same merged import closure. The frontend
first records stable names, resolves type headers/aliases/defaults and callable
signatures, then checks layouts/contracts and bodies. This does not make local
variables visible before their declaration or remove the rule that explicit
generic specializations require an earlier primary declaration.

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

```wio
let add = (left: i32, right: i32) -> i32 => left + right;
let twice: fn(i32) -> i32 = (value) => value * 2;
```

An expected function type can supply lambda parameter types; otherwise write
them. Captures default to values at lambda creation: primitive/component
snapshots, shared object handles, and non-owning ref/view borrows. Capture copies
are mutable inside the lambda. A method lambda using self retains its object;
it does not retain arbitrary stack-backed borrows captured alongside it.

Lambda/function values carry their callable signature. A capture that owns an
object retains its identity; a borrowed capture cannot outlive its target.
Escaping callbacks need an explicit ownership/lifetime contract. Capturing a
stack reference and storing the callback in native code is not made safe by a
function-pointer cast. Unsupported capture/ABI combinations must reject explicitly.

Known local-borrow callbacks cannot be returned from their owner's function or
stored in global/outer lexical storage. The diagnostic names the local owner
and recommends an owning value capture or an in-scope invocation. Callback
aliases and conditional assignments do not hide a known borrowed capture.
Returning an owning capture is different from returning a ref capture:

```wio
fn MakeReader() -> fn() -> string {
    let value = "owned snapshot";
    return () => value;
}

fn Entry() -> i32 {
    return MakeReader()() == "owned snapshot" ? 0 : 1;
}
```

The escape check is intraprocedural, not a general borrow checker. Passing a
callback to arbitrary/native code does not prove that code won't retain it.
Caller-owned borrows still require the caller's storage to stay alive; hidden
heap/container aliases and complete lifetime inference remain `*`. See
[ownership](memory.md). No capture extends the lifetime of a borrowed local.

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

## Entry and return coverage

An executable uses one top-level `Entry` with a Wio body. Its return is `i32`
or omitted/void; its only optional parameter is `args: string[]`. Entry cannot
declare default parameters. An async Entry keeps that source return contract;
the executable boundary waits for completion. Library targets do not need Entry.
A non-void function must return a compatible value on every reachable path.

```wio
fn Entry(args: string[]) -> i32 {
    return args.Count() >= 0usize ? 0 : 1;
}
```

## Bound object methods

An instance method can be stored as a callable without supplying its receiver
again. The callable retains the object, preserves its identity and dispatch
slot, and can outlive the original local handle. Its declared callable type
selects an overload; generic-owner methods keep their concrete argument/result
types. Copies of the callable keep the same receiver alive until the last
owning callable is released.

```wio
object Counter {
    public value: i32;
    public fn Read() -> i32 { return self.value; }
}

fn Entry() -> i32 {
    let counter = Counter();
    counter.value = 42;
    let read: fn() -> i32 = counter.Read;
    return read() == 42 ? 0 : 1;
}
```

## Defaults and guards

Defaults are trailing in the fixed parameter list. Wio bodies, constructors and
native declarations support them; a trailing pack can follow the fixed prefix
but has no default. Defaults cannot introduce ambiguous overload arities.
Overload selection distinguishes exact primitive matches, compatible numeric
conversions and safe reference compatibility.

```wio
fn BoundedAdd(left: i32, right: i32 = 1) -> i32
    when (left < 100) else 100 {
    return left + right;
}
```

The guard runs before the body; failure returns the fallback. A non-void guarded
function needs a compatible `else` expression. A void function can return early
without one. Generic pack functions reject these guards.

Supported operator overloads are typed declarations, not textual rewrites.
They must satisfy result/mutation rules. Conversion operators, constructors and
ordinary methods have different roles; do not infer C++ implicit conversions.
