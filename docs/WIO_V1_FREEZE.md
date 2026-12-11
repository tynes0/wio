# Wio v1 Freeze Snapshot

This document is the short, practical freeze snapshot for the planned Wio
`v1.0.0` language surface.

**Status at 0.20.30:** this is a target contract, not a claim that v1 has
shipped. The current implementation/reference is indexed by
[`reference/catalog.json`](reference/catalog.json). Pending language/std changes
belong to 0.21.x; IDE/language-service, SDK/ecosystem and optimization gates
remain in the later release families. The accepted
[design decisions](WIO_V1_DESIGN_DECISIONS.md) take precedence over older drafts.

It is intentionally smaller than the full language reference. The goal is not
to restate every rule, but to answer four questions quickly:

1. What is part of the intended `v1` language contract?
2. What is available, but still in hardening / polish mode?
3. What is explicitly outside `v1`?
4. What kinds of changes are still acceptable before the `v1` tag?

For full details, see:

- [`WIO_LANGUAGE_DRAFT.md`](en/syntax.md)
- [`WIO_STD.md`](en/stdlib.md)
- [`WIO_RUNTIME_TYPE_MODEL.md`](./WIO_RUNTIME_TYPE_MODEL.md)
- [`WIO_SDK.md`](en/sdk.md)
- [`WIO_COMPATIBILITY.md`](./WIO_COMPATIBILITY.md)
- [`WIO_PERFORMANCE.md`](./WIO_PERFORMANCE.md)
- [`WIO_V1_RELEASE_PLAN.md`](./WIO_V1_RELEASE_PLAN.md)
- [`WIO_POST_V1_ROADMAP.md`](./WIO_POST_V1_ROADMAP.md)

---

### Accepted pre-v1 contract revision (2026-10-07)

The [surface-consolidation plan](./WIO_V1_SURFACE_CONSOLIDATION_PLAN.md) records
mandatory, implementation-pending v1 changes: Result-first standard fallible
APIs with Option reserved for explicit user choice, bracket-only attribute
attachment with scoped `using` retained, and a complete std API/implementation/
performance pass. It supersedes conflicting intended-v1 claims in this snapshot
about legacy `@`/postfix `with` compatibility or automatic Option retrieval.
Current compiler behavior is not changed by this planning note.

## 1. Freeze Policy

The current `v1` rule is:

- behavior may still be hardened,
- diagnostics may still improve,
- conformance tests may still expand,
- documentation may still become stricter,
- but the user-facing meaning of stable items should not be casually redesigned.

In short:

- bug fixes are welcome,
- semantic tightening is welcome when it matches existing intent,
- large model pivots should now be treated as post-`v1` work unless they fix a
  release blocker.

For the current closure phase, the most important documentation expectation is
that the SDK, std, runtime-type, and project-system documents all describe the
same user-visible boundaries instead of each document inventing its own
slightly different reading.

---

## 2. Intended Stable Core For v1

The following should now be treated as part of the intended `v1` language
contract.

### 2.1 Declarations and Type Model

- `realm`
- `use`
- `component`
- `object`
- `interface`
- `enum`
- `flag`
- `flagset`
- typed user-defined attributes, including compact declarations, named
  application arguments, retention, repetition, inheritance, scoping, and
  conflict policies
- `system` and `application`
- `type` aliases, including generic aliases
- `let`, `mut`, and `const`
- arrays, dictionaries, trees, and the current pack/variadic surface

### 2.2 Function and Call Surface

- ordinary free functions
- object methods
- component extension methods with `view`/`ref` receivers, trailing defaults,
  generic methods, generic defaults, and `where` constraints
- lambdas with value capture
- `async fn`, async object/interface methods, `await`, and `coroutine<T>`
- constructors through `OnConstruct`
- bracket-only attributes, scoped `using`, and typed native bridge attributes
  (legacy `@`/postfix `with` retirement is pending in 0.21.x)
- readable `where` constraints and typed constraint attributes
- explicit generic calls such as `Foo<T>(...)`
- result sugars `Foo!()` and `Foo?()`

### 2.2.1 Tooling And Project Entry Surface

The following project/tooling decisions are part of the intended `v1`
contract:

- `wio` is the primary command-line entrypoint,
- `wio.makewio` is the primary human-written project manifest,
- `wio.project.json` is a legacy / compatibility manifest,
- `scripts/wio/*.wio` hosts source-based workflow helpers,
- `scripts/*.ps1` are compatibility wrappers rather than the primary user path.

### 2.3 Reference and Runtime Reference Surface

- `ref`
- `view`
- `deref`
- explicit reading of source-level references (pending 0.21.x migration)
- `std::Box<T>`
- `any`
- `opaque`

The intended `v1` reading model is:

