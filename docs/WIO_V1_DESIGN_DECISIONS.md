# Wio Design Decisions - 2026-12-04

Status: **owner-approved directions, with explicitly open grammar/API details**.
This records the owner's response to the stable CT/DL/ST/M/AT/AS/E/G decision
catalog. It is not an implementation, a new release, or a claim that the current
compiler already follows the target rules. No patch numbers or delivery dates
are assigned here. Existing correctness and release gates remain mandatory.

Use these stable IDs in later discussions; add new IDs rather than renumbering
the catalog. Approval of a direction does not approve every possible syntax,
conversion case, unsupported feature or ABI shape. Unanswered alternatives stay
open. Version-labelled implementation history is not rewritten by this record.

This record supersedes contradictory older design proposals, particularly the
postfix attribute/lowercase std and old application-member DSL choices in
[the language evolution plan](WIO_LANGUAGE_EVOLUTION_PLAN.md). The baseline is
bracket attributes, scoped `using`, PascalCase `Std`, ordinary application
functions with lifecycle attributes, Result-first fallible APIs, opt-in Option,
intrusive RC and deterministic cleanup, and native/VM behavioral parity.

## 1. Compile-time configuration and evaluation

| ID | Disposition | Accepted direction / remaining boundary |
| --- | --- | --- |
| CT-01 | Accepted | Typed target OS/architecture, pointer width, backend, build profile, capabilities and project features; distinguish target from build host. Size/alignment queries use target layout, not the host's C++ layout. Public names are not frozen. |
| CT-02 | Accepted | Backend inspection is available, but features/capabilities are the preferred application-facing controls. Explicit configuration differences do not excuse backend-dependent language/std semantics. |
| CT-03 | Accepted core; optional form open | Use the `const` direction and `const if`. The owner also suggested `const when`; whether it is an alias or a different multi-way form remains open. Do not add several competing conditional-compilation syntaxes implicitly. |
| CT-04 | Bounded core; broader work deferred | Const conditionals alone may not cover future precompile needs. Broader outside-function execution/source-generation work is a post-v1 candidate, not part of the bounded v1 evaluator. Exact module/type placement grammar remains to be specified. Conditional dependency selection required by CT-05 is not permission for arbitrary top-level execution. |
| CT-05 | Accepted | Only the selected branch contributes imports, headers, native libraries and link requirements. An inactive platform branch must not require that platform's toolchain inputs. |
| CT-06 | Accepted | Bounded pure `const fn` evaluation: local computation, conditionals and budgeted loops over supported numeric/enum/flag/string/text and suitable value structures. No implicit permission for runtime object identity, native calls or unrestricted metaprogramming. Exact evaluable-type/intrinsic matrix remains to be frozen. |
| CT-07 | Accepted | Distinguish target-specific bytecode from portable bytecode. Portable compilation must not silently fold OS checks using the build machine's OS; runtime OS inspection remains available. Target/portability metadata and loader checks must agree. |
| CT-08 | Accepted | Explicit recursion/operation/memory/output limits. Exhaustion is a compile-time diagnostic, not silent runtime fallback. Defaults and override ceilings remain to be selected. |
| CT-09 | Accepted | No evaluator filesystem/network/process side effects in v1. Explicit trusted build/code-generation steps are a separate mechanism, not an escape from evaluator purity. |
| CT-10 | Accepted | Conditional public shapes must advertise relevant target/feature/ABI identity. Incompatible consumers reject explicitly instead of binding silently to a different layout or signature. |
| CT-11 | Accepted | Target, feature, evaluator and dependency inputs that affect results participate in cache/reproducibility identity. Changing ordinary Wio code must not invalidate unrelated native work without a real dependency change. |
| CT-12 | Accepted | The IDE analyzes the active configuration and distinguishes inactive branches; declared feature configurations have a validation matrix. Editors use compiler decisions rather than implementing their own branch evaluator. |

The selected branch is semantically checked and lowered; inactive branches must
still have valid syntax. Generic-dependent conditions resolve at specialization.
A required compile-time condition that cannot resolve produces a diagnostic.
OS-version/device/runtime capabilities are not all knowable from a target triple:
compile-time metadata does not replace every runtime capability query.

The bounded core is routed to the existing 0.21.x contract family, with its
driver/cache consequences and 0.22.x/0.23.x tooling/SDK acceptance. Broader
precompile execution has no accepted implementation schedule.

## 2. Language contracts

