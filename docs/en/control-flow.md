# Conditions and iteration

`if` chooses a branch, `match` selects a pattern, and `return` exits a function.
The conditional operator chooses one expression value. Selected branches must
produce compatible types when used as an expression.

```wio
fn Category(value: i32) -> string {
    if (value < 0) {
        return "negative";
    }

    return value == 0 ? "zero" : "positive";
}
```

## Iteration and cleanup

The current compiler supports conditional `while`, C-style `for` and the
supported `for-in` iterable surface. `break` leaves the loop; `continue` moves
to its next iteration. Locals leaving scope still receive their required cleanup.
A loop exit must not skip release of an owned native resource.

```wio
fn Sum(values: i32[]) -> i32 {
    mut total: i32 = 0;
    for (value in values) {
        total += value;
    }

    return total;
}
```

## Canonical loop keyword *

V1 uses `loop` instead of `while`. The migration and final conditional versus
unconditional spelling remain under development; this reference does not imply
that replacing a token in current code is already accepted. Existing compiled
examples use the current spelling until a marked migration example is supplied.
The same scope, break/continue and cleanup rules must survive the migration.

## Range membership *

Membership conditions are part of the review, but the illustrative `if s in
5...10` is not a frozen grammar. Endpoint inclusion, empty/reversed ranges,
precedence and single evaluation of operands must be specified together.
For current code use a clear comparison such as `value >= low and value <= high`
or the actual `Contains` API of an explicitly constructed range.

## Match

Use `match` when several cases or type patterns describe a decision better than
nested `if`. An expression match needs a value for every accepted path; a
statement match can perform actions. Pattern bindings are scoped to the selected
arm. Do not assume C/C++ switch fallthrough or reinterpret a flagset as a single
enum case. Unsupported or incomplete matching must produce a diagnostic, not
silently pick another case.

```wio
fn Describe(value: i32) -> string {
    return match (value) {
        0: "zero";
        1 or 2: "small";
        3...9 if value != 5: "range";
        assumed: "other";
    };
}
```

`Some(value)`/`None()` and `Ok(value)`/`Err(error)` destructure current Option
and Result. `[first, second]` matches an exact-length array. Bindings are immutable
arm-local values available to a boolean guard. Guards do not prove exhaustiveness;
the input is evaluated once. Enum/Option/Result value matches can omit assumed
when every case is covered without guards. Duplicate unguarded cases are errors.
Where used, `assumed` is final and unguarded. Statement matches need not invent
a result value or an unnecessary assumed arm.
