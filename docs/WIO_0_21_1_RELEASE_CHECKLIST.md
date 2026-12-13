# Wio 0.21.1 — Result contract foundation

## Implemented scope

- Portable `Std::ResultCode` identities 1–17 in the new standard domain 6.
  Existing domain values 0–5 and their native/library-specific codes retain
  their meanings. The SDK mirrors the new domain/code enums.
- `ResultError.Is(code)`, `Matches(domain, code)` and copy-based `WithContext`;
  context preserves domain, code and nativeCode instead of reconstructing them
  from a translated string. The four-field error layout is unchanged.
- Canonical success constructor and explicit failure factory. `Ok<ResultError>`
  can carry an error record as successful data without semantic ambiguity or
  duplicate generated C++ constructor signatures. `Err` uses a zero-data failure
  marker; dependent Console/I/O and SDK host conversion paths are migrated.
- Ordinary calls preserve Result; force/propagate work across generic aliases,
  methods, extensions and function values. Nested Result layers are not flattened.
  UnitResult remains the exact alias of Result<ResultUnit>; user Option remains.
- Forced failure preserves the original message (or the same documented fallback)
  in C++ and VM rather than discarding it. Early propagation and scope cleanup
  retain exactly-once object releases.
  Minimal WIR Result layouts without a string message use that fallback instead
  of generating an invalid C++ member access.
- Current EN/TR error guide and the generated source-aligned Std inventory are
  updated. Future container/I/O Result-first API migration and redundant helper
  retirement remain separate planned patches.

## Verification and publication gates

The new Wio contract program runs natively, through a full VM producer and through
a pruned VM producer. Output/stderr and full/pruned bytecode must match. Separate
Wio reproducers cover cleanup, call-prefix precedence and forced failure. Invalid
tests reject Option modifiers, noncanonical Result lookalikes and implicit
single-error construction. SDK Result/UnitResult error data round-trip through
the generated shared-library bridge, including domain 6.

Publication requires the scoped canonical Std/Result CI, fresh package/install
verification, checksums/security scans, main merge and companion alignment.
Record the immutable qualified source commit/platform/test run in the PR and
published release notes. A scoped run is not a full-suite claim.

## Migration

Replace `Result<T>(errorRecord)` with `Std::Err<T>(errorRecord)` and
`UnitResult(errorRecord)` with `Std::ErrUnit(errorRecord)`. If T itself is
`ResultError`, the one-argument value constructor now unambiguously means success.
Canonical Ok/Err helpers and existing error identity fields retain their names.
No bytecode format, runtime ABI or SDK descriptor layout bump is required.