| ID | Disposition | Accepted direction / remaining boundary |
| --- | --- | --- |
| DL-01 | Accepted direction | `fit` is explicit numeric fitting/saturation; `cast` is checked type conversion, using Result where conversion can fail. Neither means hidden pointer reinterpretation. The full numeric/char/enum/object/interface/any/ref/nullable matrix, including non-finite values and precision loss, must be reviewed before migration. |
| DL-02 | Accepted direction | Normal integer arithmetic uses defined checked failure/panic rather than configuration-dependent wrapping. Explicit wrapping operations remain a distinct capability. Debug/release/native/VM do not silently choose different policies. Exact operations, floating/non-finite rules and diagnostic details remain to be specified. |
| DL-03 | Accepted core; member token open | Explicit dereference, one operation per source-level ref/view layer. No recursive auto-deref. The owner proposed a distinct reference-member access operator, with `..` a candidate and `->` disfavored. Its exact token, precedence and one-layer semantics are not yet frozen. An object's internal managed handle is not a source ref layer. |
| DL-04 | Accepted direction | Separate `Type::Member` from instance access. Support explicit static functions/constants and define mutable-static initialization, threading and specialization identity. The complete supported-declaration/storage matrix remains to be specified. |
| DL-05 | Accepted | Empty arrays use an expected element type; an unconstrained `[]` is an error, not an implicit `any[]`. Freeze zero-length fixed-array and overload/generic cases explicitly. |
| DL-06 | Accepted direction | Membership is a bool expression; operands/endpoints evaluate once, inclusive/exclusive ends are explicit, and reversed ranges do not silently swap. Exact grammar and supported operand matrix remain to be frozen. |
| DL-07 | Accepted direction | A distinct signed integer-nanosecond Duration, separate from wall-clock timestamps and monotonic instants. Overflow, representable literal precision, rounding and invalid timeout behavior require an exact contract. |
| DL-08 | Accepted | Contextual numeric duration-literal sugar uses seconds: `let x: f32 = 10ms;` means 0.01 seconds. Keep this literal convenience separate from explicit conversion of a general Duration variable. |
| DL-09 | Accepted | `loop { ... }` is unconditional and exits through break/other ordinary control flow. `loop (condition) { ... }` has ordinary while semantics with the new spelling. Preserve scope/break/continue behavior; retire `while` after migration, without inventing a new loop scheduler. |
| DL-10 | Accepted | Use flag for genuine marker/presence types. Do not replace every empty component: Unit/payload use, nominal identity, reflection and ABI still matter. |

Possible reference-member sugar must visibly consume one reference layer, not
restore recursive auto-deref behind a new token. Review conflicts with `...`,
`..<`, numeric literals and member chains before accepting `..`. Ordinary value
and managed-object member access is not automatically being renamed.

## 3. Standard library, Unicode and formatting

| ID | Disposition | Accepted direction / remaining boundary |
| --- | --- | --- |
| ST-01 | Public shape accepted; group representation open | Public types appear under their own canonical names, e.g. `Std::Span<T>` rather than `Std::Span::Span`. Function families keep meaningful grouping. The owner also raised static objects as an alternative to realms for groups; this is not blanket approval to remove realms or require dummy instances. Exact group representation remains open. |
| ST-02 | Accepted direction | Separate public API/realm names from physical files. One canonical, case-sensitive import spelling; no permanent lowercase alias surface. Exact import/file naming rules remain to be specified. |
| ST-03 | Accepted | Remove Try and redundant Result/Raw parallel spellings, retaining distinct real capabilities under meaningful names. Use the Result call model with ordinary, `!()` and `?()` calls. `Std::UnitResult` is the canonical unit-success alias direction. |
| ST-04 | Accepted | Stable error domain/code plus separate human message/context. Missing value/key/index, timeout, cancellation and invalid encoding remain distinguishable. Freeze the concrete error taxonomy before migration. |
| ST-05 | Accepted v1 boundary; future proposal | Builtin direct indexing is bounds-checked and panics on failure; recoverable retrieval uses Result. Result-valued operator overloads are a post-v1 candidate, not a required v1 addition or permission to change existing indexing silently. Read/write/compound-index details remain in the operator matrix. |
| ST-06 | Accepted | Unicode scalar literals use the `u'...'` direction, e.g. `u'ğ'` / `u'🌍'`. Reject invalid literals at compile time; numeric construction is checked. Do not silently reinterpret byte-oriented char. |
| ST-07 | Accepted | Text's primary indexing/slicing unit is the Unicode scalar. Byte, grapheme and display-column operations are named distinctly. Scalar/grapheme traversal must not require an allocating array. |
| ST-08 | Accepted | Valid Unicode, no hidden normalization or locale-dependent equality, and preserved value semantics. Internal storage/COW choices remain measurement-driven. Source-identifier support is a separate question, not implied by Unicode text values. |
| ST-09 | Accepted | The existing nine std rules plus a 120-column/four-space std profile and idempotent formatting; user-project profiles remain configurable. These are not indentation-sensitive language rules. |

