# Pattern matching in detail

`match` evaluates its subject once and tests arms in source order. The first
matching pattern whose guard succeeds is selected. There is no switch-style
fallthrough. A match expression produces a value; a match statement can simply
perform side effects without requiring a fabricated default result.

## Literal, alternative and range arms

```wio
fn Classify(value: i32) -> string {
    return match (value) {
        0: "zero";
        1 or 2: "small";
        3...9 if value != 5: "range";
        assumed: "other";
    };
}

fn Entry() -> i32 {
    return Classify(2) == "small" and Classify(9) == "range"
        and Classify(5) == "other" ? 0 : 1;
}
```

This exits 0. A range arm includes its endpoints. A failed guard continues to
the next arm; it does not finish the match with an unspecified value. The final
`assumed` is the fallback and has no guard. Range patterns are not a promise
that arbitrary [range-membership condition syntax](control-flow.md) is frozen.

## Array destructuring

```wio
fn Sum(values: i32[]) -> i32 {
    return match (values) {
        [left, right] if left > 0: left + right;
        [only]: only;
        assumed: 0;
    };
}

fn Entry() -> i32 {
    return Sum([20, 22]) == 42 and Sum([7]) == 7
        and Sum([]) == 0 and Sum([0, 2]) == 0 ? 0 : 1;
}
```

This exits 0 on both backends after the KI-029 correction in 0.20.21.
The subject is evaluated once, the length is checked before reading bindings,
and a failed guard releases that arm's binding copies before trying the next arm.
See the [issue register](../WIO_KNOWN_ISSUES.md). These patterns
match exact lengths: `[only]` does not mean "first
element and ignore the rest." Pattern bindings are immutable, arm-local values
available to the guard and arm. Binding a component copies its value; binding
an object handle preserves shared identity. An immutable binding does not imply
deep immutability of the object it reaches.

## Result and Option payloads

```wio
use std::result;
use std::option;

fn Read(result: std::Result<i32>) -> i32 {
    return match (result) {
        Ok(value): value;
        Err(error): -1;
    };
}

fn Optional(value: std::Option<i32>) -> i32 {
    return match (value) {
        Some(number) if number < 0: 0;
        Some(number): number;
        None(): -1;
    };
}

fn Entry() -> i32 {
    return Read(std::Ok(42)) == 42 and Optional(std::Some(-2)) == 0
        and Optional(std::None<i32>()) == -1 ? 0 : 1;
}
```

This exits 0. Err binds the structured error, not an exception string. Some
and None are explicit optional-value states. They are not aliases for success
and failure; [Result-first](errors.md) does not remove user-level Option.

## Exhaustiveness and diagnostics

An expression must return a compatible value on every accepted path. Fully
covered enum/Option/Result alternatives can omit assumed. A guard does not
establish complete coverage: even a seemingly universal user predicate can
fail. Cover the unguarded case or use a final fallback.

Duplicate unguarded alternatives, duplicate binding names, incompatible subject
and pattern types, more than one assumed, a non-final assumed, and a guarded
assumed are errors. A statement does not require an assumed just to satisfy a
value rule it does not have. `_` is not the documented fallback spelling;
use `assumed` where a fallback is necessary.

## Choosing match or a checked call

Match is useful when each payload alternative has meaningful work. Use a
checked call for ordinary Result propagation when no local recovery is needed.
Do not unwrap just to re-create the same Result manually, or conceal an error
by choosing a plausible success value without an application policy. For native
resources, every selected and early-exit path still follows cleanup rules.
