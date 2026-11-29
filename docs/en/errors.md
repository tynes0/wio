# Results and failure

`std::Result<T>` carries either a successful T or a `ResultError`. Ordinary calls
preserve that Result so the caller can choose recovery. `Option<T>` carries
presence/absence without that error contract; it remains an explicitly chosen
utility rather than the v1 standard failure model.

```wio
use std::result;

fn DoubleNonnegative(value: i32) -> std::Result<i32> {
    if (value < 0) {
        return std::Err<i32>(std::MakeResultError(
            std::ResultDomain::custom, 1, 0i64, "Expected a nonnegative value"));
    }

    return std::Ok<i32>(value * 2);
}

fn Entry() -> i32 {
    let checked = DoubleNonnegative(21);
    if (checked.IsError()) {
        return 1;
    }

    return checked.Value() == 42 ? 0 : 1;
}
```

## Explicit unwrap and propagation

`Function!(arguments)` unwraps success and panics on failure. Use it when failure
really should terminate that path, not merely to avoid writing recovery.
`Function?(arguments)` unwraps success or propagates failure from a compatible
Result-returning caller. Propagation still cleans up locals leaving scope.
Neither modifier turns an infallible function into a Result function.

`std::UnitResult` aliases `Result<ResultUnit>` for success without payload.
Use it instead of repeating the nested spelling. The current std still has
compatibility aliases; the cleanup pass removes redundant public spellings `*`.

## Result-first standard operations *

V1 checked retrieval, parsing and other fallible standard operations use Result
with consistent index/key/value errors. For example, the target contract is
`items.Get(index)` returning Result, `items.Get!(index)` unwrapping and
`items.Get?(index)` propagating. This migration is incomplete: the current std
browser intentionally shows actual Option/Try/Raw signatures. Do not apply `!`
to an Option operation merely because the target API will eventually return Result.

## Error identity

`ResultError` contains domain, code, native code and message. Preserve structured
identity when wrapping an OS failure; a translated human message is not the
stable machine key. Native exceptions must be contained by the documented bridge
boundary. A panic, a completed task failure and a pending task are different
states; "not ready" is not automatically an error.

## Choose recovery at the right boundary

| Situation | Control flow |
| --- | --- |
| User entered an invalid value | Inspect ResultError and request corrected input |
| Missing file is expected policy | Handle that domain/code, not every OS error as missing |
| Helper cannot recover | Propagate from a compatible Result-returning caller |
| An invariant truly must hold | Explicit unwrap/panic with useful diagnostic context |
| Optional payload without failure | User-level Option, not a fabricated error |
| Task is pending | Await/poll; no invented success value or failure |

Use domain plus code as machine identity and nativeCode for the original OS
detail. Do not branch on translated message text. Preserve the original failure
when adding context. Success without payload is OkUnit, not a null object or
an empty error record. Native exception containment reports a supported boundary
failure; it does not roll back earlier writes. Cleanup obligations survive
propagation/cancellation; see [ownership](memory.md).
