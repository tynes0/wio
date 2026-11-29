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

## Construction and access matrix

| Declaration | Meaning |
| --- | --- |
| OnConstruct(parameters) | Initialize this instance; arguments/defaults select an accessible constructor |
| OnDestruct() | Unit-returning cleanup with no parameters; not an ordinary manually repeated close call |
| public member | Accessible through the public receiver contract |
| protected member | Accessible to the declaring/derived implementation, not arbitrary callers |
| private member | Implementation detail of the declaring type |
| const member | Compile-time value, not a general static mutable field or static method |

Field defaults establish initial state before the constructor body uses self.
Default initialization does not invent arguments for a required constructor.
An inaccessible constructor remains inaccessible even if a public field could
be filled afterward. GenerateCtors/NoDefaultCtor control supported generated
constructors; neither is permission to bypass resource invariants.

```wio
object Base {
    protected score: i32 = 10;
    private secret: i32 = 2;

    public fn Secret() -> i32 {
        return self.secret;
    }
}

[From(Base)]
object Player {
    public fn Score() -> i32 {
        return self.score + super.Secret();
    }
}

fn Entry() -> i32 {
    let player = Player();
    return player.Score() == 12 ? 0 : 1;
}
```

The program exits 0. Accessing player.score/secret from Entry is not permitted.
super selects inherited implementation context; it is not a second independent
object. One object base and declared interfaces form the nominal relationship;
multiple object bases, component inheritance and inheritance from Final reject.
Final method restrictions also apply to overrides. Full construction-order and
failure-path conformance remains `*`; no C++ initializer-list syntax is implied.

## Deterministic destruction

Leaving an inner scope drops only that scope's owning handle. If an outer handle
still owns the object, OnDestruct has not run. After the final owning claim ends,
cleanup runs once; copying a component with its own lifecycle creates independent
component lifetimes instead. Destructors cannot take arguments, return a payload
or suspend. Keep cleanup non-throwing; use an explicit Result-returning Close for
recoverable release errors before the lifetime ends. Do not call a destructor
manually and later allow normal ownership cleanup to release the same resource.
