# Results and failure

`Std::Result<T>` carries either a successful T or a `ResultError`. Ordinary calls
preserve that Result so the caller can choose recovery. `Option<T>` carries
presence/absence without that error contract; it remains an explicitly chosen
utility rather than the v1 standard failure model.

```wio
use Std::Result;

fn DoubleNonnegative(value: i32) -> Std::Result<i32> {
    if (value < 0) {
        return Std::Err<i32>(Std::MakeResultError(
            Std::ResultDomain::custom, 1, 0i64, "Expected a nonnegative value"));
    }

    return Std::Ok<i32>(value * 2);
}

fn Entry() -> i32 {
    let checked = DoubleNonnegative(21);
    if (checked.IsError()) {
        return 1;
    }

    return checked.Value() == 42 ? 0 : 1;
}
```

## Call contract

| Call | Success | Failure |
| --- | --- | --- |
| `Read()` | Keeps `Result<T>` | Keeps the structured failure for recovery |
| `Read!()` | Extracts T | Panics; it does not return a default T |
| `Read?()` | Extracts T | Returns the same error from the enclosing `Result<U>` function |

The call and its arguments execute once. Aliases of the canonical Result obey
the same rules, including `UnitResult`. A type merely named `Result` in another
realm and `Option<T>` do not acquire these modifiers. Nested Results are not
flattened implicitly: unwrapping `Result<Result<T>>` produces `Result<T>`.

## Explicit unwrap and propagation

`Function!(arguments)` unwraps success and panics on failure. Use it when failure
really should terminate that path, not merely to avoid writing recovery.
`Function?(arguments)` unwraps success or propagates failure from a compatible
Result-returning caller. Propagation still cleans up locals leaving scope.
Neither modifier turns an infallible function into a Result function.

`Std::UnitResult` aliases `Result<ResultUnit>` for success without payload.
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

`Std::ResultCode` defines portable failures in `ResultDomain::standard` (numeric
domain 6). These are new identities, not a reinterpretation of existing Console,
I/O, filesystem, runtime or custom-domain integers. Existing domains keep values
0 through 5 and their existing codes. Always compare **domain and code together**.

| Code | Value | Meaning |
| --- | --- | --- |
| Unknown | 1 | Failure with no more precise classification |
| InvalidArgument | 2 | Argument violates the operation's contract |
| OutOfRange | 3 | Index, range or value outside accepted bounds |
| NotFound | 4 | Requested value, key or resource is absent |
| AlreadyExists | 5 | Creation conflicts with an existing resource |
| PermissionDenied | 6 | Required access is denied |
| IoFailure | 7 | Input/output operation failed |
| InvalidEncoding | 8 | Invalid encoded data or Unicode scalar |
| ParseFailure | 9 | Input does not match the required grammar |
| Timeout | 10 | Deadline expired |
| Cancelled | 11 | Explicit cancellation interrupted the operation |
| Unsupported | 12 | Capability is not supported |
| InvalidState | 13 | Operation is invalid in the current state |
| Overflow | 14 | Result is not representable |
| EndOfStream | 15 | Required input was exhausted |
| ResourceExhausted | 16 | Required capacity or resource is unavailable |
| WouldBlock | 17 | Nonblocking operation cannot complete now |

Zero is reserved for the no-error record, not a portable failure. The SDK mirrors
these values as `WioResultDomain::Standard` and `WioResultCode`; the four-field
error layout is unchanged. Native codes are separate, uninterpreted OS/library
detail. Messages may be translated and must not be parsed for identity.

```wio
use Std::Result;

fn Entry() -> i32
{
    let error = Std::MakeResultError(Std::ResultCode::NotFound, -71i64, "missing");
    let contextual = error.WithContext("load settings");
    if (not contextual.Is(Std::ResultCode::NotFound)) return 1;

    if (contextual.nativeCode != -71i64 or error.message != "missing") return 2;

    let result = Std::Err<i32>(contextual);
    return result.IsError(Std::ResultCode::NotFound) ? 0 : 3;
}
```

`error.Is(code)` includes the standard-domain check. `error.Matches(domain, code)`
compares an explicit domain/code pair. `WithContext` returns a copy, preserves all
three machine fields and prepends nonempty context to the human message; it does
not mutate the original. An empty context leaves the message unchanged.

Construct success with `Std::Ok<T>(value)` or `Result<T>(value)` and failure with
`Std::Err<T>(error)`. A single-argument `Result<T>(error)` is no longer an implicit
failure constructor: it is accepted only when the error record is itself a valid
T payload, in which case it is **success**. This makes `Result<ResultError>`
unambiguous. `ResultFailure` is the low-level constructor marker; ordinary users
should use `Err`/`ErrUnit`. `ErrorValue()` returns the no-error record on success;
it does not convert successful payload data into an error.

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