ST-05 is an explicit boundary of the Result-first migration, not a second
Try/Option API. Operator methods may eventually have Result-valued signatures,
but changing an established v1 operator result type requires an opt-in/new
surface or an appropriate breaking-version/edition decision. Do not promise a
silent compatible minor-release switch from `T` to `Result<T>`.

The owner's observation that grouped static functions may look the same through
a realm or a static object is recorded as an exposure-design question, not as
permission to introduce runtime allocation/state merely to call a function.

## 4. Ownership and safety

| ID | Disposition | Accepted direction / remaining boundary |
| --- | --- | --- |
| M-01 | Collector routed post-v1 under owner's condition | The owner considers cycle collection desirable and allows post-v1 delivery if substantial. Assessment: tracing owned edges across native/SDK/callback/async boundaries, concurrency and finalizer rules is a substantial memory-management project. Record it post-v1, not rejected. Exact weak-reference v1 scope/API still needs explicit confirmation. |
| M-02 | Accepted | Numeric zero/false and empty string/text/collection values where permitted; non-null objects/borrows require a valid value. No hidden null or skipped constructor merely to provide a default. |
| M-03 | Accepted | Explicit resize/replace/move/dispose/reload invalidation rules. Reject unsafe unproven escapes; do not silently repair them through owning copies. |
| M-04 | Accepted direction | Defined Wio global dependency/order and cycle diagnostics; native startup outside unsafe loader-time execution; paired rollback/teardown. This does not make an arbitrary foreign DLL's unsafe initializers safe. Exact initialization protocol remains to be frozen. |
| M-05 | Accepted | Compiler-visible transfer/sharing rules; atomic retain counts do not synchronize object fields. Unsafe/native overrides are explicit and narrow. |

Until collection exists, RC cycles must be broken deliberately and documented.
Do not advertise automatic cycle reclamation. A weak-reference baseline and
safe promotion API are proposed separately; collector deferral alone is not
an approval of every weak-handle/ABI feature. No implementation duration is
promised by this assessment.

## 5. Attributes

| ID | Disposition | Accepted direction / remaining boundary |
| --- | --- | --- |
| AT-01 | Accepted | Compact typed interfaces and composition, not a growing vocabulary of magic words; advanced policy is not mandatory for a basic attribute. |
| AT-02 | Accepted with stricter owner rule | A normal successful skip/bypass is allowed for void, prohibited for an ordinary non-void result, and permitted for `Result<T>` only with an explicit correctly typed Result outcome. No fabricated default `T`. |
| AT-03 | Accepted | Retain bounded typed generation for v1. No arbitrary AST/token rewriting or layout-changing expansion; async Around remains separate future design. |

AT-02 applies to the logical function result, not merely an async handle's
wrapper spelling. It tightens the future v1 contract relative to historical
typed Around examples that fabricate an ordinary non-void replacement without
proceeding. Mapping an actual body's result is distinct from skipping the body.
Compilation/validation errors and explicit fault paths are not a silent-success
skip loophole. For Result-returning preconditions, returning a meaningful Err is
the recommended path; exact processor signatures, phase outcomes and async
lowering are still specification work. Finalization/cleanup stays deterministic.

## 6. Async and applications

| ID | Disposition | Accepted direction / remaining boundary |
| --- | --- | --- |
| AS-01 | Principle accepted; return table open | Distinguish a `Result<U>` business error stored as T from task fault/cancellation. Do not flatten nested error layers implicitly. The exact Await/Block/Poll return and propagation table was explicitly reserved for separate review and is not frozen by blanket agreement. |
| AS-02 | Accepted direction | Scope cancellation reaches owned children. Cancelling one consumer's wait must not automatically cancel shared work belonging to other consumers; explicit task cancellation is distinct. Define ownership/propagation cases before changing either backend. |
| AS-03 | Accepted | Blocking is explicit, with no hidden nested GUI event loop. Application/custom-host main-executor pumping responsibilities remain explicit. |
| AS-04 | Accepted | Sequential schedules by default; explicit parallel work with access-conflict proof. Reject unproven conflicts rather than silently serializing them and claiming parallel validation. |

