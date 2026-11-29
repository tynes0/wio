# Objects and lifecycle

An object has identity and managed lifetime. Wio uses intrusive reference
counting: a handle keeps the object alive; copying a handle shares the same
object. This is different from copying a component's value storage.

```wio
object Counter {
    private value: i32;

    OnConstruct(value: i32) {
        self.value = value;
    }

    public fn Increment() {
        self.value += 1;
    }

    public fn Read() -> i32 {
        return self.value;
    }
}

fn Entry() -> i32 {
    let first = Counter(4);
    let second = first;
    second.Increment();
    return first.Read() == 5 ? 0 : 1;
}
```

## Visibility and self

Write visibility explicitly in examples and library APIs. Object members are
private by default; a public method is the intended access boundary. `self` is
the active receiver. A local `let` handle cannot be reassigned, but can still
refer to mutable object state through permitted methods.

## Lifetime

When the last owning handle is released, object destruction runs. Native
resources need exactly-once release, and explicit close/dispose can end resource
use before the wrapper object dies. A native engine can invalidate a foreign
resource while a Wio wrapper remains alive; wrapper identity is not proof that
the native peer is usable. Liveness guards belong in the binding contract.

## Cycles

Reference counting alone does not collect ownership cycles. Two objects that
own each other can keep both counts nonzero after external handles disappear.
Break the cycle with an appropriate non-owning relationship or explicit teardown;
do not assume a tracing garbage collector exists. A borrow is not a general
weak-reference facility and cannot outlive its referent.

## Inheritance and identity

Declared base/interface relationships control dynamic dispatch and `is`/`fit`.
The same object viewed through an interface retains identity. Creating a
similarly shaped component does not create a base-class relationship. See
[interfaces](interfaces.md) and [ownership](memory.md) for dispatch and cleanup.