- `ref` creates a readable/writable reference,
- `view` creates a readable reference,
- `deref` removes exactly one reference layer,
- source-level reference layers require explicit dereference, not recursive
  auto-read; the distinct reference-member token is still an open grammar
  decision (DL-03). Current automatic reads are legacy implementation behavior,
  not the intended v1 rule. Managed object handles are not extra ref layers.

### 2.4 Expressions and Control Flow

- arithmetic and logical expressions
- assignment
- conditional `?:` and ordinary-call pipelines `|>` / `<|`
- `if`, `loop`, `for`, `match`; `loop {}` is unconditional and
  `loop (condition) {}` replaces ordinary `while` (pending 0.21.x migration)
- boolean guards on non-fallback match arms and exhaustive Option, Result, and
  enum value matches
- sequential application/system lifecycle and orderly exit
- range expressions and range-based iteration
- `is` / `fit`
- string interpolation

### 2.5 Operator Overloading

The operator overloading surface should now be treated as part of the intended
`v1` contract:

- member and free operator overloads
- unary, binary, and assignment operator overloads
- conversion operator overloads through `fit`
- subscript operator overloads through `[]`
- call operator overloads through `()`
- generic operator overloads

### 2.6 Generics

The following generic slice is intended to be in `v1`:

- generic free functions
- generic aliases
- generic `object`, `component`, and `interface` declarations
- trailing/dependent generic defaults
- full explicit `object` and `component` specialization through
  `[Specialize(...)]`
- structural deterministic partial object/component specialization, including
  repeated generic-parameter relationships and ambiguity for incomparable
  matches
- contextual nested generic closers without whitespace
- explicit generic argument passing
- constructor deduction for generic `object` and `component` declarations
- typed bracket-attribute constraint checking
- the current variadic/pack slice
- the `v1`-scoped const-generic pack/meta slice:
  - top-level `const` integer declarations used in pack index positions
  - simple compile-time integer expressions over those constants for pack
    indexing
  - the current `std::meta` wave 3 helpers built on that indexing model
- call-site concrete validation for generic bodies

The current `v1` generic intent is:

- generics are part of the language contract,
- generic hardening is still active,
- but the broad user-facing model should now be considered frozen.

---

## 3. Stable With Explicit Caveats

The following areas are part of the intended `v1` surface, but still carry
known caveats that should be resolved as polish rather than redesign.

### 3.1 `const`

`const` is in `v1`, but intentionally small:

- compile-time only
- scalar primitive values, enum/flagset values, `string`, and `text`
- compile-time evaluable initializers only

`string` and `text` constants support the frozen literal, reference,
concatenation, comparison, matching, constant-interpolation, and const-generic
surface. Further const value categories remain outside v1.

This is a deliberate `v1` boundary, not an accident.

The accepted bounded compile-time extension is still pending: typed target and
backend/capability queries, pure budgeted `const fn` and `const if`, with only the
selected branch contributing native/import dependencies. `const when` is a
suggested optional form, not frozen grammar. Arbitrary top-level execution,
filesystem/network/process effects and unbounded metaprogramming are not implied.
See CT-01 through CT-12 in the decision record for the exact remaining choices.

### 3.2 `Result`

`std::Result<T>` plus `!` / `?` is the intended official fallible-flow model.
That should now be treated as the sealed `v1` direction:

- canonical fallible std APIs return `std::Result<T>`,
- filesystem failures preserve a std domain, portable operation code, native
  OS code, and message instead of collapsing to empty values or booleans,
- `!` is the explicit unwrap / panic path,
- `?` is the explicit propagation path,
- and a second competing `v1` source-level error model is not part of the
  current contract.

`std::Option<T>` remains an explicitly selected user utility, not the automatic
standard retrieval/error model. Current Option-returning container retrieval is
legacy behavior awaiting the 0.21.x Result-first migration. Recoverable missing
keys/indices use Result; direct indexing retains checked panic behavior. This
does not make infallible Count/Empty queries fallible. Result-valued operators
are not silently introduced as part of this migration.

Examples here retain the current `std` spelling. Canonical `Std`/PascalCase
groups and direct type names are accepted pending std changes, not aliases
that this document claims are already available.

### 3.3 `any / Box / opaque`

These are in `v1`, but must be treated as a disciplined runtime reference
family:

- `std::Box<T>` = owned boxed Wio value
- `any` = runtime-erased Wio-owned payload
- `opaque` = foreign/native handle

The boundary is stable; remaining work is mainly docs, tests, and SDK polish.

### 3.3.1 Mutable Data Ergonomics

The current mutable-data model should also now be treated as part of the
intended `v1` contract:

