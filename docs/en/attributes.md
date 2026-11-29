# Attributes and processors

Attributes attach typed metadata or checked compile-time behavior to a
declaration. The canonical attachment is `[Attribute]`, either grouped or
stacked. Built-in aliases such as `[Native]` and `[native]`, or `CppName` and
`cpp::name`, refer to their documented contracts; user names do not become
case-insensitive.

```wio
using cpp::header("engine.h");

[Native, CppName("engine::FrameCount")]
fn FrameCount() -> u64;
```

## Declare an attribute

An attribute declaration specifies parameters, targets and retention. Policies
can constrain repetition, inheritance, dependencies, conflicts, exclusive groups,
allowed companions and processor ordering. The complete current declaration
inventory is in `std::attribute`, including compiler-known native/export policies.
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
use std::attribute as attr;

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
