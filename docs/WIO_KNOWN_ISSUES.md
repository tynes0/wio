# Wio Known Issues and Qualification Gaps

Snapshot: **2026-10-12**, implementation baseline **147422f**, product metadata
**0.18.1**. This includes development work after the published 0.18.1 release;
it is not a statement that the installed 0.18.1 package contains those fixes.

This is the consolidated register of **currently known** defects, limitations,
and missing acceptance evidence found in this repository. It cannot establish
that undiscovered bugs do not exist. No compiler suite, benchmark, or installed
toolchain matrix was run for this documentation/branch-maintenance task.
The external editor/site repositories were not audited in this pass.

Incremental qualification updates on 2026-10-15 are recorded under KI-002 and
KI-003 below. Other entries retain their original snapshot scope; this update
does not claim a new full-repository or external-tooling audit.

2026-11-25 interim-release preparation adds fixes for KI-007, KI-009 and KI-010
on `releases/0.19.0`. Their focused Windows results do not qualify all old tests
or imply a published 0.19 package. See the
[candidate checklist](WIO_0_19_RELEASE_CHECKLIST.md) for outstanding gates.

The inventory was checked against the active backlog, completion records,
native/VM/backend/SDK contracts, source rejection paths, performance audit, and
GitHub issue/PR/release metadata. There were no open GitHub issues or PRs in
`tynes0/wio` at the snapshot. That does **not** mean there are no known bugs.

The 2026-11-29 packaging followup adds KI-016, observed while preparing
0.20.6. It does not refresh the older entries or claim a new complete audit.
The same day's VM library build-path work adds KI-017 for GNU Windows CMake
wrapper outputs, reproduced with the published 0.20.6 compiler and the new CLI.

## Current delivery disposition (owner-confirmed 2026-11-30)

Open actual KI implementation defects are assigned to **0.20.x**, explicitly
including KI-021 through KI-035. Reproduce/audit older open entries before
implementation; historical snapshot labels are not a fresh failure or pass.
Already-fixed entries remain history. Current-behavior defects must not be
deferred merely because their fix touches frontend, std or native/module code.
The interim KI-011 workaround does not close its underlying architecture work.

