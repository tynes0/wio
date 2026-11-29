# Function values and capture semantics

A callable value has a signature such as `fn(i32) -> i32`. It is not necessarily
a raw C function pointer: a lambda may need captured state. Named functions,
lambdas, bound receivers and native callback adapters have different ownership
and ABI obligations even when their visible parameter types look similar.

## Typed and contextual lambdas

```wio
fn Map(value: i32, transform: fn(i32) -> i32) -> i32 {
    return transform(value);
}

fn Entry() -> i32 {
    let double: fn(i32) -> i32 = (value) => value * 2;
    let add = (left: i32, right: i32) -> i32 => left + right;
    return Map(20, double) + add(1, 1) == 42 ? 0 : 1;
}
```

The program exits 0. The annotation on double provides its lambda parameter's
type; add spells its parameters and result explicitly. Returning the wrong
result type is an error, not permission to create a differently typed callable.
The chosen overload/generic specialization is fixed by semantic analysis.

## What a capture copies

```wio
component Sample {
    public value: i32;
}

object Shared {
    public value: i32;

    OnConstruct(value: i32) {
        self.value = value;
    }

    public fn Reader() -> fn() -> i32 {
        return () => self.value;
    }
}

fn Entry() -> i32 {
    mut number = 10;
    mut sample = Sample();
    sample.value = 20;
    let shared = Shared(30);
    mut borrowed = 40;
    let reference = ref borrowed;

    let readNumber: fn() -> i32 = () => number;
    let readSample: fn() -> i32 = () => sample.value;
    let readShared: fn() -> i32 = () => shared.value;
    let readBorrow: fn() -> i32 = () => deref reference;
    let readSelf = Shared(50).Reader();

    number = 11;
    sample.value = 21;
    shared.value = 31;
    borrowed = 41;
    return readNumber() == 10 and readSample() == 20
        and readShared() == 31 and readBorrow() == 41
        and readSelf() == 50 ? 0 : 1;
}
```

This also exits 0. Capture takes place when each lambda is created:

| Captured value | Meaning |
| --- | --- |
| Primitive | Snapshot; later assignment to the outer variable is not observed |
| Component | Value snapshot; its storage is not an alias of the outer component |
| Object handle | Copied owning handle to the same object; field mutation is visible |
| ref/view | Copied non-owning borrow; the referent must remain alive |
| Object self | Retains that receiver, including a temporary object's returned lambda |

Retaining self does not independently extend the lifetime of unrelated borrowed
stack data. Copying a component with managed fields follows each field's own
copy contract; it does not recursively clone every object in its graph.

## Mutation and escape

Captured copies can be mutable inside the lambda, but assignment to a captured
primitive is not assignment to the outer binding. If shared mutation is intended,
choose explicit object identity or a valid borrow rather than expecting an
implicit reference capture. An owning object cycle can also include a stored
lambda that captures that same object; intrusive RC does not collect the cycle.

Returning or storing a callable must preserve every captured lifetime. A
function-pointer-looking signature does not make an escaping stack borrow safe.
For work crossing a thread, ownership is not enough: thread-transfer and access
rules also apply. See [concurrency](concurrency.md).

## Native callbacks

Before passing a callable to foreign code, determine whether the native API
calls it synchronously, stores it, invokes it from another thread, or can invoke
it during unregistration. A retained callback needs retained code/context,
an explicit release/unregister path, and any required foreign-thread entry.
Userdata can carry a closure through a C API; guessing a C++ function address
cannot. Use the actual [native callback contract](native.md) and negotiated SDK
capability. Complete ergonomic kit coverage remains `*`.
