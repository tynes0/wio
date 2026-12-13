# Attributes and processors

Attributes attach typed metadata or checked compile-time behavior to a
declaration. The canonical attachment is `[Attribute]`, either grouped or
stacked. Built-in aliases such as `[Native]` and `[native]`, or `CppName` and
`cpp::name`, refer to their documented contracts; user names do not become
case-insensitive.

The standard library, project templates and both binding generators use
bracket attachments. Put them above the declaration; keep scoped headers
as `using cpp::header(...);`. Existing projects can still parse `@Name` and
postfix `with`. For a scoped `use @CppHeader("engine.h");`, use the header
directive below. For `fn Count() -> u64 with native;`, move `[Native]` above
`fn Count() -> u64;`. Preserve application order when grouping attributes.

```wio
using cpp::header("engine.h");

[Native, CppName("engine::FrameCount")]
fn FrameCount() -> u64;
```

## Declare an attribute

An attribute declaration specifies parameters, targets and retention. Policies
can constrain repetition, inheritance, dependencies, conflicts, exclusive groups,
allowed companions and processor ordering. The complete current declaration
inventory is in `Std::Attribute`, including compiler-known native/export policies.
An interface declaration is the contract a processor implements, not arbitrary
permission to mutate compiler internals.

## Behavioral phases

Pre processors run before the target body and may implement a supported guard.
Post processors observe or map a supported result. Finally processors cover
the invocation's completion path. Around processors wrap a synchronous proceed
operation under the declared restrictions. Proceed cannot escape or be called
an arbitrary number of times. Async around is intentionally rejected; async
pre/post/finally follow the supported suspension and cleanup contract.

The liveness-guard pattern checks a native peer before a unit-returning callback:

```wio
use Std::Attribute as attr;

interface Alive {
    fn IsAlive() -> bool;
}

[From(attr::PreProcessor)]
object AliveGuard {
    public fn Before(receiver: view Alive) -> bool {
        return receiver.IsAlive();
    }
}

[attribute::Processor(AliveGuard)]
attribute CallbackMethod() for method;
```

Apply `[CallbackMethod]` to a compatible method of an object implementing Alive.
A false guard skips the supported unit body; it does not fabricate a return
value for any arbitrary method signature or make a destroyed native peer live.

## Composition and derivation

Composition combines existing attribute contracts subject to their target and
conflict rules. Native and Export are not freely composable merely because both
are attributes. Checked derivation generates bounded supported members rather
than permitting unrestricted token/AST rewriting. Retention controls which
metadata reaches reflection; compile-only behavior is not automatically runtime data.

## V1 migration *

Removal of legacy `@...` and postfix attachment, complete maintained-source
migration and final processor/SDK conformance remain work. New documentation
uses brackets now. Scoped `using cpp::header(...)` stays supported.

## Typed declarations and arguments

```wio
attribute Route(method: string, path: string = "/")
    for fn retain runtime repeatable;

[Route(path: "/health", method: "GET")]
fn Health() {
}
```

Positional arguments may precede named ones, never follow them. Named arguments
normalize to declaration order; omitted trailing defaults enter effective
metadata. String and Unicode text remain distinct parameter types. Supported
constant values are folded; arbitrary runtime calls or `1 + 2` in a structural
attribute argument are not a universal supported expression language.
Compiler-known structural attributes also accept documented symbol/type forms.
Their std declarations are public contracts, not proof that the ordinary
user-attribute argument parser implements every special compiler rule.

## Policy vocabulary

| Contract | Meaning |
| --- | --- |
| `Targets`, `for ...` | Legal declaration kinds; invalid targets are errors |
| `Source`, `Compile`, `Runtime`, `retain ...` | Retention boundary, not execution phase |
| `Repeatable`, `repeatable` | Permit repeated applications subject to other rules |
| `Inherited`, `Scoped` | Checked inheritance or lexical activation where supported |
| `Requires`, `RequiresAny` | Require every listed companion, or at least one |
| `Conflicts`, `OnlyWith` | Forbid listed companions, or restrict allowed companions |
| `Exclusive`, `Cardinality` | Exclusive group and minimum/maximum multiplicity |
| `Before`, `After` | Order processors; cycles are errors |
| `Implies` | Expand an effective attribute set; composition cycles are errors |
| `Processor`, `DeriveMember` | Bind a processor or expose its checked generated method |

Validation applies to the expanded effective set, not just the text directly
written above a declaration. Composition cannot bypass Native/Export conflicts,
target restrictions, required companions or duplicate rules.

## Compiler-supported attributes

| Attribute | Purpose and important boundary |
| --- | --- |
| `ReadOnly` | Externally read-only member; not deep immutability of every reachable object |
| `Default` | Declaration-local default access policy; use explicit access in std |
| `GenerateCtors`, `NoDefaultCtor` | Request missing standard constructors or suppress implicit generation |
| `From`, `Final` | Base/interface relationships and final declaration/method restrictions |
| `Trust` | Explicit trusted type access; not permission to bypass arbitrary memory safety |
| `Type` | Enum/flagset underlying integer representation |
| `Native`, `CppHeader`, `CppName` | Native mapping, included header and foreign symbol identity |
| `NativeCallback` | Callback lifetime `call`/`retained` and affinity `caller`/`any` |
| `NativeConsume` | Transfer an owning invocation claim; not raw opaque/ref/view/callback consumption |
| `Instantiate`, `Specialize`, `Apply` | Concrete ABI rows, specialization patterns and generic constraints |
| `Export`, `Command`, `Event` | Host export and command/event registration; Command/Event require Export and conflict |
| `ModuleApiVersion`, `ModuleLoad`, `ModuleUpdate`, `ModuleUnload` | Module contract and lifecycle hooks with checked signatures |
| `ModuleSaveState`, `ModuleRestoreState` | Explicit state transport; not automatic heap serialization |
| `Start`, `Update`, `Close` | Mutually checked application lifecycle handler roles |
| `Fixed`, `Main`, `Worker` | Fixed-step frequency and handler affinity; Main and Worker conflict |

The [std reference](stdlib.md) includes every declaration, parameter, default,
target and policy in `Std::Attribute`. The compiler accepts documented built-in
aliases, but user-defined names keep ordinary case-sensitive identity.

## Processor execution boundaries

`Validator<T>.Validate() -> bool` must fold at compile time; optional
`Diagnostic() -> string` supplies a stable rejection message. A pre hook may
receive an `any` or compatible `view T` receiver. A boolean pre guard skips only
a unit-returning target. Post observes a successful result with its exact type;
finally can observe `succeeded: bool` and runs once on completion paths.
Entry phases follow resolved order; exit phases unwind in reverse.

Checked derive is method-only: the first processor parameter is the hidden
target receiver; remaining parameters/result form the exposed method. It cannot
add fields, change layout, inject constructors, perform I/O or rewrite arbitrary
AST. Each call has its own processor instance. Around's proceed capability is
invocation-bound, non-escaping and callable at most once. Async pre/post/finally
run inside the coroutine on its executor, not as an implicit caller-thread wait.