Performance work and missing qualification evidence are tracked separately:
this decision does not move heavy optimization forward or turn unsupported
future features into implemented behavior. The nine additional compiler/CLI/
process/test/installed-toolchain closure items remain mandatory alongside KI
fixes. See the [0.20.x ledger](WIO_V1_RELEASE_PLAN.md#explicit-020x-remaining-work-ledger-reaffirmed-2026-11-30).
0.21.x is accepted language/std/frontend contract completion and polish, not a
default destination for these existing defects. No defect is fixed by this note.

### KI-042 — Playground cache tests read the wrong output channel (fixed in 0.20.35)

Broad 0.20.34 Windows Debug and macOS Release closure reports two failed
Playground profile/flag reuse assertions ([#72](https://github.com/tynes0/wio/issues/72)).
The tests capture stdout/stderr separately but search only stdout for the CLI
progress marker, which belongs to stderr. This is not evidence of a cache miss.
The correction checks stderr, independently verifies executable and
receipt hashes/write times, preserves application stdout, and covers quiet reuse,
changed flags, failed-build output retention and recovery. Its qualification is
recorded in the [0.20.35 checklist](WIO_0_20_35_RELEASE_CHECKLIST.md); the corrected
gates pass Windows Debug, GNU Linux Release and macOS Release CI.

### KI-041 — Lowered model verifier links upward into a lowering archive (fixed in 0.20.35)

GNU ld fails resolving `lowerHierarchy` from the model verifier when linking
certain consumers ([#71](https://github.com/tynes0/wio/issues/71)). The helper was
owned by a higher lowering-pass target after the earlier stage separation. The
correction moves its unchanged implementation into the model target, forbids model
dependencies on higher passes/backends and adds standalone model-only linkage and
hierarchy-verification regression coverage. It does not add an archive cycle or
whole-archive workaround. See the [checklist](WIO_0_20_35_RELEASE_CHECKLIST.md).

### KI-040 — Native directory quoting absorbs following arguments (fixed in 0.20.30)

Found during WioWindow qualification on Windows, 2026-12-11, using 0.20.29.
A manifest include directory `"."` resolves to a native path ending in `\\`.
Naively wrapping it in quotes escapes the closing quote in Windows argv parsing,
silently swallowing subsequent linker arguments. The OpenGL VM adapter then
reports many undefined GLFW/runtime references despite valid libraries.
`releases/0.20.30` reuses the existing Windows argv quoting routine for backend
paths and arguments. The quoting round-trip unit test and real hidden-window
OpenGL native/VM shared-texture fixture pass locally. Cross-platform compiler
gates also pass on Windows, Linux and Intel macOS at 52445f13. See the
[0.20.30 qualification record](WIO_0_20_30_RELEASE_CHECKLIST.md).

The external [WioWindow candidate](https://github.com/tynes0/wio-window/pull/1)
qualified four hidden real-desktop programs and static library production on
both backends using an isolated installed development toolchain. Raw application
stdout/stderr and exit codes matched. That earlier development receipt included
the then-open KI-037 suffix; the final 0.20.30 package separately passes exact
console-byte checks and installed OpenGL/static-library acceptance on both
backends. Portable mocks do not qualify desktop hardware on other platforms.

### KI-039 — Temporary Result retains object payload past lexical release (fixed in 0.20.30)

Found during WioWindow qualification on Windows, 2026-12-11, using 0.20.29.
An object returned by `Result<Object>` factory and extracted with `?()` or `!()`
was retained by the temporary wrapper, which had no explicit WIR release.
Its last physical VM storage release skipped the Wio destructor. Direct object
construction worked; a window factory therefore appeared to leak its native
record while the isolated object factory also reported zero destructor calls.
`releases/0.20.30` emits an explicit wrapper release after acquiring the payload.
`tests/result_factory_cleanup.wio` covers unwrap, propagation, retained aliases,
error cleanup and repeated creation. The regression passes locally in native
and VM; the real WioWindow lifecycle fixture also passes in native and VM.
The closure set passes on Windows, Linux and Intel macOS at 52445f13. This
fix is not part of the older published 0.20.29 toolchain.

### KI-038 — Prefix unary expression misparses forced Result call (fixed in 0.20.30)

Found during WioWindow qualification on Windows, 2026-12-11, using 0.20.29.
`not Truth!()` incorrectly parsed as a call on a negated callable. Generic and
propagating postfix calls already took precedence, but non-generic `!()` did not.
`releases/0.20.30` treats both Result call suffixes as postfix operations before
binary precedence. `tests/result_call_prefix_precedence.wio` covers keyword and
symbol logical-not, numeric negation, member/generic calls, nested prefixes,
propagation and surrounding binary expressions. The native and VM regressions pass
locally and in the three-platform 0.20.30 closure set. This is scoped
qualification, not a full-suite pass.

### KI-037 — Windows redirected PrintLine emits an extra carriage return (fixed in 0.20.30)

Observed on Windows during 0.20.29 CLI qualification, 2026-12-11.
`tests/parity/console_line_endings.wio` writes one `PrintLine!("line")` and
one `Print!("raw\n")`. Direct native executables built with both the published
0.20.28 compiler and the 0.20.29 candidate, using the same unchanged runtime,
produce `b"line\r\r\nraw\r\n"` under redirected stdout. This comparison
isolates the observation from CLI capture/argument forwarding but does not
establish the exact runtime root cause or qualify VM/other platforms.

The 0.20.30 candidate writes exact UTF-8 bytes for redirected Windows FILE-backed
console output without changing the host CRT descriptor mode, flushing earlier
buffered host stdio under its FILE lock. The default newline remains CR-LF on
Windows; an explicit raw LF stays LF. This removes the duplicate CR rather than
normalizing captured output. The original reproducer and stderr/custom-byte/
host-mode tests remain required. Console private-header dependencies are also
tracked by the backend archive so a warm build cannot retain an old writer.
Heavy output batching/throughput work remains in the native optimization pass;
correctness is not a claim that the console transport is fully optimized.

Exact stdout/stderr gates pass in native and VM on Windows/Linux/Intel macOS
at 52445f13. The isolated installed Windows package also preserves the raw
bytes on both backends. See the closure checklist for qualification boundaries.

### KI-036 — VM borrowed nullable opaque result rejects its ABI value (fixed in 0.20.30)

Observed during 0.20.28 qualification on Windows, 2026-12-10. The existing
`tests/vm_native_free_borrow.wio` fixture succeeds as native C++ but its VM
`PointerBorrow(ref opaque?) -> ref opaque?` call fails with WVM1222:
`wio.native: Wio ABI value contract mismatch`. The identical fixture also fails
with the published 0.20.27 compiler and current unchanged runtime headers, so
this is not evidence of a declaration/system regression introduced in 0.20.28.
This comparison does not qualify other platforms or an older installed SDK.

The 0.20.30 candidate preserves the separate declared-place and opaque payload
IDs when revalidating returned aliases against the live frame. It does not relax
wire identity, mutability, expiry or caller-root checks. The original fixture
now prints `native-free-borrow-ok:30` in VM, extended with ref/view, initial null
and later rebind cases. Its existing forged-result and expired-root host gates
remain unchanged. Cross-platform/native final qualification is recorded in the
0.20.30 checklist: the original native/VM/forged/expired-root gate and the
new distinct-wire-ID unit pass on all three closure platforms at 52445f13.
This evidence must not be inferred from the earlier KI-015 acceptance.

### KI-035 — Withheld 0.20.23 Windows compiler candidate (security review)

Defender detected `Trojan:Win32/Bearfoos.A!ml` in the 0.20.23 candidate compiler
with definitions `1.463.599.0`. The affected executable's SHA-256 is
`06f75d645004fe74655907474a477342ce89e263e420b087f16137c9498c3f73`.
It was withheld from publication and submitted to Microsoft for review.
On 2026-12-05 the vendor status is In progress and final determination Pending;
the current scan column reports No malware detected with definitions 1.463.604.0.
This is not a final false-positive determination.
No antivirus exclusion, quarantine restoration or protection disablement is
part of the release procedure.

The owner approved carrying the source fixes into 0.20.24 and skipping a
separate public core 0.20.23 release. This does not clear the flagged binary or
waive fresh security and installed-package acceptance for the successor.
Do not distribute the withheld executable under another version label.

## Reference-program findings

Documentation renewal on **2026-11-29**, using the unchanged 0.20.8 compiler
and VM, adds KI-021 through KI-030. It checks only new reference programs, not a
full compiler suite. Older issue evidence retains its original scope.

### KI-021 — tuple Make concrete pack return mismatch (fixed in 0.20.15)

`std::tuple::Make<i32, string>(42, "Wio")` fails Wio analysis: expected
`Tuple<i32, string>`, got `Tuple<Args...>` at `std/tuple.wio:50`.
Direct `std::tuple::Tuple<i32, string>(42, "Wio")` is the documented workaround
and passes frontend analysis. This is not a native-versus-VM runtime claim;
analysis rejects before either backend. Concrete generic body revalidation now
compares both return types under the same bindings, while keeping symbolic AST
annotations intact for later specialization. Forwarded symbolic packs retain
their identity instead of becoming empty packs. Wrong concrete returns remain
errors. Native/VM regressions cover explicit/inferred and forwarded heterogeneous
packs with two or more elements. KI-032 subsequently extends the qualified
dispatch surface to singleton and empty packs in 0.20.18.

### KI-022 — resource Owned example fails in VM (fixed in 0.20.13)

The new `docs/reference/examples/resource.wio` constructs `MakeOwned<i32>`,
calls `Dispose` twice and verifies one close. Native exits 0. The current VM
fails with **WVM1042: Store requires an initialized mutable place**. This also
reproduces in an isolated resource-only runtime test, not just the all-std batch.
Originally observed on Windows with unchanged 0.20.8 implementation, and
reproduced on 0.20.12 before this fix. The failing operation is replacement of
the constructor's `closer` field: the VM treated a default function value as an
uninitialized VM slot. Default function values now use an initialized, unbound
callable; Store/Replace/PlaceInit initialization and mutability checks remain
unchanged. This does not make an unbound callable invocable or nullable.

The original example now exits 0. Source-level native/VM parity regressions
cover explicit/idempotent Dispose, last-alias destruction, Borrow, Release,
early-return cleanup, captured closers, primitive/string/component payloads,
and a global Owned initializer with mutable global callback counters. A
raw-codec VM test covers default callables, persistent global replacement,
explicit unbound invocation failure and preservation of invalid-store guards.
The stale KI-022 API development markers are removed; other KI markers remain.

### KI-023 — array Get Option result fails in VM (fixed in 0.20.14)

The built-in example containing `values.Get(0usize).Value()` succeeds natively
but fails on the current Windows VM with **WVM1161: Dynamic dispatch requires
a live object receiver**. It reproduces in the isolated built-ins program.
`docs/reference/known-issues/array-get.wio` preserves the reduced source for
future triage; the exact reduced file is not separately runtime-qualified yet.
The VM grouped Get with strict At and returned a raw element, losing the
concrete Option object identity required by virtual Value/IsSome/IsNone calls.
For canonical Option results, Get now creates Some/None storage, including
empty/large/out-of-range indices, and preserves payload value copies versus
object identity. Strict At and ArrayGet retain their bounds errors. Existing
raw-result bytecode Get behavior remains compatible; no bytecode/ABI change.
Native/VM source regression coverage includes fixed/dynamic arrays, strings,
components, nested arrays, objects, nullable object values and callables, plus
payload lifetime after the array ends. Raw-codec tests cover canonical layout,
missing indices and unchanged strict bounds errors. The stale built-in marker
is removed. This does not close the independent chained-object cleanup gap
recorded as KI-031; binding an object payload before member access avoids that
separate unqualified path. The Result-first API transition remains 0.21 work.

### KI-024 — tuple access intrinsic is unavailable in VM (fixed in 0.20.15)

`docs/reference/examples/tuple.wio` uses the direct concrete Tuple constructor
and indexed access, avoiding KI-021's Make helper. It exits 0 natively, but the
current Windows VM fails with **WVM1036: Opcode is not implemented by this VM
runtime slice: IntrinsicCall**. An isolated tuple-only run reproduces it.
The VM now implements concrete pack storage defaults, construction/copy, size,
typed element reads and mutable/view projections. Owned operands move into pack
storage; later cleanup observes the proper moved-from state. Component place
writes transfer their owned SSA storage and borrowed component/pack loads do not
retain hidden ownership claims. Source regressions compare destructor order and
counts, not just exit codes. Raw-codec tests preserve bounds and readonly-write
rejections. This closes the observed two-element example and qualified larger
packs, not all short/empty Tuple APIs or native/SDK tuple marshalling; see KI-032.

### KI-032 — singleton Tuple dispatch includes unavailable pack members (fixed in 0.20.18)

`docs/reference/known-issues/tuple-short-pack.wio` passes frontend analysis with
the KI-021 fix, but native emission rejects canonical dispatch for the one-element
`Tuple<i32>` with WCPP1212. `Second` and `ReplaceSecond` still expose out-of-range
pack types in the fully materialized object method table, even though the program
only calls `First`. The original reproducer remains in the regression gate.

Concrete owner-pack specialization now excludes methods whose signature indexes
an absent element, without renumbering applicable slots or weakening interface
or canonical-dispatch validation. Reflection drops the same unavailable methods.
Direct member access and overload selection reject those signatures in frontend
analysis. Empty packs retain concrete identity through binding/substitution and
zero-operand Array construction is accepted only for concrete empty pack storage.
The native emitter handles that construction without reading a nonexistent
receiver. VM construction distinguishes a singleton payload from copying storage
using its declared operand type and concrete shape, not its runtime Array kind.

Native/VM source regressions cover empty/singleton direct constructors, Make,
inference, forwarding, Set/Replace, custom generic pack owners, overloaded and
nested signatures, array payloads and exactly-once object destruction. IR tests
check retained slot identities, reflection, and malformed empty construction;
raw VM tests retain bounds/readonly/shape failures and exercise scalar, array and
nested-pack payloads. This is not full native/SDK tuple marshalling closure or a
claim that bound instance-method values work; the latter is KI-033.

### KI-033 — bound generic-owner method value is not lowered (0.20.24 delivery)

Discovered on 2026-12-03 while qualifying KI-032. The retained
`docs/reference/known-issues/bound-method-value.wio` assigns `single.First` to
`fn() -> i32`. Analysis accepts it, but Typed WIR verification reports WIR1445:
the function reference does not pin a matching callable declaration. The
published 0.20.17 compiler reproduces the same failure, so this is not introduced
by 0.20.18. Normal `single.First()` invocation is qualified separately. Capturing
an instance receiver in a callable value needs its own lowering/ownership fix;
it remains an actual 0.20.x follow-up, not a passing short-pack test or a removed
reproducer.

The 0.20.23 candidate lowers object/interface instance method values as typed
receiver-owning closures with canonical dispatch slots, contextual overload
signatures and concrete generic-owner identity. The retained original source
and `tests/parity/bound_methods.wio` cover escaping/copying/replacing the callable,
shared receiver identity, arguments/results and exactly-once object destruction.
The combined focused gate passed on Windows, Linux and Intel macOS; this is not blanket support for every
intrinsic/extension/native callback shape.

### KI-025 — guarded nullable callable body is rejected (fixed in 0.20.16)

`docs/reference/known-issues/nullable-compound-callable.wio` checks a nullable
object and nullable callable with `if (first != null and transform != null)`
then invokes the callable in the body. Standalone `wio file check` on Windows
0.20.8 rejects line 17 with **Called expression is not a function or struct**.
This is a frontend failure before backend execution, not a native/VM runtime
divergence. The same shape first failed in the new documentation batch.
The analyzer only extracted facts from a single direct null comparison; the
facts proved by nested logical conditions were not available to the body. A
shared nullable-flow helper now computes separate true/false guarantees with
short-circuit ordering, union on conjunction-success and intersection at
alternative paths. If/else, early-return guards, conditional expressions and
while bodies use the same rules. Branch/loop writes must not resurrect stale
facts; calls conservatively invalidate mutable/global proofs. Rechecking a
declared nullable cell remains legal after narrowing. Native/VM fixtures cover
direct/nested/reversed checks, not, and/or, ternaries, loops, absent values and
skipped callbacks. Negative fixtures retain reassignment, unsafe disjunction,
branch/loop writes and effectful-call rejection. This is not whole-program alias
analysis, concurrency safety or proof that an independently destroyed native
peer is still alive. Use a stable local snapshot or recheck after arbitrary calls.

### KI-026 — integer fit wraps in VM instead of native saturation (fixed in 0.20.12)

The new numbers chapter exits 0 natively and 1 in VM on Windows 0.20.8.
`docs/reference/known-issues/numeric-fit.wio` prints an isolated diagnostic:
native produces **saturated=127; nonnegative=0; whole=3**; VM produces
**saturated=-12; nonnegative=4294967291; whole=3**. Inputs are i64 500 fitted
to i8, i32 -5 fitted to u32, and f64 3.75 fitted to i32. Both diagnostic runners
exit 0 deliberately to expose all three values; that exit status is not a
parity assertion.

The VM ignored the encoded NumericFit conversion kind and performed bit
truncation instead. Numeric fit now uses the same `wio::FitNumeric` helper as
generated native C++. The helper also protects floating-to-i64/u64 boundary
casts on toolchains where long double has double precision, and treats Wio
char as an unsigned byte independent of C++ char signedness. NumericWiden
remains a separate path. The reduced diagnostic now prints **127; 0; 3** on
both backends. `wio_vm_numeric_fit` covers 653 finite conversion cases through
the real bytecode codec; `wio_vm_parity_numeric_fit` compiles and executes the
same Wio boundary/signedness program on both backends. The future separate
cast operator and full non-finite contract remain outside this fix.

### KI-027 — recoverable cancellation recipe fails in VM (fixed in 0.20.20)

The second complete program in `docs/en/async-patterns.md` uses a pre-cancelled
CancellationSource, TryWithCancellation and Block. Native exits 0; an isolated
VM-only run fails with **WVM1036: unsupported IntrinsicCall** on Windows 0.20.8.
The retained original source is `reference/known-issues/recoverable-cancellation.wio`.
Reproduction on 0.20.19 identifies the missing **AsyncTask Block** intrinsic.
Adding Block also exposes a shutdown deadlock: a native completion worker can
need the VM execution gate while ShutdownRuntime joins it under that same gate.
Recursive eager coroutine/callback entry means unlocking one recursive level
does not reliably permit completion.

Block now waits with the full current-thread execution claim suspended and
restores it on both success and exception. Native task/callback-capable boundaries
use the same scoped mechanism; after entering a native task runtime, subsequent
native calls can also drain/join its outstanding completion work. Producer-task
waits go through the main-executor pump rather than a bare blocking wait. Block
copies value payloads without consuming the task and preserves fault/cancellation
diagnostics. Recursion accounting lives in the mutex itself, under its existing
lock, with no TLS container or heap allocation; static VM owners can still shut
down after main-thread TLS teardown. The original recipe and additional pre-cancel/pending/ready/void,
nested Block, component/array snapshot and exactly-once cleanup cases have
native/VM gates. This is not a Result-first API migration or a claim that every
task member intrinsic is implemented; see KI-034.

### KI-034 — VM task member status/control surface remains incomplete (0.20.24 delivery)

`reference/known-issues/task-member-status.wio` uses `Ready().IsReady()` after
an immediately completing async function. Bytecode compilation succeeds, but
the VM raises **WVM1036: unsupported IntrinsicCall**. This is independent of
the KI-027 Block recipe and remains assigned to 0.20.x. The VM's AsyncTask
intrinsic family previously had no handler; 0.20.20 adds Block, not the whole
status/control surface. Free functions in `std::async` already have distinct
native task-source paths. Audit all member selectors against their native
contracts (including fault/cancellation status, deadlines and payload types)
before claiming complete parity; accepting a source file is not runtime support.

The 0.20.23 candidate implements all currently resolved AsyncTask member
selectors: Start, Cancel, IsReady, IsCancelled, IsFaulted, WaitFor, Block, Poll,
Within, CancelAfter and Detach. Deadline tasks use the existing shared timer
queue, weak completion waiters and one terminal publication rather than a new
thread per deadline. Blocking waits release the recursive execution gate and
pump main-affine work. Poll/Within keep concrete Option/status storage and
value snapshots. Native Faulted excludes cancellation's internal unwind
exception so the public cancellation/fault observations agree with the VM.
Native/VM source parity, raw bytecode malformed/terminal/deadline cases and affected
ownership/coroutine consumers passed the combined focused gate on Windows,
Linux and Intel macOS (33/33 per platform, CI run 47391973566, source f848ac7b).
The same local Windows gate passed 33/33 in 779.90 seconds. This does
not migrate the std API to Result or change bytecode/native ABI encoding.

### KI-028 — narrowed nullable direct field access fails WIR (fixed in 0.20.16)

`docs/reference/known-issues/nullable-field.wio` returns early on null, then
reads a public i32 field of the remaining object. Direct compilation on Windows
0.20.8 fails at line 14 with **WIR1430: Typed WIR place initialization requires
a reference place and a matching value** before a native executable is built.
The field-place builder used the raw nullable SSA value despite the narrowed
AST receiver type, then entered the temporary-materialization fallback even
after obtaining a valid object handle. It now explicitly adapts the receiver
to its proven readable type and does not evaluate a valid handle again. The
existing temporary-owner anchor is retained so projection lifetime does not
depend on an unowned SSA handle surviving the read.
Native/VM regressions cover the original guard, direct field reads/writes,
compound updates, null early returns and exactly-once evaluation of a function
returning an object receiver. Verifier matching, source visibility and readonly
checks are not relaxed. KI-031's independent Some object-return cleanup source
remains a separate acceptance case; fixing receiver evaluation is not by itself
a claim that every chained return cleanup path is qualified.

### KI-029 — array pattern recipe raises VM bounds failure (fixed in 0.20.21)

The second complete program in `docs/en/patterns.md` matches `[left, right]`
with a guard, `[only]`, and a fallback, then tests two-element, single-element,
empty and guard-failing inputs. Native exits 0; isolated Windows 0.20.8 VM
execution raises **WVM1054: Array index is invalid or outside the array bounds**.
The VM interpreted the one-operand, immediate-index `ArrayElement` instruction
as a two-operand dynamic `ArrayGet`. The patch separates these execution paths
without changing bytecode encoding or removing bounds checks. The exact recipe
is retained in `docs/reference/known-issues/array-pattern.wio`.

Expanded qualification also corrected array binding types to follow the canonical
WIR subject (including generic T), made binding copies arm-local places, and
added guard-failure, arm-exit and early-return cleanup for owned match subjects.
Array construction now copies component values consistently in both backends;
the C++ backend avoids initializer-list-only extra component copies/destructors.
Selected source parity and bytecode gates cover empty/short/exact/long inputs,
guards, fallback, generic strings/text/components/nested arrays, shared object
identity and cleanup. These are scoped gates, not full-suite qualification.

### KI-030 — combined behavioral pipeline is skipped in VM (fixed in 0.20.22)

The second complete program in `docs/en/attribute-recipes.md` combines Around,
Pre and Post processors around a unit-returning Work function. On Windows 0.20.8
native prints **around>pre>body>post>exit** and exits 0. The isolated VM recipe
prints only **body>** and exits 1. Bytecode already retained the processor
metadata, but VM invocation did not execute it. The original program is retained
in `docs/reference/known-issues/attribute-pipeline.wio` and now passes both backends.

VM invocation now constructs per-call processor objects, executes ordered Pre,
reverse Post/Finally and nested synchronous Around, and destroys processors in
reverse construction order. Function values and typed method receivers use the
same entry path. Proceed is invocation-local and at-most-once; malformed repeated
calls fail with WVM1251. Reusable dispatch slots carry retained invocation tokens;
a stale copied capability cannot acquire a later invocation, and long-running
modules do not consume a monotonically growing lifetime identity counter.
Async frame state preserves processors across suspension,
completion, failure and cancellation. Async Around remains rejected, as natively.
Skipped-body paths preserve native parameter/processor cleanup order and current
0.20 guard semantics. Instruction and frame budgets include nested pipeline work;
bounded emergency cleanup fuel remains available after instruction exhaustion.
The retained recipe, existing accepted/rejected sources, expanded native/VM
parity programs and raw bytecode safety gates qualify this patch, not the full suite.

### KI-031 — chained object-return temporary skips VM destructor (fixed in 0.20.16)

Found while qualifying 0.20.14 on Windows. The isolated
`docs/reference/known-issues/object-return-chain-cleanup.wio` uses Some, not Get:
native prints **drops=1** and exits 0; VM prints **drops=0** and exits 1.
The `owner.Value().value` chain produces two Value calls in the observed WIR;
one returned object temporary has no explicit release. Native C++ RAII cleans
it up, but normal VM frame teardown does not run its Wio destructor. The exact
general scope is not established; this is not a claim that all method returns
or all Option operations fail. The same chain through array Get exposed it.
Binding the payload first (`let payload = owner.Value();`) passes the qualified
array lifetime regression. The KI-028 receiver fix now reuses the already
computed value when materializing the temporary owner; it no longer creates
the unreleased first result. The original source is retained and now prints
**drops=1** on VM as well as native. Dedicated differential cases also cover
direct returned objects, nested owner/child fields and function-value receivers,
with exact constructor-call and destructor counts. Previous array Get and tuple
lifetime regressions remain required. This closes the observed field-chain
defect, not every possible native borrowed-return, async or callback lifetime.

## How to read this register

- **Defect**: an observed failure or a documented implementation/performance
  problem. Historical measurements are identified explicitly.
- **Limitation**: intentionally unsupported or bounded behavior, not proof that
  a supported program is broken.
- **Contract gap**: an accepted target differs from today's implementation.
- **Qualification gap**: behavior exists, but the required evidence is missing.
- **Deferred feature**: unfinished product work; not automatically a v1 blocker.

Priorities are proposed triage priorities: **P1** correctness, major performance
or accepted release-contract work; **P2** bounded limitations/qualification;
**P3** broader deferred capabilities. No newly confirmed P0 is asserted here.
Register IDs below are documentation tracking IDs, **not compiler error codes**.
The future unified normative diagnostic registry remains a separate task.
The current source-derived [error/status code reference](WIO_ERROR_CODES.md)
is available now; it does not assign IDs to legacy uncoded diagnostics or
implement the future structured diagnostic registry.

## 1. Defects and observed implementation problems

### KI-001 — Inferred-array generic calls produced WIR1422 (closed)

Fixed by the current inferred-container-copy change. The builder now emits
owned Copy/CopyValue materialization instead of a numeric Convert; literal SSA
types stay intact. Type-kind equality alone is no longer numeric compatibility.
Typed/Lowered/bytecode verification rejects forged element identities and
retains strict numeric-conversion rejection. The two new Windows gates passed
2/2 in 15.03 seconds; no old suite or local Linux run is claimed.

The reproducer below is retained as historical evidence, not an open bug.

Observed during the Any identity qualification at the baseline revision. The
generic/native array calls followed by an Any cast fail Typed WIR verification
with `WIR1422: Typed WIR numeric conversion requires one numeric operand and a
numeric result`. Semantic analysis accepts the array call. The exact inference/
contextual-typing cause was the builder's nonnumeric same-kind conversion
fallback. The verifier was not weakened to accept nonnumeric conversion.

The failing forms were:

```wio
fn Box<T>(value: T[]) -> any { return value; }

// Native declaration uses a C++ template and Instantiate(i32[]).
[Native, CppName(vm_any_array_identity::Echo), Instantiate(i32[])]
fn Echo<T>(value: T) -> T;

let inferred = [3, 5, 7];
let generic = Identity(Box(inferred)) fit i32[];
let echoed: any = Echo<i32[]>(inferred);
let restored = Identity(echoed) fit i32[];
```

This excerpt is a reproducer fragment, not a standalone program; `Identity`,
native headers and Entry are supplied by the
[focused fixture](../tests/vm_native_any_array_identity.wio). Replace its
explicit dynamic-array arguments with the forms above to reproduce the failure.
Explicit dynamic `i32[]` arguments passed that fixture. Inferred/direct/nested
arrays boxed directly as Any now work; that separate identity bug is fixed.

The new [inferred-call fixture](../tests/wir_inferred_array_calls.wio) and
[copy verifier](../tests/wir_inferred_array_calls_test.cpp) cover that closure.

### KI-002 — Growing StringBuilder appends repeatedly copy the prefix (P1)

At the original snapshot, `StringBuilder.AppendLine` in [std/builders.wio](../std/builders.wio) used
`self.value += value + "\n"`. The
[Mandelbrot audit](WIO_MANDELBROT_PERFORMANCE_AUDIT.md) confirmed generated
full-prefix string addition/replacement rather than capacity-preserving append.
Accumulated copying is quadratic for the measured fixed-size-line workload.
That snapshot had no independently optimized backing buffer contract.

2026-10-15 partial closure: the [builder/std slice](WIO_STD_BUILDERS_CONSOLIDATION.md)
switches append/line/clear to in-place capacity-preserving operations, adds a
reserve hint and removes the VM string intrinsic's prefix copy. Native/VM
snapshot, self-append and failure cases have new focused gates. The paired append
benchmark is substantially faster, but managed parameter/temporary allocations
and the C++ performance gap remain. Direct numeric-to-builder append and ordinary
string `+=` remain open; this is not full performance-budget closure.

The next [closed string-storage slice](WIO_MANAGED_STRING_OPTIMIZATION.md)
removes two further allocations per measured append: previous 90,020 to 30,020
calls, paired median 5.095 to 3.221 ms. The remaining gap is still 5.84x C++ in
that fresh append session; neither the full-output timings below nor the final
native performance budget are requalified by that smaller benchmark.

The historical full-output Wio runs at the audited revision timed out after
300 seconds, even with `-O2`; those are lower bounds, not exact execution times.
Those are historical timings, not current runtime claims. ByteWriter/ByteBuffer and binary
file output exist, but switching formats is not a fix for builder growth.
The fresh native full P3 follow-up now completes in 247.528 ms median wall time
with the exact image hash, versus C++ 55.233 ms. Remaining managed/temp/formatting
cost and the 4.48x wall-time gap belong to that earlier revision/session; see the
linked std report. The [subsequent interpolation report](WIO_INTEGER_INTERPOLATION_OPTIMIZATION.md)
records fresh native 128.437 ms, paired saved-full-snapshot 250.618 ms and Release
VM 20.5356141 s, all with the same image hash. Native decimal formatting improves
without claiming direct builder numeric append, arbitrary argument-copy elision
or the overall performance budget is complete. The VM row is one observation,
not an already optimized runtime or a statistically qualified median.

The [general string fast-path slice](WIO_NATIVE_STRING_FAST_PATHS.md) removes
the extra owned stringify temporary and extends local observing-copy proofs.
Its long-string workload is 19.30% less measured time with 60,020 to 30,020
allocation calls; Mandelbrot is effectively unchanged in a balanced recheck.
These are different cases. Owning argument traffic, numeric-to-builder fusion
and broader native/VM budgets remain open; do not extrapolate one case's gain.

Close with amortized-linear append/reserve/clear/numeric formatting, explicit
finalization costs, self/aliased append correctness and native/VM measurements.

### KI-003 — Non-escaping scalar places incur avoidable runtime machinery (P1)

The audited compute-only Mandelbrot kernel was **35.03x** slower than equivalent
C++ at matching `-O2`, with checksum equivalence. The audited generated kernel
allocated a heap-backed Place for inner-loop `xtemp`; optimized assembly still
contained allocation calls. This is a workload-specific historical result,
not a current universal speed ratio.

2026-10-15 bounded scalar closure: [the scalar slice](WIO_NATIVE_SCALAR_OPTIMIZATION.md)
qualifies closed primitive stack/SSA promotion, initialization checks and direct
synchronous CFG emission. Its paired compute kernel is 33.44x faster than the
original with 1.027x C++ median time; the allocation probe and three-platform
correctness gates pass. General managed/escaping Place storage, optional owned
temporaries, coroutine frames and broader performance budgets remain open. Source
`Option<T>`/nullable semantics must not be confused with compiler-internal
initialization state, or removed to optimize it.

Close against the [checksum-qualified benchmark](../tests/performance/mandelbrot_compute/README.md),
allocation/assembly inspection and separately measured Debug/Release budgets.

### KI-004 — Generated C++ size/build scalability remains excessive (P1)

The historical full Mandelbrot source generated 2,664,592 bytes / 53,278 lines;
even its import-free compute fixture generated 37,446 bytes / 932 lines.
These figures belong to the audit revision, not every current program.

Native-only bridge selection now removes unreachable Wio bodies from the VM's
C++ producer: its synthetic gate recorded a 51.3% source reduction. It does not
finish executable capability pruning, header minimization, PCH, canonical
dependency sharding, native-object caching or build-time/memory budgets.
See [backend item 9](../TODOLIST.md) and [performance requirements](WIO_PERFORMANCE.md).

Close when trivial programs and real workloads have enforced generated-size,
cold/warm/incremental build, binary-size and runtime budgets on supported hosts.

### KI-005 — Older normative-looking docs contradict accepted v1 decisions (0.20.30 documentation correction)

The original [WIO_V1_FREEZE.md](WIO_V1_FREEZE.md) snapshot described automatic
Option-returning retrieval and postfix `with` as canonical native attachment. The newer
[surface-consolidation plan](WIO_V1_SURFACE_CONSOLIDATION_PLAN.md) explicitly
requires Result-first standard retrieval and bracket-only attachment before v1.
0.20.30 correction aligns those intended-v1 claims, explicit dereference,
loop/while migration and bounded compile-time policy with the accepted decision
record. Executor-backed I/O is distinguished from pending native completion
backends. These are documentation corrections, not completed 0.21.x migrations.

Some plans still describe old release states/version examples. Historical
versioned notes should remain history, but current guides must distinguish
implemented behavior, accepted pending migration and deferred capabilities.
Use the later consolidation/decision record for intent; it is not implemented
merely because it is approved. Current source/reference metadata and the intended
v1 snapshot are now explicitly separated. Performance KI-002/003/004 and later
SDK/tooling qualification stay in their accepted release families.

### KI-006 — Escaping local ref capture reaches an expired cell (source escape boundary fixed in 0.20.19)

The original returned-local-string reproducer now fails semantic analysis with
`Cannot return a callable borrowing local 'value'`, before either backend runs.
The source validator tracks capture snapshots, local ref/view aliases, callback
aliases, branch joins, nested captures, direct callable forwarding and known
aggregate construction. A known borrowed callback cannot be returned from its
owner activation or assigned to global/outer lexical storage. Replacing a local
callback with an owning callback before returning it remains valid.

Owning string/component captures, retained object/self captures and synchronous
borrowed invocation inside the owner's scope remain valid. Loading an owning
component copy through a ref does not turn that copy into a borrowed callback.
Caller-supplied borrows do not become owners: a returned callback borrowing one
is only usable while the caller's target is alive. A static/global target is
not function-local storage.

This is an **intraprocedural source escape diagnostic**, not complete lifetime
inference. Arbitrary callee retention, aliased heap-field writes, container
mutation hidden behind methods, native retention and every possible loop/alias
flow are not proven by it. A successful check is not a lifetime certificate for
those patterns. Existing ownership/native callback restrictions still apply;
the complete lifetime matrix remains a v1 acceptance item. No local lifetime is
extended and no ref capture is silently promoted to ownership. Qualification
also exposed VM callable SSA claims surviving lexical scope cleanup. Owned
callable place writes now transfer their SSA claim, borrowed callable loads do
not add an owning claim, and replacement releases captured resources through
the normal destructor path. Self-assignment retains its source before release.
Native/runtime/SDK representations and ABI versions are unchanged.

Historical discovery (the following describes the pre-fix compiler):

2026-10-15 Windows Debug host / native generated `-O0` reproducer:
[escaped_string_borrow.wio](../tests/known_issues/escaped_string_borrow.wio).
Analysis accepts a returned lambda holding a ref to a function-local string;
invoking it after the function returns fails with `read from uninitialized Wio
place` (unhandled runtime exception, process exit 1). There is no dedicated
early lifetime diagnostic in this case.

The generated reproducer contains no `InlinePlace<std::string>` instantiation:
the borrow forces the preserved full Place path. Function cleanup clears that
cell, and the retained closure's subsequent read is rejected. This is not
evidence of memory corruption or a new inline-storage regression, nor a promise
that capturing a ref extends its owner's lifetime. The lambda capture contract
retains ordinary borrow restrictions.

Use an owning value capture, or consume the borrowed lambda before its owner
scope ends. The new managed-storage gate qualifies those two valid cases
separately. Freeze/qualify the escaping-local-borrow rejection boundary and add
an actionable early diagnostic (or explicitly document a checked-runtime-only
boundary); do not silently extend local lifetimes to hide the failure. No fix
or cross-platform reproduction was claimed by that scoped optimization.

### KI-007 — Borrowed string LHS across a mutating RHS (fixed in 0.19 candidate)

The builder now materializes a borrowed managed LHS before evaluating a
side-effecting binary RHS; pure RHS expressions remain borrow-only. The new
[release fixture](../tests/release_019/semantics.wio) passed native O0/O2 and
full/pruned VM producers locally, covering strings, text, field/index operands,
alias snapshots and chained evaluation. The former N02 compatibility fixture
now expects `"originaltail"` and requires VM parity. This is not a change to
explicit ref/view observation or compound-assignment destination-place rules.
Cross-platform candidate CI remains a separate release gate.

**Historical discovery retained below; its open-state wording and old expected
fallback describe the earlier snapshot, not the corrected candidate.**

Confirmed by the new N02 tests on 2026-10-16. For
`value = value + Change(ref value)`, starting with `"original"`, where Change
assigns `"changed"` and returns `"tail"`, current native O0/O2 yields
`"changedtail"`; the VM yields `"originaltail"`. Native keeps a borrowed LHS
until the addition, whereas VM materializes a snapshot. This was already noted
in the first local-append investigation; it is not introduced by concat reuse.

Use `let snapshot = value; value = snapshot + Change(ref value);` to request the
same owning-snapshot behavior on both. The optimizer must not cross the call or
silently settle the language contract. Freeze evaluation/materialization rules
and align native/VM in a dedicated correctness fix before v1. This is an open
backend parity defect, not an intentionally supported difference.

The [native compatibility fixture](../tests/performance/concat_reuse/barrier.wio)
locks the unchanged fallback. Shared [N02 semantics](../tests/performance/concat_reuse/semantics.wio)
use an explicit snapshot. The first failing cross-backend test was retained in
the local `build/n02-concat-semantics/` evidence, not hidden as a parity success.

### KI-008 — Display formatting parity (implementation fixed; qualification tracked separately)

The [N03 closure](WIO_N03_CLOSURE.md) implements the remaining supported display
paths: object-containing/nested containers, synchronous hooks in async callers,
concrete generic owners, native ToString declarations and native POD formatter
thunks. POD view signatures and the no-destructor owned-copy verifier protocol
are corrected. Current gates require positive VM output where older gates below
expected WVM1062. Platform CI and N14 performance acceptance are separate; this
does not claim that every possible type is implicitly formattable.

The contract is a public unambiguous synchronous zero-argument string-returning
hook. Async hooks must be awaited explicitly; open generic declarations are not
executable runtime values. Other external-member/indirect-native dispatch is not
silently implemented by the formatting adapter. Historical discovery follows.

The N03 baseline on 2026-10-17 exposed WVM1062 for builtin f64 array
interpolation. VM scalar floating interpolation also used shortest output where
native uses defaultfloat precision 6; VM chars lacked their declared type hint.
Native C++ negative-zero constants could be emitted as integer `-0`, losing the
sign when converted to double. The N03 formatting slice corrects those builtin
paths with typed, bounded array/dictionary formatting and shared scalar helpers.

**Scalar slice fixed:** synchronous scalar public zero-argument ToString calls
are now materialized as ordinary WIR virtual/interface calls, including concrete
generic std::ToString callers, view receivers and temporary objects. Evaluation
and hook order have shared native O0/O2 + VM coverage.

**Earlier scalar-slice bounds:** object-containing containers, async/coroutine
contexts and native/generic-owner declarations were not enabled by that slice.
Its object-array WVM1062 negatives remain in historical evidence. The closure
now uses shared WIR traversal/call lowering, not arbitrary callbacks inside the
low-level builtin formatter, and the regression gates require successful output.

Native POD components relying on C++ `operator<<` originally had no declared VM
formatter thunk and failed WVM1062. The closure registers that thunk and tests
scalar/view/array paths, counted affixes, independent snapshots and translated
exceptions in both backends. Old failed benchmark samples remain missing VM
observations, not zero timings or speedup denominators. See
[the fixture](../tests/performance/generated_stream/README.md).

See [the scalar call-lowering report](WIO_FORMATTING_CALL_LOWERING.md) for the
implemented bounds and retained failure evidence.

See [the new fixtures](../tests/performance/formatting/README.md). The failed
baseline and initial failing user-hook test remain visible in the saved evidence.
Nonfinite spellings retain each host's standard-stream behavior; do not assume a
universal cross-CRT spelling for every signaling/payload NaN.

### KI-009 — VM indirect native function values (fixed in 0.19 candidate)

Native declaration entries now delegate through a private per-machine plan to
canonical `NativeInvoke`. The new release gate passed native O0/O2 and
full/pruned VM producers for indirect scalar/string/void calls, counted NUL
strings, ref mutation, a native declaration passed back as a C++ callback and
translated failure. Host coverage verifies missing registration, wrong arity,
repeated entry and resource cleanup. Existing formatting/byte-borrow gates now
require success, not WVM1003. Unbound external declarations are still rejected.
Cross-platform CI and broader performance budgets are not inferred.

**Historical discovery retained below; it describes the old rejection path and
the original negative gate, not the corrected candidate or current gate.**

Found during the N03 native string transport tests on 2026-10-17 (working tree
based on `7633af4`, Windows x64). A native `fn Read(view string) -> usize` works
when called directly, but assigning it to `fn(view string) -> usize` and invoking
that value reaches WVM1003, even with the native bridge loaded. Native O0/O2
execute both forms correctly. `tests/performance/formatting_calls/borrow.wio`
isolates the indirect form behind the `indirect` process argument.

The unchanged VM frame-entry path rejects external functions before native
dispatch, whereas `NativeInvoke` resolves the registered binding. This pass does
not alter either VM path or claim indirect-call parity. The focused gate retains
the failed discovery and explicitly asserts this remaining boundary; direct VM
borrows, mutation and translated exceptions must still succeed. Workaround: call
the native declaration directly. Closure requires shared native dispatch for
indirect calls with argument/return marshalling, lifetime, callback and exception
tests, not removal of the external-function safety check.

### KI-010 — VM computed module globals (fixed in 0.19 candidate)

Global initializers now execute once per machine, in declaration order, on
first entry after native registration. The named io mode regression and
dependent string/text/scalar globals passed native O0/O2 and full/pruned VM
producers locally. Host tests passed lazy initialization, synchronous reentry,
eight concurrent first entries, cached failure and malformed initializer
rejection; the native bridge host gate passed partial-init/shutdown resource
cleanup exactly once. A foreign-thread initializer callback is included in the
final candidate gate. See [the runtime contract](WIO_VM_RUNTIME.md) for failure,
reentry and producer-global boundaries. Cross-platform release CI is pending.

**Historical discovery retained below; it describes the old default-only VM,
not the corrected candidate. Failed historical timing samples remain failed.**

Found during the N04 byte-I/O baseline on 2026-10-18/19 (Windows x64,
compiler sources based on `5db6595`). Passing `std::io::OpenReadBinary` to
`OpenRaw` works in native output but fails with VM WVM1222/`invalid_mode`.
The equivalent local flagset expression opens the same file correctly.
`tests/performance/byte_io/global_mode_repro.wio` isolates the named global
versus local expression comparison: its expected success exit is 0; the current
Release VM exits 17. The first byte-I/O session retains all 20 failed VM samples.

Bytecode contains a `$global.init::std_io::OpenReadBinary` function, but the VM
module setup installs default global storage without running its initializer.
This is a correctness defect, not an I/O performance result or a claim that all
constant expressions fail. Closure needs exactly-once initializer execution,
dependency/order and reentry rules, error/cleanup behavior and module lifecycle
tests, not a special case for this mode constant. N04 uses the explicit local
flagset in **both** matched before/after workloads; that workaround does not
close this issue or imply full native/VM parity.

### KI-011 — Thread-dependent global startup in full C++ DLL producers (fixed in 0.20.24 scope)

Release disposition (2026-11-26): the project owner accepted this documented
limitation for the interim 0.19 release, with the explicit post-load lifecycle
workaround below. This acceptance does not close the underlying architecture work.

Discovered on Windows during 0.19 preparation on 2026-11-25. A global initializer
which starts a thread and synchronously waits for a callback deadlocks while
loading a full C++ producer with `LoadLibrary`: its independent static globals
initialize under the Windows loader lock, before the worker can enter. The
initial new release gate hung at this boundary; it was stopped, not counted as
a success or performance observation.

This is consistent with Microsoft's documented restriction against thread
synchronization during loader-locked DLL initialization; see
[DLL best practices](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-best-practices).
No debugger stack capture is claimed by this bounded reproduction.

The 0.20.24 implementation replaces Wio globals in full shared producers with
constant-initialized, trivially destructible cells and an optional post-load
`WioGetModuleGlobalsApi` sidecar. Updated classic/canonical SDK and VM loaders
acquire it after OS loading, outside the native-library cache lock. Lease sharing,
reverse teardown and failed-initialization rollback are explicit. Raw loaders
must use the new sidecar; native executables/static archives keep their existing
startup behavior. Arbitrary foreign C++ static constructors are not covered.

Windows development qualification on 2026-12-05 passes the original
[callback fixture](../tests/release_019/callback_globals.wio) at O0/O2 through
both full and pruned producers, without the previous full-producer skip.
[The real SDK loader fixture](../tests/module_globals/verify.py) also verifies
metadata-only OS load, classic/canonical handle sharing, threaded initialization
and destruction, and rollback on initializer failure. Unit coverage checks
concurrent acquisition, recursive acquisition rejection and exactly-once release.
The implementation is `b81d1f82`. Cross-platform source qualification is recorded
in [the release checklist](WIO_0_20_24_RELEASE_CHECKLIST.md): 16 lifecycle/native
gates passed on Windows/Linux/Intel macOS in run 47432753869; the one installed
SDK artifact gate passed on all three in run 47434645461 after fixing a missing
CI build prerequisite. Installed Windows ZIP startup/teardown/rollback also
passed outside the checkout. This is scoped evidence, not full SDK parity or
a claim that foreign C++ dependency initializers have been transformed.

### KI-012 — Bare Windows process names fail PATH lookup (fixed in 0.19 candidate)

Package qualification found `process::Run("cmake", ...)` failing to launch even
though `WhichExecutable` and the shell found the installed executable. The
Windows implementation passed an unresolved name as `lpApplicationName`, which
does not perform PATH search. Run/Capture/Spawn now share bare-name resolution,
while preserving explicit paths, argv and no-shell semantics. The new process
regression reproduces failure before the fix and passes after it, covering a
PATH directory with spaces and all three APIs. It also exposed and fixes Spawn's
narrow filesystem validation of a UTF-8 working directory. This does not claim
new implicit `.cmd`/`.bat` shell execution or qualification of arbitrary Unicode
PATH search entries. Full staged-package qualification is tracked separately.

### KI-013 — Native container projections redefine aliased C++ types (qualified for 0.20.24)

The 0.19 candidate's broad Ubuntu freeze run found duplicate
`NativeContainerProjectionAccess<std::vector<unsigned long>>` definitions in
the attribute-composition fixture. Grouping by generated spelling did not
account for `uint64_t` and `size_t` being the same physical type on that target.
The fix uses a single constrained container specialization with per-Wio-ID
branches; stable semantic identities, key checks and borrowed-place validation
remain distinct. The new `release_019/container_aliases.wio` fixture exercises
dynamic arrays, fixed arrays and dictionaries, including native element-alias
identity and mutation/copy-back in native O0/O2 and full/pruned VM producers.
The follow-up also protects unqualified native C++ names from generated template
parameter shadowing, with an actual `Container` POD in a dictionary/array path.
The 0.20.24 gate freshly passes this fixture on Windows, Linux and Intel macOS
(run 47432753869). No full native/VM corpus or performance claim is implied.

### KI-014 — Enum reflection cycles overflow native POD projection discovery (qualified for 0.20.24)

The broader native differential preflight on implementation `433898e` found
stack overflow during C++ generation for the existing native POD layout and
fixed-array fixtures. Semantic analysis, Typed WIR and Lowered WIR succeeded.
POD projection discovery recursively followed enum-case reflection fields,
which refer to the same enum. The candidate fix visits type IDs once and walks
only physical POD component fields/fixed-array elements, not enum metadata.
The existing runtime differential fixtures cover enum/flagset generic fields,
enum arrays, native padding, borrows, copies and async POD results; their fresh
results pass freshly on Windows, Linux and Intel macOS in the 0.20.24 scoped
native qualification (run 47432753869), including POD layout/array differential
execution and the template contract unit.

### KI-015 — Nullable opaque producer uses the wrong payload identity (qualified for 0.20.24)

The native differential preflight also found WVM1224 on `ReplaceContext(ref
opaque?, opaque)`. The producer used the nullable declaration's identity for
copy-back, while the VM correctly required the underlying opaque payload ID.
Native thunk/frame and result codec identity selection now normalize
nullable opaque handles consistently. Frame slots distinguish semantic place
identity (including nullable POD-field projections) from payload codec identity;
both alias and wire-identity checks remain strict. The decoder's exact identity checks are
not relaxed. Rebuild affected native producers; the ABI descriptor stays 11.
The focused `release_019/opaque_nullable.wio` fixture exercises null/present
results, aliased view/ref, copy-back and native function values in native O0/O2
and full/pruned VM producer modes. Opaque callback payloads are a separate
pre-existing VM limitation: a dedicated branch runs in native C++ and is
required to reject with WVM1225 in the VM, not counted as positive parity.
Fresh native O0/O2 and full/pruned VM fixture execution passes on Windows,
Linux and Intel macOS in run 47432753869. This explicitly does not turn the
opaque callback rejection branch into positive parity.

### KI-016 — Deep Windows package staging cleanup stall (fixed in 0.20.27)

0.20.27 replaces recursive removal on Windows with one-pass wide enumeration
that does not follow reparse links, and stages replacement packages
transactionally. Deep-tree/outside-preservation, junction, package abort/commit,
output lease and last-good-image regressions pass. The affected Windows product
gates passed in [scoped qualification](https://github.com/tynes0/wio/actions/runs/47563501502),
with installed ZIP acceptance recorded separately; this is not a full-suite or
universal third-party path-support claim. See
[build safety](WIO_BUILD_ARTIFACT_SAFETY.md).

**Priority/scope:** P2 defect, observed during 0.20.6 packaging on Windows in a
deeply nested release worktree. `wio package --clean` stopped making progress
while removing the previous generated MinGW toolchain copy: the remaining file
count stayed at 3,283 while the packaging process continued consuming CPU.
The exact root cause is not fully isolated; this does not establish that all
long-path filesystem operations fail.

Stopping only that owned packaging process and deleting its verified,
disposable version folder through Windows filesystem tools completed promptly;
packaging then resumed normally. The compiler/runtime inputs, original
toolchain, other releases and ZIP were preserved. Native/cache, VM and SDK
package smoke tests are separate and passed.

**Workaround:** choose a new empty package output directory so no old staging
tree needs cleaning, or stop the affected package command and clean only its
confirmed generated version folder with native Windows filesystem tools before
retrying. Never recursively delete a repository, dependency source, workspace
root or an unverified computed target.

**Closure gate:** reproduce a deeply nested toolchain staging tree in a Windows
cleanup regression; qualify bounded completion and correct error reporting,
including long paths, while preserving files outside the selected owned output.
These were the historical closure criteria, not a request to delete unknown
workspace files. The old observation and safe recovery guidance are retained.

### KI-017 — VM library CMake output paths with MinGW on Windows (fixed in 0.20.27)

0.20.27 uses GNU-only ASCII directory views, private link images and Unicode
publication. GNU Windows shared/static standard and custom native-provider
projects pass deep Turkish/emoji paths, warm/Wio/native edits, retained-input
rebuilds, failed-build preservation and relocated packages. Four standard
shared/static host/hostless cases also pass the original deep-path stress under
Ninja in [Windows follow-up qualification](https://github.com/tynes0/wio/actions/runs/47565563974).
Local MinGW Makefiles coverage includes custom native providers. The configured
compiler is selected from CMakeCache, not a nonexistent fixed CI installation.
Retain the original reproducer; short ASCII paths alone are not this evidence.
Directory-view requirements and arbitrary third-party path-bearing flags remain
explicit support boundaries in [build safety](WIO_BUILD_ARTIFACT_SAFETY.md).

**Priority/scope:** P2 build defect, reproduced on 2026-11-29 with GNU 15.2.0
on Windows Release. The VM library wrapper is built by the installed runtime's
CMake project, not the compiler's private native-output workspace. With Ninja,
linking a wrapper to a Turkish/emoji output path fails in GNU ld with
`cannot open output file ... Invalid argument`. MinGW Makefiles can fail
earlier while resolving emoji-containing CMake dependencies.

The existing `wio_vm_project_library_cli` fixture fails at the same wrapper
link stage with both the published 0.20.6 toolchain and the development CLI.
ASCII-path shared/static wrappers and relocated packages pass the new focused
library tests. This is separate from the fixed NI-011 compiler output path;
it does not invalidate historical MSVC wrapper qualification or establish a
failure on Linux/macOS.

**Workaround:** keep MinGW CMake build, runtime-prefix and wrapper/host output
paths short and ASCII, or use an MSVC wrapper toolchain with a matching
installed VM runtime. Spaces alone are covered by the focused tests.

The 0.20.10 package qualification additionally reproduces a deep-path failure
under MinGW Makefiles, even with ASCII paths: a retained
`inputs-v1/producers/<64-character-sha>/standardlibrary.vm-native.dll` dependency
is rejected with `No rule to make target`. The same fixture/path depth fails
with the published 0.20.9 package. The 0.20.10 package passes all cold/warm,
Wio/native-change and relocation checks with a shorter scratch/build root.
This observation does not establish the exact root cause or a universal path
length threshold. It is separate from KI-016's package cleanup stall.

**Closure gate:** qualify shared/static CMake wrappers and hosts with Unicode
and deeply nested hash-addressed producer paths under the affected GNU Windows
toolchains, including failed-build preservation, incremental rebuilds and
relocated package execution. Do not
silently rename or lossy-convert the user's destination.

### KI-018 — VM application entry passes zero delta (fixed in 0.20.8)

**Priority/scope:** P1 correctness defect, reproduced with installed 0.20.7 on
2026-11-29. A three-frame headless application prints nonzero elapsed deltas
with the native backend and three zeros with VM. The synthesized application
entry calls `Update(0.0)`; native ApplicationHost supplies real steady-clock
deltas through a separate entry path. Pacman's `speed * delta` therefore
produces no movement in VM. This is independent of its lower render FPS.

**Resolution:** 4271f9a samples the monotonic clock in the synthesized entry.
The application-delta differential gate and affected application/cleanup tests
pass on Windows, Linux and macOS. Existing delta-context, schedule and fixed-stage
fixtures also match locally. Rebuild old application bytecode: its literal zero
cannot be repaired by a runner update. See [release qualification](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_8_RELEASE_NOTES.md#release-qualification).

### KI-019 — VM component value copies alias source storage (fixed in 0.20.8)

**Priority/scope:** P1 correctness defect, reproduced with installed 0.20.7 on
2026-11-29. Copying `std::Vector2(13.5, 23.0)` into a mutable local and setting
the copy's x to 14 leaves the source at 13.5 natively but changes it to 14 in VM.
The same failure reproduces when copying an Actor field through a ref argument.
Pacman's temporary target thus mutates the source position before computing
distance: speed 5 and delta 0.04 advance x from 13.5 to 13.7 natively but to 21
in VM. Equivalent one-second 500-frame and 25-frame traces both end at native
x=18.5 versus VM x=21. Scalar arithmetic and Abs probes agree separately.

**Resolution:** 4271f9a snapshots owned component loads while preserving explicit
borrow aliases and object-handle identity. Differential local/nested component,
array, native-POD and movement tests pass on Windows, Linux and macOS, alongside
the affected ownership/cleanup gates. The unchanged headless Pacman traces now
match native results. This is scoped evidence, not universal container/ABI parity.

### KI-020 — VM f32 results retain double precision (fixed in 0.20.8)

**Priority/scope:** P1 parity defect, isolated during 0.20.8 movement qualification
on 2026-11-29. An f32 function adding 100000000 and 1 returns a result that widens
to 100000001 in VM, versus 100000000 natively. Float constants and arithmetic
were stored as double without rounding at the declared f32 boundary.

**Resolution:** 4271f9a rounds f32 constants and unary/binary results before later
promotion. The movement differential gate compares exact promoted bit patterns
and native float-reference operations for small, signed and large finite inputs
on Windows, Linux and macOS. No epsilon hides a mismatch. Non-finite conversion
policy and universal floating-point conformance are not newly claimed here.

## 2. Native, VM, ownership and SDK limitations

| ID | Priority / state | Current boundary and closure requirement |
| --- | --- | --- |
| NI-001 | Closed within qualified native payload boundaries | Owning task inputs, free std task helpers, completion/cancellation, blocking main progress and retained-source shutdown now have focused codec, C++/full-VM/pruned-VM and live-host gates. See [native task-input closure](WIO_VM_NATIVE_BRIDGE.md#owning-native-task-inputs-and-std-helper-parity). Existing unsupported object surfaces and async borrows are not enabled by this closure. |
| NI-002 | Closed within focused artifact/platform matrix | Project CLI integration, declared dependency/retention policy and functional artifact qualification are complete. Four new gates passed on clean Windows Debug, Linux Release and macOS Release builds (12/12): runtime-only relocation, Unix DESTDIR, native private-library/session lifecycle, shared/static CLI packages and source-independent execution. NI-011 is fixed. Full SDK kit parity remains the separate v1 gate NI-006; other architectures/configurations and broad portability hardening are not inferred. Heavy optimization/release budgets remain open. See [qualification evidence](WIO_BACKEND_CLOSURE_QUALIFICATION.md). |
| NI-003 | P2 limitation | Async ref/view parameters/results remain forbidden. Native escaping closures may not capture invocation-scoped borrowed Places; copy/retain values instead. No arbitrary suspension-lifetime promise is made. |
| NI-004 | P2 limitation | Exact qualified callback aliases work, but aggregate/descendant callback overlap is rejected before invocation. Use one aggregate borrow and access its children. Rejection is a safety boundary, not a memory-corruption bug. |
| NI-005 | P2 limitation | Box support is bounded to the qualified scalar/string/text/container/Any/defaultable handle families. Arbitrary native POD/fixed-array/component defaults, unsupported method payloads and lifecycle-bearing fields are not automatically materialized. Qualified native POD **default factories** are a separate supported facility. |
| NI-006 | P1 v1 SDK-kit blocker, separate from backend closure | Complete kit parity includes complex/nested containers and Option/Result, concrete generic component/object/interface exports, Any/Box, lifetime-safe host ref/view/callback APIs, complex/nested async payloads and foreign task creation/transfer, application hosting, detailed reflection/accessors and reload/capability coverage. Existing VM scalar/session/task adapters are qualified foundations, not full kit parity or automatic closure of the older SDK boundary. Hosts must collect off-thread final session releases before the owner thread exits; pending retired instances otherwise stay pinned until process termination. Track a product-wide inventory/conformance matrix in the [SDK plan](WIO_SDK_EVOLUTION_PLAN.md). Shared low-level ABI/native-bridge safety remains a backend obligation; missing kit adapters do not block that milestone but still block v1. |
| NI-007 | P2 unsupported-shape fallback | `WioFieldAccessor` still has dynamic getter/setter `SignatureMismatch` fallback paths saying “not yet supported.” Their presence alone does not prove a supported exported field fails. Audit reachable advertised shapes; unsupported public exports should diagnose during analysis instead of surprising hosts at runtime. |
| NI-008 | P2 limitation | Intrusive reference counting does not provide a general tracing cycle collector. Strong cycles need explicit cycle-breaking/weak edges; an OnZeroStrong hook cannot collect a cycle whose strong counts never reach zero. Cycle-aware leak diagnostics remain open. |
| NI-009 | P2 bounded behavior | VM execution segments are serialized while globals are mutable. True parallel VM execution requires proven synchronization/thread-transfer rules; worker scheduling alone is not parallel-safe shared global access. |
| NI-010 | P2 hardening gap | Deep expression lowering remains recursive. A qualified Windows Debug fixture needed a 16 MiB stack reservation; this is not stackless lowering or acceptance of arbitrary nesting. Retain bounded-input/fuzzer and deep-expression hardening. |
| NI-011 | Fixed and qualified on 2026-10-15 | MinGW narrow linker output paths no longer receive Unicode absolute destinations. Private ASCII workspaces preserve cwd/relative user argument semantics, followed by native filesystem staging and atomic publication. Native exe/shared/static outputs, rollback and VM project shared/static builds with Turkish/emoji output paths passed local and clean Windows Debug CI gates; Linux/macOS equivalents also passed. No NTFS 8.3 dependency or lossy path conversion is used. See [qualification evidence](WIO_BACKEND_CLOSURE_QUALIFICATION.md). |

Evidence: [native bridge contract](WIO_VM_NATIVE_BRIDGE.md),
[VM runtime](WIO_VM_RUNTIME.md), [SDK header](../sdk/include/wio_sdk.h),
[SDK roadmap](WIO_SDK_EVOLUTION_PLAN.md), [Ref implementation](../runtime/include/ref.h),
and [active backlog](../TODOLIST.md). Older bridge slice sections are historical;
later qualification may supersede their limits.

## 3. Language, std and application contract gaps

| ID | Priority / state | Outstanding work |
| --- | --- | --- |
| ST-001 | P1 accepted migration | Standard checked/fallible APIs still need the Result-first pass. Option remains an explicit user utility; automatic Option-returning retrieval has not yet been migrated across intrinsics/std/async/SDK/CLI. |
| ST-002 | P1 accepted migration | `[Attribute]` is the selected final attachment syntax, but `@...` and postfix attribute `with ...` compatibility still exists. Migrate maintained sources/tools first, then reject obsolete spellings. Keep scoped `using cpp::header(...)` and built-in name aliases. |
| ST-003 | P1 accepted cleanup | Canonical std naming, errors, Try/Result/Raw duplicate surfaces, ownership and bounds/Unicode conventions need a coordinated module-by-module audit. Do not delete distinct nonblocking/probe capabilities by name alone. |
| ST-004 | P2 limitation | Unconstrained `fn Box<T>(value: T) -> any { return value; }` is rejected by semantic analysis. Concrete array boxing is supported; arbitrary generic T-to-Any is not qualified. This is separate from KI-001. |
| ST-005 | P2 language gap | Full lexical/syntax/name-resolution/ownership/evaluation-order specification and remaining generic edge/default/specialization diagnostics are not frozen as one current normative contract. Advanced boolean constraints, associated types and richer compile-time packs are broader planned extensions. |
| ST-006 | P2 application gap | Parallel/worker application stages are not executable without a thread-transfer lowering contract; the current C++ backend rejects them with WCPP1214. Imported-system metadata, typed contexts and scheduler inspection still need closure. Sequential/fixed lifecycle and host-driven execution are not missing. |
| ST-007 | P2 Unicode qualification | Unicode text, transcoding and pinned Unicode 17 normalization exist. Broader case/category tables, locale policy and full upstream conformance coverage remain open. Do not advertise wchar_t width or full locale correctness as current semantics. |
| ST-008 | P2 regex limitation | Conservative regex pattern/input restrictions exist, but an enforceable execution-timeout backend and fuller Unicode-mode contract remain open. The std::regex-based surface is not a general hard-timeout guarantee. |
| ST-009 | P2 std qualification | Time-zone/calendar types, floating-point edge matrices, streaming encoders and broader cross-platform time/random/hash/numeric vectors remain. Implemented algorithms are not missing simply because more vectors are needed. |

Evidence: [accepted consolidation](WIO_V1_SURFACE_CONSOLIDATION_PLAN.md),
[language plan](WIO_LANGUAGE_EVOLUTION_PLAN.md), [async plan](WIO_ASYNC_EVOLUTION_PLAN.md),
and the language/std sections of [TODOLIST.md](../TODOLIST.md).

## 4. Tooling and release acceptance gaps

| ID | Priority / state | Outstanding work |
| --- | --- | --- |
| TO-001 | P1 tooling gap | Compiler-owned language service, semantic completion/navigation/tokens and workspace/project understanding are not release-qualified as the shared IDE authority. A lightweight editor source index is not equivalent. |
| TO-002 | P1 ecosystem gap | Rider-first/CLion shared plugin and Visual Studio integration still need version-aligned packaged installation, daily build/run/check/test flows and compatibility gates. Other repositories were not inspected for fresh implementation status in this pass. |
| TO-003 | P1 tooling gap | Canonical syntax-aware formatter and unified structured diagnostics/reference/JSON catalog are not closed. Stable codes already exist in WIR/bytecode/VM; not every legacy logger error/warning has one. Full debugger UI, advanced refactors and package-aware IDE intelligence are separate later work. |
| TO-004 | P2 CLI qualification | Exit codes, quiet/verbose/color behavior, progress/cancellation, config precedence, machine output and help/error rendering need a consistent all-command matrix. Self-hosted CLI migration itself is complete. |
| TO-005 | P2 build gap | Correct content-addressed/incremental/parallel reuse, deterministic invalidation, offline/pinned bootstrap and reproducible artifacts are not completely qualified. Existing project reuse does not imply these are all implemented. |
| TO-006 | P1 release gap | Windows/Ubuntu gates exist; macOS, arm64, compiler/ABI/static/shared/PIC matrices, upgrade/uninstall/non-admin/Unicode-space paths and installed GUI/SDK flows need broader evidence. |
| TO-007 | P1 acceptance gap | Significant real console/GUI/library/SDK/async/network/package applications must become maintained release gates, not demo-only evidence. Product versions and references across compiler/std/SDK/editors/site must remain aligned. |
| TO-008 | P2 release/security gap | Signed artifacts/metadata, provenance/SBOM, dependency/security policy, clean rollback/channel automation and compatibility migration gates are not completed as one release process. Native code is privileged, not a sandbox for untrusted plugins. |

Evidence: [release gates](WIO_V1_RELEASE_PLAN.md),
[editor architecture](WIO_EDITOR_ECOSYSTEM_PLAN.md),
[workflow](../.github/workflows/v1-validation.yml) and [backlog](../TODOLIST.md).

## 5. Missing evidence, not automatically failing behavior

- **QA-001 (P1):** No full current native/C++/VM/SDK/std corpus run is claimed.
  The project library CLI slice ran only two new Windows Debug gates:
  `wio_vm_project_library_cli` and `wio_vm_project_record_policy`, 2/2 in 91.65
  seconds on 2026-10-15. Coverage includes shared/static hosts, bare libraries,
  independent static-archive consumption, relocated packages, no-build without
  source/bytecode, missing-file repair, hash/path rejection and executable-sidecar
  compatibility. This is not fresh full-corpus or Linux/macOS qualification.
  The final-image install/repair slice adds only the new Windows Debug gate
  `wio_vm_sdk_native_install`: invalid API configurations, image-preserving repair,
  component manifests, Unicode relocation, collision rejection and old/new native
  generations after a real private-library rebuild. It passed 1/1 in 52.14 seconds
  on 2026-10-15. Earlier gates were not rerun.
  `DESTDIR`, Linux/macOS and concurrent cross-generation loading in one process
  are not qualified by this gate; macOS bundle/framework images reject explicitly.
  The declared native dependency slice ran only three new Windows Debug gates:
  `wio_vm_module_native_paths`, `wio_vm_sdk_native_dependencies` and
  `wio_vm_native_bundle_policy`, 3/3 in 30.64 seconds. The bundle policy gate
  passed again after adding an escaping symlink-parent/nonexistent-child case.
  This qualifies explicit dependency deployment and registration rollback, not
  automatic discovery/install, full SDK parity or the Linux/macOS branches.
  The owning SDK task-input slice on 2026-10-14 ran only two new Windows Debug
  gates: `wio_vm_task_source_import` and `wio_vm_sdk_task_inputs_artifacts`,
  2/2 in 23.17 seconds. This covers 100 import/lifetime repetitions, installed
  relocated shared/static hosts, canonical/legacy generic ABI checks and raw
  input rejection, not fresh qualification of the earlier corpus or platforms.
  The async session slice on 2026-10-14 ran only the two new Windows Debug
  gates `wio_vm_task_source_shutdown` and `wio_vm_sdk_async_artifacts`, 2/2 in
  36.67 seconds.
  Installed shared/static async hosting and 80 worker/main/timer shutdown
  repetitions are narrow evidence, not a full-suite/platform pass.
  The session/lifecycle slice on 2026-10-14 ran only two new Windows Debug gates:
  `wio_vm_sdk_session_lifecycle` and `wio_vm_sdk_session_artifacts`, 2/2 in
  28.28 seconds. Earlier focused gates were not rerun in this pass.
  The VM SDK module adapter on 2026-10-14 ran only two new Windows Debug gates:
  `wio_vm_sdk_module_adapter` and `wio_vm_sdk_module_artifacts`, 2/2 in 40.89
  seconds. The installed-artifact gate builds and executes shared, two static
  and malformed modules against the relocated runtime-only CMake package.
  The project-artifact closure on 2026-10-14 ran only three new Windows gates:
  `wio_process_utf8_project`, `wio_vm_artifact_generation` and
  `wio_vm_project_artifact`, 3/3 in 15.69 seconds. Earlier narrow gates are
  evidence for their own revision/scope, not a fresh full-suite pass.
- **QA-002 (P1):** The unpushed development baseline had no GitHub Actions runs
  on its performance branch. The current workflow auto-runs on main,
  `releases/**` and PRs, not an arbitrary feature-branch push. Pushing alone is
  not CI qualification or permission to merge/release.
- **QA-003 (P2):** Recent native slices do not claim local Linux/macOS tests,
  broad cross-toolchain ABI conformance, or a newly green full-platform suite.
- **QA-004 (P2):** ASan/UBSan and fuzzing targets exist; TSan where applicable,
  broader leak/unload/cancellation stress and long-running soak evidence remain.
- **QA-005 (P1):** Current integrated compiler/runtime/std/VM performance
  baselines and agreed regression budgets are not complete. Historical audit
  timings must be rerun after fixes, not silently treated as fresh results.

## 6. Deferred capabilities: unfinished, not confirmed bugs

The backlog also contains package/dependency management and official native
packages; richer binding import for macros/unions/bitfields/ownership metadata;
streaming JSON/binary codecs, RFC 6902 Patch/schema/derivation; TOML/archive/
database/decimal modules; TLS/HTTP/WebSocket/proxy/certificate facilities;
OS dialogs/clipboard/notifications/signals/native watcher backends; native
completion-port I/O; async streams/generators; payload enums and richer matching;
extension properties/constraints/import-scoped conflict tools; richer compile-
time packs; REPL/lint/API-doc generation/refactors; broader package/site search;
and JIT/tiering. These are not all current correctness failures or v1 blockers.
Routing belongs to [post-v1 roadmap](WIO_POST_V1_ROADMAP.md) and the
[finite release plan](WIO_V1_RELEASE_PLAN.md), not this issue register.

## 7. Recently fixed: do not report as still broken

- Inferred/direct/nested literal-array Any native identity ambiguity: fixed
  by **147422f** without changing the intrusive Any cell or ABI format. Declared
  fixed array identities remain distinct. KI-001 is the separate generic-call
  failure, not this fixed boxing problem.
- Native-only producer emitted unrelated Wio bodies: **c4cc888** adds verified
  dependency selection while preserving the full canonical bytecode. KI-004
  tracks remaining whole-product cost work, not absence of pruning.
- Consumed ownership/canonical alias and returned-callable/lifetime contracts:
  qualified by **d287da4** and **2633447** within their documented boundaries.
  Do not describe already-qualified callback/task-result transport as missing.
- Historical self/deref, char/NUL, interpolation, project includes/entry and
  released WIR unary fixes are not reopened merely because old conversations
  mentioned them. Record a fresh reproducer if they regress.

## 8. Triage and maintenance

Suggested execution order: VM artifacts;
SDK and platform/installed-toolchain acceptance; backend cost work; Rider/tooling
and remaining v1 contracts; final integrated optimization before beta.
Fix catastrophic KI-002/KI-003 costs earlier when needed; the final optimization
stage is not an excuse to postpone known severe regressions.

When adding an issue, include revision/platform, minimal reproducer, expected
and actual behavior, diagnostic code, evidence/test, scope, workaround and
closure gate. Label unknown root causes as unknown. When closing it, record the
commit and test scope; move historical evidence to completion notes without
pretending a focused pass is a full suite. Keep this register discoverable from
the backlog and docs index. It must not replace or renumber the backend/v1 plan.