Hot/shared task ownership, eager entry until suspension and the existing compact
user model remain the foundation. This record does not reopen them or claim
complete VM async support; current actual defects retain their 0.20.x scope.

## 7. SDK, IDE and product

| ID | Disposition | Accepted direction / remaining boundary |
| --- | --- | --- |
| E-01 | Accepted | Compiler-owned semantics and a shared LSP-compatible service; editor clients do not invent language rules. |
| E-02 | Accepted | Default edit/save checks are frontend analysis-only; native build/link checks are explicit. Active build features reach the shared frontend. |
| E-03 | Accepted | Stable language-neutral diagnostic codes/structured fields; EN/TR human messages are separate. Convert source positions explicitly to the IDE's negotiated indexing/encoding convention. |
| E-04 | Accepted | Capability/layout/version checks, explicit incompatible-reload rejection or user migration, and no unsafe unload while handles/jobs/leases remain live. |
| E-05 | Accepted | Support requires package/install/two-backend/relevant SDK acceptance, not merely a CI build. Evaluate performance with workload budgets, not one favorable kernel. |

Owner-reported tooling status on 2026-12-04: VSCode is the current integration
in use and the owner reports many defects there. This is not a fresh issue-by-
issue diagnostic audit. Reassess real project/single-file/library/native-include,
check/run/config/arguments and unsaved-buffer behavior during the IDE work.
VS/Rider/CLion remain delivery targets, not capabilities established by package
version alignment. Do not call the current editor work complete on that basis.

## 8. Items not answered in this response

| ID | Disposition |
| --- | --- |
| G-01 | No new approval of a JIT implementation strategy/toolchain. The previously accepted post-v1 timing remains; technology selection needs measurement. |
| G-02 | Keep Wio.NET's previously recorded future-library direction; no new implementation scope or delivery date was selected in this response. |
| G-03 | Keep larger language research as proposals. No payload-enum/associated-type/macro syntax or ABI was approved in this response. |

## 9. Unicode source audit, separate from target decisions

Read-only code inspection and three temporary Windows 0.20.20 probes on
2026-12-04 establish:

- A UTF-8 source with Turkish/emoji string and `u"..."` text contents plus a
  Turkish/emoji comment passes native and standalone bytecode/VM execution.
  The probe uses `Türkçe 🌍`: 8 scalars, 13 UTF-8 bytes, equal UTF-8 round-trip.
- `let çağrı = 0;` and `let 🌍 = 0;` both fail frontend checking at the identifier.
- `lexer.cpp` scans identifiers with byte-wise `std::isalpha`/`std::isalnum`,
  not decoded Unicode identifier properties. Do not call this portable Unicode
  identifier support or rely on a host locale making it work accidentally.
- Unicode text segments validate UTF-8; ordinary string/comment transport is a
  different path, not proof of whole-source Unicode-identifier validation.
- Source columns advance per byte; IDE-facing character positions need the
  conversion contract in E-03. UTF-8 byte storage is not itself the problem.

This is not a full Unicode conformance run, GUI font/IME test, or a new language
feature. Probes remain ignored outputs under
`build/current/design-decisions-20261204/`; no lexer/parser/runtime code changed.

**Open additional question:** whether to admit non-ASCII identifier letters,
under which deterministic identifier/normalization/security policy, and whether
emoji identifiers should be admitted at all. The owner's question about current
support is not recorded as approval of such a feature or as a new v1 blocker.

## 10. Remaining decisions before implementation

- Meaning of optional `const when` and the exact v1 conditional-placement scope.
- Exact reference-member token/grammar, with `..` still a candidate.
- Realm versus static-object representation of function groups and import rules.
- Conversion/arithmetic/static-member/range/duration/indexing matrices.
- Weak-reference v1 scope and safe promotion API; collector algorithm is later.
- Precise processor and Await/Block/Poll result/cancellation tables.
- Unicode identifier policy, if the owner chooses to add one.

These are refinements of approved directions, not permission to silently change
them. Record later answers under the same IDs, then update versioned specs,
migrations, backend/SDK/IDE tests and implementation in scoped future patches.
