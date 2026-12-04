# Write attribute processors and compositions

An attribute can be metadata, a composition of existing contracts, or a checked
behavioral processor. Choose the smallest contract that does the job. All
attachments below use brackets; `using cpp::header(...)` remains a separate
scoped import mechanism. See [attribute rules](attributes.md) for every policy.

## Compose reusable metadata

```wio
use std::reflect as reflect;

attribute Entity(name: string, version: i32 = 1)
    for component retain runtime;

attribute Audited() for component retain runtime;

attribute Model(name: string) for component
    compose [Entity(name), Audited];

[Model("users")]
component User {
    public id: u64;
}

fn Entry() -> i32 {
    let attributes = reflect::TypeAttributes<User>();
    return attributes.Count() == 2usize ? 0 : 1;
}
```

Model expands to Entity("users", 1) and Audited. The default version participates
in effective metadata. Runtime retention makes the expanded records visible to
reflection; compile retention need not. Composition does not create a runtime
object named Model or bypass the targets of the attributes it includes.

Requires/RequiresAny, Conflicts, OnlyWith, Exclusive and Cardinality validate the
effective set after expansion. For example, requiring Export does not synthesize
an Export unless an explicit implication/composition supplies it. Repetition
and composition/order cycles still diagnose. Prefer composition over writing
another processor when existing contracts already express the behavior.

## Wrap a synchronous invocation

```wio
use std::attribute as attr;
use std::console as console;

mut trace: string = "";

[From(attr::AroundProcessor)]
object Wrapper {
    public fn Around(proceed: fn()) {
        trace += "around>";
        proceed();
        trace += "exit";
    }
}

[From(attr::PreProcessor)]
object Before {
    public fn Before() {
        trace += "pre>";
    }
}

[From(attr::PostProcessor)]
object After {
    public fn After() {
        trace += "post>";
    }
}

[attribute::Processor(Wrapper), attribute::Processor(Before), attribute::Processor(After)]
attribute Traced() for fn;

[Traced]
fn Work() {
    trace += "body>";
}

fn Entry() -> i32 {
    Work();
    console::PrintLine!(trace);
    return trace == "around>pre>body>post>exit" ? 0 : 1;
}
```

Expected output on both backends is `around>pre>body>post>exit`, exit 0.
The VM invocation defect KI-030 is corrected in 0.20.22; the
[issue register](../WIO_KNOWN_ISSUES.md) records its retained reproducer and scope.

Around encloses the pipeline and can invoke its supported
proceed capability at most once. Skipping proceed intentionally replaces/skips
the body. It cannot store or return proceed, capture it into an escaping callable,
or invoke it twice. A result-bearing Around must return the target's supported
result type. Async Around is rejected; pre/post/finally run inside supported
async invocation lifetimes rather than forcing the caller to wait.

Skipping Around's proceed also skips its enclosed Pre/Post/Finally pipeline.
A false Pre guard returns before the body and skips Post/Finally in the current
0.20 contract. Processor objects still destruct in reverse construction order;
unconsumed owning parameters are released afterward.

Post observes successful completion; Finally covers supported completion paths
once, including failure. Resolved entry phases execute forward and exit phases
unwind backward. Use Before/After policies for dependencies; do not infer order
from an unordered metadata collection. A bool pre guard is legal only for a
compatible unit-returning target; it cannot invent a missing i32 result.

## Derive a checked member

```wio
use std::attribute as attr;

interface Named {
    fn Name() -> string;
}

[From(attr::DeriveProcessor<Named>)]
object Description {
    [std::attribute::DeriveMember("Describe")]
    public fn Build(receiver: view Named, prefix: string) -> string {
        return prefix + receiver.Name();
    }
}

[attribute::Processor(Description)]
attribute Described() for object;

[From(Named), Described]
object User {
    public name: string;

    OnConstruct(name: string) {
        self.name = name;
    }

    public fn Name() -> string {
        return self.name;
    }
}

fn Entry() -> i32 {
    return User("Ada").Describe("user:") == "user:Ada" ? 0 : 1;
}
```

The hidden first parameter is the target receiver; the exposed method takes
only prefix. Expected exit is 0. The target must satisfy Named and the processor
must meet its construction/signature constraints. This generates a checked
method, not fields, constructors, arbitrary AST edits or I/O during compilation.
Conflicting member names/signatures cannot silently replace user code.

## Compile-time validation

An object implementing `attr::Validator<T>` supplies `Validate() -> bool` and
optionally `Diagnostic() -> string`, bound with attribute::Processor. Validation
must fold at compile time; reading a runtime global or native OS input is not
a valid validator. A false result rejects the declaration with the provided
diagnostic instead of installing a runtime branch in every call. Typed targets
must satisfy the validator's target contract. Keep validation side-effect-free.

## Native liveness guards

For a native engine wrapper, implement an IsAlive interface and a PreProcessor
whose Before(receiver: view Alive) returns bool. Attach it to compatible unit
methods, as shown in [the liveness example](attributes.md). Check the native
peer's actual validity, not just Wio handle non-nullness. The native peer may
have been destroyed while the managed wrapper remains owned. This guard does
not solve concurrent destruction; that needs synchronization/ownership too.