- `ref values[i]` is the canonical mutable indexed-reference form,
- nested chains such as `ref bag.values[i]`, `ref values[i].field`, and
  `ref grid[i][j]` are expected to preserve writable-reference behavior when
  the underlying storage is mutable,
- readable reference results use explicit dereference in the v1 target;
  current automatic reads remain pending migration,
- and write-through behavior still requires a writable reference source.

### 3.4 Enum / Flagset

Enums and flagsets are in `v1` with:

- native support
- `const` compatibility
- reflection support

This surface now includes:

- stable `std::reflect` helpers for `name`, `value`, `underlying_type`,
  `size`, and `index`
- stable SDK-side enum/flagset wrappers through `WioEnum` and `WioFlagset`

### 3.5 Generated Code and Tool Output Policy

The intended `v1` tooling behavior is:

- ordinary compiles treat generated `.wio.cpp` files as intermediate artifacts,
- `--emit-cpp` is the explicit opt-in path that keeps generated C++ on disk,
- ordinary non-`--emit-cpp` compiles keep those intermediates near the backend
  output root rather than beside source files,
- `wio file run ...` and source-based Wio workflow tools use hidden
  `.wio-build/file-run/` outputs when a repo/project root is known,
- packaged or non-project single-file flows may fall back to a user-cache
  output root instead of writing under the source or package directory.

The remaining work here is mainly broader cross-platform validation, not a
search for a different model.

### 3.5.1 Native Interop Contract

The intended `v1` native bridge contract is:

- declaration-only `[Native]` functions are the canonical import form,
- `using cpp::header(...)` and `[CppName(...)]` define the public bridge
  boundary; current `@`/postfix `with` compatibility is to be retired before v1,
- POD-like `component` values are the structural native bridge category,
- `object` values cross as handles / bridge wrappers rather than shared POD
  layout,
- `opaque` is the foreign pass-through payload category,
- `any` and `std::Box<T>` are runtime wrapper concepts rather than POD layout
  promises,
- bracket export attributes define the narrow export bridge; legacy `@Export`
  is current compatibility input, not a second v1 attachment syntax.

The remaining work here is documentation tightening and cross-platform ABI
validation, not a search for a different interop direction.

### 3.6 Package / Install UX

The intended `v1` package/install model is:

- `wio package` stages the canonical user-facing distribution,
- packaged toolchains include `Install-Wio.ps1`, `install-wio.sh`, and
  `QUICKSTART.md`,
- `wio env print` and `wio env setup` are the canonical environment commands,
- installer scripts delegate to the CLI instead of carrying separate install
  logic.

The remaining work here is polish and validation, not a search for a different
install model.

### 3.7 Async and coroutine boundary

Hot shared `coroutine<T>` tasks, worker/timer scheduling, structured task
groups, cooperative cancellation, explicit dispatcher handoff, and typed
recoverable timeout are in the intended v1 contract. Continuations do not
inherit main-thread affinity. Bounded executor-backed I/O exists; native OS
completion backends are separate unfinished work, not an assertion that all
asynchronous I/O is absent or excluded. Async generators and suspension through
borrowed component/extension receivers remain outside this freeze. The normative
details are in `WIO_ASYNC_MODEL.md` and the accepted AS decisions.

---

## 4. Explicitly Outside v1

The following should currently be treated as post-`v1` unless a later release
decision changes that on purpose.

- const generic value kinds beyond integers, `string`, and `text`
- `std::meta` beyond the current `v1` wave 3 helper surface
- pattern-based specialization beyond the current deterministic partial model
- generalized implicit user-defined conversions
- user-defined `operator->`
- async generators/streams and suspension across borrowed component/extension
  lifetimes
- payload enums and a larger algebraic-data-type redesign beyond the current
  Option/Result/array/enum matching surface

These items are not “forgotten”; they are intentionally not part of the current
freeze target.

---

## 5. Areas Still In Active Hardening

Explicitly deferred items are maintained in
[`WIO_POST_V1_ROADMAP.md`](./WIO_POST_V1_ROADMAP.md) rather than left as an
unstructured tail of the v1 backlog.

These are the main language-adjacent items still expected to move before the
`v1` tag, but they should move inside the already chosen model:

- generic diagnostics and edge-case validation
- doc/spec tightening
- cross-platform tooling validation

---

## 6. Practical Release Reading

When discussing new work before `v1`, use this rule of thumb:

- if it strengthens an item listed in section 2, it is probably `v1` work,
- if it clarifies a caveat listed in section 3, it is probably `v1` work,
- if it belongs to section 4, it should probably wait unless it unblocks a
  release blocker.

The concrete release ownership and scope-intake rules live in
[`WIO_V1_RELEASE_PLAN.md`](./WIO_V1_RELEASE_PLAN.md).
