# Wio v1 Release Plan

This document is the finite delivery plan from the `v0.19.0` interim release
to `v1.0.0`, retaining the earlier `v0.13`-`v0.19` planning history. It answers
a different question from the active backlog:

- [`../TODOLIST.md`](../TODOLIST.md) records every unfinished item;
- this document records which unfinished items block `v1` and when they are
  expected to land;
- [`WIO_POST_V1_ROADMAP.md`](./WIO_POST_V1_ROADMAP.md) records valuable work
  that does not block `v1`.

Release numbers are planning targets, not promises of calendar dates. A slice
may be split or combined when implementation evidence requires it, but the
`v1` gates in this document may not disappear silently.

The [2026-12-04 owner decision record](WIO_V1_DESIGN_DECISIONS.md) refines the
language/std, bounded compile-time, ownership, attribute, async and IDE targets.
It is planning-only, preserves the release-family order, and keeps unresolved
grammar/API details explicit rather than reporting them as shipped features.

---

## 1. Scope Rule

New ideas may be added to a planned release until that release enters code
freeze. An addition belongs in that release when it:

1. fits the release theme;
2. does not invalidate an already frozen language or ABI decision;
3. includes tests, documentation, diagnostics, and migration impact;
4. does not silently move an existing mandatory gate to a later release.

If an idea is useful but fails one of those tests, record it in the post-v1
roadmap instead. This keeps the plan open to good discoveries without making
`v1` an endlessly moving target.

Each pre-v1 release follows this progression:

1. **Open:** compatible ideas may be added.
2. **Scoped:** required outcomes and tests are agreed; additions need an
   explicit scope decision.
3. **Frozen:** only correctness, compatibility, diagnostics, documentation,
   packaging, and security fixes enter.
4. **Released:** unfinished non-blockers move forward explicitly; they are not
   hidden or silently declared complete.

---

## 2. What Actually Blocks v1

The following are mandatory before `v1.0.0`:

- one coherent, versioned language specification matching shipped behavior;
- a stable language/runtime/std surface with no known contradictory contracts;
- identical native/VM observable semantics for identical programs and controlled
  inputs; backend selection must not change program results, even slightly;
- full host SDK parity for every host-observable stable v1 feature, or a
  compile-time diagnostic for a value that deliberately cannot cross the ABI;
- frozen ownership, callback, async, application, reflection, reload, and ABI
  rules at native boundaries;
- reproducible Windows, Linux, and macOS release artifacts and install flows;
- stable CLI behavior, machine-readable diagnostics, formatter support, and a
  compiler-owned language-service baseline;
- bounded generated-C++ size, native compile time, and runtime overhead, with
  trivial programs free of duplicated backend helpers and unnecessary dynamic
  place/optional/callable machinery;
- version alignment across compiler, runtime, std, CLI, SDK, shipped IDE/editor
  products, documentation, and release metadata. The 2026-12-10 owner decision
  prioritizes our Wio-native IDE in 0.22.x; new Visual Studio and Rider/CLion
  clients are post-v1, not release blockers. Existing VS Code support remains;
- substantial console, native GUI, SDK-host, library, async/network, and package
  consumer projects passing as release gates;
- migration, compatibility, security, and release-process documentation.

Broad surface expansion is not a v1 gate. A debugger, advanced refactoring,
large official package catalog, async streams, payload enums, full HTTP stack,
and JIT compilation can ship after v1. The already-adopted native C++ and
bytecode/VM backends, their shared semantics, and their production cost budgets
must close before v1.

---

### 2.1 Accepted Surface-Consolidation Blockers (2026-10-07)

The v1 language/std contract now additionally requires the following closure
work within the existing coherence, std, migration and performance gates:

- **Result-first standard APIs:** checked retrieval and fallible std/intrinsic
  operations return `Result<T>` with standardized errors and consistent
  ordinary/`!()`/`?()` calls. Infallible operations keep direct returns.
  `Option<T>` remains an opt-in user utility, not an automatically selected
  standard-operation return type.
- **Bracket-only attachment syntax:** migrate maintained source, then remove
  compiler acceptance of `@Attribute(...)` and postfix attribute `with ...`.
  Keep `[Attribute]` and scoped `using`, including `using cpp::header(...)`.
- **Comprehensive std pass:** standardize the public API, remove the Try API
  family, redundant Result/Raw aliases and obsolete implementations, and optimize measured
  std/native/VM hotspots with explicit correctness and performance evidence.
  The 2026-10-13 cleanup decision also requires the nine std source-style rules:
  multiline bodies, post-block/declaration spacing, private object defaults and
  explicit visibility, separate-line bracket attributes, width-based signatures,
  no Try API family, braced control flow with the early-return exception, and
  spaced control-flow parentheses. The [140-column profile](WIO_STYLE_GUIDE.md)
  and mechanical pass cover layout; API cleanup, names and documentation still
  require consumer review and migration.
  Accepted 2026-11-30: all realms use PascalCase, including `std` -> `Std`
  (`Std::Console`, `Std::Math`, `Std::Result<T>`). Eliminate redundant std
  namespace/type qualification in a separately reviewed API-exposure migration;
  `Std::Span::Span` is still redundant. The 2026-12-04 direction exposes public
  types directly and groups function families meaningfully. Realm versus static
  object representation of those groups remains open; realm removal is not approved.
  This belongs to `0.21.x`, not a change to the released `0.20.9` contract.

These are accepted blockers, not completed work. Full scope, migration rules
and acceptance criteria are in
[`WIO_V1_SURFACE_CONSOLIDATION_PLAN.md`](./WIO_V1_SURFACE_CONSOLIDATION_PLAN.md).
They must close before beta and be requalified during final optimization.
Historical release scopes below remain historical; they do not override this
later decision or imply that the current implementation has already migrated.
Existing backend and v1 gate identities are not renumbered by this addition.

### 2.2 SDK kit scope separation (2026-10-15)

Full SDK parity remains an existing mandatory v1 gate, but is not part of the
compiler/VM/backend closure milestone. The SDK is a separately delivered
developer kit, version-aligned with Wio and governed by
[`WIO_SDK_EVOLUTION_PLAN.md`](./WIO_SDK_EVOLUTION_PLAN.md).

Backend closure retains shared low-level ABI/native-bridge correctness,
ownership/exception/thread boundaries, runnable/exported artifacts, CLI build
integration, supported-platform qualification and generated/runtime cost budgets.
Kit-specific complex/generic value adapters, ergonomic host ref/view/callback
APIs, complex async results, application hosting, complete reflection/accessors
and reload/capability coverage close under the SDK v1 gate instead.

This reclassification does not mark any unsupported SDK shape complete, remove
a v1 requirement, renumber the existing gates, or authorize a divergent ABI.
Backend and kit conformance are reported separately. A backend milestone can
close before full kit parity; Wio v1 cannot ship before the SDK gate closes.

### 2.3 VM execution policy and bytecode-first builds (2026-11-26)

The following are accepted, implementation-pending v1 blockers within the
existing runtime/CLI correctness and compilation-cost gates. They do not add a
fourth optimization pass, renumber the existing gates, or reopen all qualified
backend functionality.

- **Long-running VM execution (implemented in 0.20.1):** ordinary application/game/service execution
  must not eventually fail solely because a process-wide execution reaches a
  small fixed instruction count. The pre-0.20.1 runner used the default
  `MachineOptions::instructionLimit` of 10,000,000; the counter accumulates in
  an execution state across calls/loop iterations rather than resetting each
  application frame, and exhaustion reports WVM1008. Separate trusted
  long-running execution from explicitly bounded test/embedding workloads.
  Expose and document the selected policy through CLI/project configuration
  and embedding options, including counter scope, suspend/resume behavior,
  disabled-limit semantics and any per-frame/per-slice policy. Do not simply
  increase the constant or silently remove bounded-host protections. Preserve
  cancellation, debugger abort, call-depth/register limits and exactly-once
  cleanup. Acceptance must run an application beyond the old cumulative limit,
  retain a deterministic finite-budget WVM1008 test, and qualify error/exit
  cleanup. Report the exhausted location and policy usefully; a function ID
  identifies where the budget ran out, not proof that that function is broken.
  The 0.20.1 policy selects unlimited normal application execution while keeping
  bounded embedding defaults, explicit CLI/manifest budgets and packaged policy
  verification. See [policy and scope](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_1_RELEASE_NOTES.md). This closes
  the policy change, not the later non-JIT VM performance qualification.
- **Bytecode-first VM builds:** pure-Wio executable compilation/execution must
  not require per-project C++ generation/compilation/linking; use bytecode and
  a prebuilt compatible VM/runtime. Before 0.20.2 the project VM path always prepared
  a native bridge producer with `--native-bridge-only` and a bytecode sidecar,
  even for pure programs. Native-backed projects must compile only the required
  adapter/dependency closure and reuse it when a Wio-only change leaves that
  closure unchanged. Cache validity must include native ABI/layout/instantiation
  requirements, transitive native inputs, generator/runtime versions, toolchain,
  target and build flags, not only timestamps or a blanket Wio-source signature.
  Reuse prebuilt std/runtime support where applicable. Preserve strict native
  validation, identity, ownership and safe publication; never reuse a stale
  adapter to obtain a faster build. Document necessary shared/static host-wrapper
  compilation separately rather than claiming every artifact can avoid C++.
  Acceptance must count actual backend compiler/linker invocations: zero for a
  pure executable path and zero bridge rebuilds for binding-preserving script
  edits, with rebuild/invalidation for changed native requirements. Qualify
  cold/warm/incremental builds, bytecode/native parity and deployment behavior.
  **0.20.2 delivery:** standard-covered executable projects select bytecode plus
  the precompiled std producer, with concrete ABI/header/layout preflight.
  Explicit native inputs and unsupported specializations keep the project bridge.
  Native-project ABI/dependency-closure cache separation remains open for the next
  narrow patch; do not mark this entire blocker closed. See
  [implemented scope](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_2_RELEASE_NOTES.md).
  **0.20.3 preparation:** native bridge requirement identities separate ABI,
  layouts, instantiations, dynamic Any codecs and retained C++ bodies from
  ordinary VM bodies. Reports do not enable reuse or include native file
  dependency validity. The next slices are 0.20.4 dependency tracking and
  0.20.5 safe adapter cache integration. See
  [identity scope](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_3_RELEASE_NOTES.md).
  **0.20.4 preparation:** native bridge builds record transitive preprocessing
  dependencies, linker inputs, toolchain/options/environment and artifact hashes.
  Incomplete observations remain explicit; reports do not authorize reuse.
  Fresh preprocessing and link resolution are required for future cache validity.
  The next slice remains 0.20.5 safe adapter cache integration, not SDK closure.
  See [dependency scope](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_4_RELEASE_NOTES.md).
  **0.20.5 implementation:** project VM executables can reuse a verified native
  adapter after fresh dependency/toolchain/link-resolution probes; ordinary Wio
  bodies still produce fresh bytecode. Private per-request cohorts connect the
  compiler output to CLI packaging. Unknown contexts bypass reuse. This does
  not close shared/static wrapper separation or SDK feature parity. See
  [cache scope](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_5_RELEASE_NOTES.md); release qualification is required
  before treating the implementation as shipped.
  **Accepted 0.20.5 platform boundary (2026-11-28):** qualify native adapter reuse
  for classified Windows/Linux GNU toolchains. macOS keeps native compilation
  and private-cohort packaging through an explicit safe bypass. Apple rpath and
  SDK re-export cache closure remains open; do not claim macOS cache parity.

#### Native VM warm build followup

Implementation and local latency findings are tracked in
[Wio VM warm build status](WIO_VM_WARM_BUILD_STATUS.md). Warm native cache hits
still taking seconds do not close this acceptance gate.

Open user report recorded on **2026-11-28**, prioritized for `0.20.6` planning:
a project using native headers/libraries still appears to generate and compile
C++ after changes confined to Wio code. Reproduce with the exact installed
compiler path/version, manifest, backend/target/options, platform and cache
record before classifying the cause. The limited 0.20.5 delivery does not close
this real-project acceptance gate.

- Distinguish frontend checking, bytecode emission, adapter C++ generation,
  preprocessing/driver queries, object compilation and linking. A generated-C++
  message alone does not prove that native code was compiled. Record actual
  compiler/linker arguments and counts, plus cache hit/miss/bypass reasons.
- With an unchanged native contract and dependency closure, warm Wio-only
  edits must emit fresh bytecode without native object compilation or linking.
  Also remove unnecessary adapter C++ regeneration by separating native
  requirement/dependency validation from code emission; fresh dependency
  revalidation is still required, even when a previously generated adapter
  translation unit can be reused.
- Qualify a real native-library application and a small header-backed project,
  not only the minimal cache fixture. Cover body/control-flow edits, transitive
  Wio imports and VM-only helper changes that do not enter the native closure.
  Require a genuine cold native build, warm zero-compile/link cases and correct
  rebuilds for changed headers, native sources, ABI/layouts, instantiations or
  Wio bodies actually retained in C++.
- Do not force hits by weakening dependency/identity checks or the accepted
  macOS safe-bypass policy. Explain supported bypasses, fix unintended misses,
  and preserve current native execution and private-cohort publication.

The 0.20.7 shared/static build-path slice is qualified on Windows, Ubuntu and
macOS: standard-covered libraries emit library bytecode, reuse the std
producer and build only the required embedding wrapper/host. Unchanged bytecode
preserves the wrapper's incremental build. Published 0.20.9 extends custom-native
library adapter caching and private cohorts, with retained hash-addressed inputs
for wrapper incrementality. Its five scoped library/build gates pass on Windows,
Ubuntu and macOS; exact candidate/guard follow-up qualification is recorded in
[the warm-build status](WIO_VM_WARM_BUILD_STATUS.md#0209-publication-checkpoint).
This closes that library-path slice, not the remaining warm latency gate or SDK
kit parity.
The 0.20.10 preparation pass streams file/artifact fingerprints, avoids full
binary-format inspection reads and removes redundant classified GNU tool
queries. Its controlled local warm medians improve 6.9–8.6%, with compiler peak
RSS reductions of 27.5–54.7%; several-second validation latency still remains
open. See [measurement scope](WIO_VM_WARM_BUILD_STATUS.md#02010-bounded-preparation-pass).
The 0.20.17 follow-up classifies the fresh GNU linker's ELF/PE output format
before probing library candidates. Ordinary per-directory candidates decrease
from eleven to two (ELF) or eight (PE), with conservative fallback for unknown
toolchains and exact-name/explicit inputs unchanged. This reduces unnecessary
observations; it does not close the several-second warm latency gate, macOS
cache parity, or the later heavy compile-time optimization family.
See [library build selection](WIO_VM_ARTIFACTS.md#project-cli-sharedstatic-modules-and-hosts).

This followup belongs to `0.20.x` usability/correctness, not a reason to
wait for `0.26.x` optimization or fold full SDK kit closure into this patch.

The first blocker belongs to VM runtime/CLI correctness and pass 2; the second
belongs to the existing generated-build-cost gate and pass 3. Under the approved
2026-11-27 train, execution policy and bytecode-first build architecture are
`0.20.x` correctness/usability preparation, not work to postpone until `0.25.x`
or `0.26.x`. Those later passes optimize and requalify the stabilized paths.
Required behavior must close before beta even if a narrow performance result
has already passed.
See [the optimization plan](WIO_BACKEND_OPTIMIZATION_PLAN.md) and the matching
open entries in [the active backlog](../TODOLIST.md).

### 2.4 Native and VM behavior parity

Accepted 2026-11-29: native and VM are two implementations of the same Wio
language, not separate semantic modes. The same program/version, target
contract and external inputs must produce the same observable output and state.
This includes numeric width/rounding/conversions, value copies versus aliases,
object identity, failure contracts, evaluation order, callbacks and exactly-once
cleanup. Performance differences do not justify behavioral differences. Do not
hide a mismatch behind a backend-specific floating-point tolerance or change
the application to accommodate a broken backend.

Differential tests control or replay time/delta, RNG inputs, I/O events and
thread scheduling. Different real clock readings are different inputs, not
permission for different clock semantics. Documented nondeterministic behavior
must have the same contract in both backends. Required native work and internal
representations may differ only while preserving language and ABI observations.
Unsupported behavior must reject explicitly, never silently produce another
accepted result. Focused passes do not establish universal parity.

**0.20.8 checkpoint:** the confirmed application-delta, component-copy and f32
rounding defects (KI-018/KI-019/KI-020) are fixed. The focused 21-gate selection
passes on Windows, Linux and macOS, including exact native/VM movement and value
comparisons. Headless Pacman traces match without rewriting user logic. See
[release qualification](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_8_RELEASE_NOTES.md#release-qualification).
The custom-native library cache follow-up shipped in 0.20.9. The continuing parity contract
remains a v1 gate; this correctness patch is not the later heavy VM optimization
pass or a full-suite claim. Preserve impact-based test/release qualification.

## 3. Planned Release Train

### Approved remaining order (2026-11-27)

This is the accepted execution order, superseding the earlier decision to run
all three heavy optimization passes immediately after functional backend closure.
Existing v1 gates, the three pass identities and N01-N14 are preserved. The
`0.19.0` release is an interim checkpoint, not proof that the historical product
closure themes below were completed.

| Release family | Required theme |
| --- | --- |
| **0.20.x** | Existing KI defect closure, daily project/CLI correctness, process/artifact safety, test-selection evidence, necessary compiler-stage separation and removal of unnecessary build-path work |
| **0.21.x** | Language/std contract closure: Result-first APIs, bracket-only attributes, std API/style cleanup and PascalCase Std realms, Unicode scalar/text ergonomics, lifetime/initialization and accepted bounded compile-time configuration/evaluation |
| **0.22.x** | Wio-native IDE and tooling: persistent compiler-owned language service, maintained VS Code support, formatter and full structured diagnostics. New Visual Studio/Rider/CLion clients move post-v1 (owner decision 2026-12-10). |
| **0.23.x** | SDK/native/application/module contracts, compatibility, packaging and real-project acceptance gates |
| **0.24.x** | Remaining heavy native optimization: generated C++, runtime and std internals; continue existing N01-N14 progress |
| **0.25.x** | Heavy non-JIT VM optimization |
| **0.26.x** | Heavy compiler/build/preparation-time optimization |
| **1.0.0-beta -> RC -> stable** | Real-project qualification, final cross-language comparisons, migration and release validation |

Deliver each family as the independently usable, single-purpose releases in
section 4.2, using section 4.1 patch/minor validation. This does not require a
monolithic update per row or freeze arbitrary patch counts. Preserve aligned
compiler/runtime/std/CLI/SDK/editor/site delivery and explicit compatibility
notes; actual publication still requires the applicable release gates.

Stabilize user-visible semantics/API and required architecture before the heavy
passes, not internal representations that optimization must remain free to
change. Preserve existing measured improvements and evidence; N04 is not reset
or marked complete by this reorder. Keep baselines/regression checks during
earlier families and fix severe correctness, scaling or performance regressions
when found rather than waiting for `0.24.x`. Remaining lifecycle/borrow/cleanup
and compatibility hardening belongs to the existing gates, not new feature scope.

### Real-project portfolio after language/std closure (accepted 2026-12-05)

After **both 0.20.x and 0.21.x close**, replace all existing projects under
`examples/` with a deliberate real-project portfolio. This is scheduled work,
not authorization to remove them during the current 0.20.x patches. Before
deletion, inventory test/build/package/doc consumers, relocate necessary
regression inputs into `tests/`, update their references, and preserve benchmark
history and manually authored work. Preserve Git history; old demonstrations
must not be the only copy of a correctness test.

Stable backlog IDs and delivery order:

1. **APP-01 - Portfolio retirement/migration.** Perform the dependency audit
   and scoped replacement above. Publish runnable setup instructions for the
   replacement projects; do not retain stale examples as a parallel supported
   product surface.
2. **APP-02 - Wio-first 3D engine with a small polished editor.** Start after
   language/std closure, alongside the later tooling/product families. Engine
   and editor behavior belongs in Wio. Use direct OpenGL instead of raylib or
   another engine framework; native window/context creation, GL entry-point
   loading, input and OS adapters remain small, documented boundaries. Start
   with scene hierarchy, transforms, editor camera, mesh/material/light editing,
   picking and scene serialization, plus a visually coherent sample scene.
   This is a bounded application, not a promise to build a commercial engine
   or expand the frozen language scope. OpenGL platform limits must be stated;
   Windows-first prototyping does not establish full platform parity.
3. **APP-03 - Cafe-management application with a C++ GUI host.** Wio receives
   user requests and owns application/business rules through a typed API;
   C++ owns the desktop UI/platform shell. Exercise tables, orders, menu/stock,
   persistence, invalid requests, callbacks and script startup/shutdown. Use
   fake data and explicit transactional/error behavior rather than claiming
   production payment or fiscal compliance. A Windows-Forms-like UX is the
   intent, not a requirement to add a .NET dependency. Choose the GUI toolkit
   separately. Prototype after 0.21.x; final SDK hosting acceptance belongs to
   0.23.x and must not be claimed before that kit is ready.
4. **APP-04 - TraceLab (proposed third project), after 0.23.x.** A telemetry
   analysis/replay and alert tool with the primary domain implementation in a
   Wio library. A deliberately small C++ host calls it through the installed
   Wio SDK, feeds typed batches and consumes structured reports/callbacks.
   Exercise data ownership, error propagation, cancellation and the supported
   module lifecycle/save-state contracts. Unlike APP-03's native application
   dispatching scripts, this makes a reusable Wio subsystem the main product.
   Final name, visualization toolkit and data source remain design choices.

**Performance reference, not just an FPS demo:** freeze scene/assets, workload,
replay input and correctness checks before the heavy passes. Record native and
VM Debug/Release build/startup times, CPU/GPU frame time, p50/p95/p99 frame
latency, memory and allocations. Report vsync, resolution, hardware and driver
versions; separate GPU-bound rendering and native GL-call costs from Wio
simulation/runtime costs. Compare equivalent controlled runs, never change
scene quality to manufacture a gain, and do not substitute this application
for focused C++/Wio/C#/Python or compute-only benchmarks. Native and VM must
preserve observable behavior; their performance need not match. Baselines are
established before 0.24.x, then reused through 0.24.x/0.25.x/0.26.x.

The portfolio supplements existing real-project acceptance gates. It does not
change the release-family order, reopen already closed patches, or turn a
missing editor/engine feature into a new compiler-language v1 blocker.

### Explicit 0.20.x remaining-work ledger (reaffirmed 2026-11-30)

The owner reaffirmed the following nine work items after 0.20.9. They must not
disappear inside broad headings such as "compiler-stage separation" or "closure",
nor be silently deferred to 0.21.x/0.22.x. These are stable tracking IDs, **not
patch numbers or a promise of nine releases**. Some foundations already exist;
each item remains an open acceptance boundary until its implementation and
evidence are audited. Preserve these identities when splitting delivery.

Closure audit (2026-12-11, 0.20.30): all nine items now have delivery receipts.
20X-01/02 shipped in 0.20.25, 03/04 in 0.20.26, 05/06 in 0.20.29, 07 in
0.20.27 and 08 in 0.20.11. 20X-09 closes with installed Windows console,
library and real OpenGL acceptance plus the three-platform scoped closure
set. See [the exact scope and evidence](WIO_0_20_30_RELEASE_CHECKLIST.md).
This does not turn Windows desktop acceptance into Linux/macOS hardware
qualification, the Apple cache bypass into parity, or later v1 work into done.

1. **20X-01 — Source/frontend foundation targets.** Separate source management,
   diagnostics, lexer, parser and AST dependencies into appropriate CMake library
   targets. Preserve language behavior, identities and source locations; avoid
   creating target names that still drag in all backend dependencies.
   Delivered in 0.20.25: source/common, diagnostics, lexer, semantic model, AST,
   parser and semantic targets; the external `WIO_FRONTEND_ONLY` consumer links
   without configuring driver, WIR, bytecode, VM or native runtime targets.
2. **20X-02 — Reusable semantic frontend.** Expose name/type resolution and
   semantic analysis through backend-independent targets/APIs. CLI analysis-only
   check uses this same frontend. Do not duplicate semantics in editor code.
   Delivered in 0.20.25: `wio::frontend::AnalysisSession` with owned result/type/
   symbol lifetimes, scoped diagnostics and explicit target/warning policy.
   CLI retains project/import discovery and calls this same semantic API.
   This is one-shot source analysis, not the persistent language service or an
   installed frontend SDK; those remain in their existing later families.
3. **20X-03 — Typed/Lowered WIR boundaries.** Give production and verification
   explicit target/API boundaries and data ownership. Specify source, AST,
   symbol/type-context and IR lifetimes so downstream consumers do not retain
   expired storage. Preserve both backend observations.
   Delivered in 0.20.26: independent WIR model/verifier, Typed bridge and canonical
   lowering targets; source-tree `CompilerPipeline` API with value-owned IR.
   Detached frontend/thread and pure IR-only backend link tests enforce ownership.
4. **20X-04 — Thin compiler orchestration.** Compose the C++ backend, bytecode
   compiler and native compiler driver through a thin orchestration layer.
   Prove check/emit/build stop at their required stage; no unnecessary lowering,
   code emission, object compilation or linking. Classify any native-header
   observation needed for semantic checking separately from executable builds.
   Delivered in 0.20.26: shared CLI stage composition, explicit request/state
   `NativeCompilerDriver`, separated native process/diagnostic support and legacy
   generator target policy. Real CLI traces qualify check/typed/lowered/bytecode/
   C++/native stopping points. Project/import and CLI state remain with their
   existing owner; this does not claim a reentrant CLI or persistent service.
5. **20X-05 — Project/file invocation contract.** Make discovery, manifest
   selection, single-file versus library handling, configuration precedence,
   relative-path bases and application argument forwarding consistent. Cover
   ambiguous/missing manifests, entry-free libraries and different launch CWDs.
6. **20X-06 — Existing CLI output contract.** Standardize exit codes,
   stdout/stderr separation, quiet/verbose, color and existing machine-readable
   output across affected commands. Keep machine output free of unrelated logs.
   The full diagnostic-code/catalog redesign belongs to 0.22.x, not this item.
7. **20X-07 — Cancellation and artifact lifecycle.** Qualify Ctrl+C, child/process
   tree termination, interrupted builds, owned temporary files and lock cleanup.
   Failed/cancelled operations preserve previously working published outputs;
   cleanup must not touch unrelated files or live generations.
8. **20X-08 — Automated impact-based test selection.** Use maintained area/label
   mappings, including transitive dependencies, to select patch tests and report
   reused commit/platform/test evidence. Reuse is not a fresh pass. Preserve
   section 4.1's focused/broader-patch/minor policy; do not drop required coverage
   merely to satisfy a numeric budget or an obsolete regex.
   The 0.20.11 maintainer tool implements this selection/evidence boundary;
   see the usage and conservative reuse rules in section 4.1 below. This does
   not make historical full-suite runs fresh or close unrelated release gates.
9. **20X-09 — Installed-toolchain acceptance and closure.** Exercise
   check/build/run/test/package from installed toolchains, native and VM, with
   console, library and native GUI projects. Close remaining 0.20.x defects and
   verify positive, failure, cancellation and last-good-output paths. Existing
   focused cache gates alone do not close this integrated acceptance item.

**KI defect track — owner decision, 2026-11-30:** open actual implementation
defects in the [KI register](WIO_KNOWN_ISSUES.md), including KI-021 through KI-033,
belong to **0.20.x**, not a later std/frontend polish deferral. Audit older
KI-005/KI-006/KI-011/KI-016/KI-017 states and reproducers as applicable; retain
already-fixed entries as history rather than reopening them by identifier.
The interim KI-011 workaround is not underlying architecture closure. A frontend
location does not move an existing bug to 0.21.x, and module/native involvement
does not move its bugfix to the separate 0.23.x SDK-kit expansion.

Distinguish actual defects from performance work, missing evidence, intentional
unsupported features and target-contract migrations. KI performance records do
not pull the heavy optimization families forward. Fix supported-behavior bugs
with focused regressions; do not bless mismatches, weaken tests or remove warning
markers as a substitute for a fix. Any explicitly unsupported boundary needs
the owner's disposition, not an automatic "documented, therefore closed" label.

The native warm-preparation/latency gate in section 2.3 and platform/distribution
follow-ups remain alongside these nine items. Accepted safe macOS cache bypass
must not be misreported as cache parity. The ledger refines existing scope; it
does not mark the 0.20.x family closed or reopen the published 0.20.9 payload.

**0.21.x boundary:** complete, reconcile and polish the already accepted
language/std/frontend contracts (including Result-first APIs, bracket-only
attributes, PascalCase `Std` realms, rune/text integration, lifetime and
initialization rules). It is not a holding area for the known current-behavior
bugs above. Persistent language-service/editor work and the full diagnostic
system remain in 0.22.x; heavy optimization retains its existing release order.

### Consolidated remaining 0.20.x deliveries (accepted 2026-12-04)

Published 0.20.0 through 0.20.22 keep their original identities. The table below
supersedes the earlier one-defect-per-release future mapping through 0.20.35;
the KI and 20X identifiers remain stable. Nearby implementations share a
development/test cycle and one final distribution build rather than repeatedly
packaging almost identical revisions.

| Release | Combined implementation scope |
| --- | --- |
| **0.20.23** | Not published as a separate core release. Its KI-033 bound-method and KI-034 Task fixes are carried into 0.20.24; the flagged candidate is not a supported download. |
| **0.20.24** | Combined callable/task and native module lifecycle/ABI delivery: includes 0.20.23 fixes, actual KI-011 initialization/teardown correction, and fresh qualification of KI-013/KI-014/KI-015 native candidates. |
| **0.20.25** | Shared frontend: 20X-01 source/diagnostics/lexer/parser/AST targets and 20X-02 reusable name/type resolution and semantic frontend API. |
| **0.20.26** | IR/pipeline boundaries: 20X-03 Typed/Lowered WIR production, verification and ownership; 20X-04 thin backend/driver orchestration with correct check/emit/build stopping points. |
| **0.20.27** | Build/artifact safety: remaining native warm-preparation/latency gate, KI-016 long staging paths, KI-017 Unicode wrappers, and 20X-07 cancellation/process-tree/temp/lock/last-good-output lifecycle. |
| **0.20.28** | Correctness insertion: separate declaration/name collection from callable and field signatures; resolve application system ownership after the import closure, with native/VM lifecycle parity. Audit and safely clean reproducible build outputs, rebuild from clean outputs, and repair crawlable web documentation/AI-reader entry points. External module implementation remains deferred. |
| **0.20.29** | Daily CLI contract: 20X-05 discovery/manifest/config/file-library/path/argv behavior and 20X-06 exit/stdout/stderr/quiet/verbose/color/machine output. Full diagnostic redesign stays in 0.22.x. |
| **0.20.30** | Completed scoped acceptance/closure: KI-005 docs/register consistency; installed Windows check/build/run/test/package, console, native interop, VM/native OpenGL and static libraries; KI-036 nullable opaque ABI identity, KI-037 exact console bytes, KI-038 prefix Result calls, KI-039 temporary Result cleanup and KI-040 Windows argv quoting. Three-platform closure gates pass at 52445f13. Installer extraction uses owned staging. See the closure checklist for receipts and unsupported platform/hardware boundaries. |
| **0.20.31** | Direct local source packages: manifest identity/version/source root/facade, path dependencies and owning-package import resolution. |
| **0.20.32** | Wio-written position-aware manifest parser and validated typed manifest model; public/internal module and symbol boundaries; canonical module identity and frontend/IR ownership metadata. |
| **0.20.33** | Transitive dependency graph, diamond deduplication, cycles/version/source conflicts, optional exact SemVer edge requirements, direct-owner access and graph relocation/CWD behavior. |
| **0.20.34** | Native build input/configuration/cache composition, real Window/Graphics consumers and installed native/VM acceptance. Early source-package core closes here, not in an additional evidence-only release. |
| **0.20.35** | Owner-approved corrective closeout: fix Lowered model hierarchy helper ownership/GNU static linking (#71); repair Playground stdout/stderr cache assertions and independently verify real warm reuse, quiet output, flag invalidation and failed-build preservation (#72). Relevant platform CI and installed distribution acceptance precede publication. No new language/std scope. |

20X-08 impact-based test selection was delivered in 0.20.11 and applies to every
slice, not another future release. Keep the accepted macOS safe cache bypass;
it is not cache parity. The final closure row is an acceptance milestone: if it
only adds evidence and no releasable product change, attach that evidence to
the latest qualified patch rather than publishing an artificial empty release.

The 2026-12-11 owner decision keeps 0.20.30 as the existing scope's clean baseline,
then permits source-package work in 0.20.31+ without reopening its accepted
correctness gates or changing the 0.21.x plan. Window/Graphics/GUI/Audio are
independently versioned optional repositories; WioIDE is a separate application.
See [the package/ecosystem contract](WIO_PACKAGE_ECOSYSTEM_PLAN.md) for accepted
import ergonomics, native-state ownership, directory layout and delivery order.

Owner decision (2026-12-05): the public core version sequence skips directly
from 0.20.22 to 0.20.24. The 0.20.23 Windows candidate remains withheld following
a Defender detection and has been submitted for vendor review. This is not a
confirmed false positive. Changing the version does not waive security checks:
0.20.24 needs its own qualified binaries and packaging acceptance. Do not
restore, redistribute or reuse the flagged executable as the new release.

Build the necessary compiler/runner/unit targets during implementation, run
focused regressions as each change lands, then qualify the combined transitive
scope. Freeze source before the final distribution/installer/VSIX/web pass.
Tiny follow-ups rerun changed and transitively affected gates; report reused
commit/platform evidence separately from fresh tests. A combined patch is not
permission to omit affected ownership, ABI or cancellation consumers.

The later **0.24.x / 0.25.x / 0.26.x** heavy optimization families do not move
forward; they are distinct from patches **0.20.24 / 0.20.25 / 0.20.26** here.

### Accepted std-first 0.21.x patch train (2026-12-13)

Owner approved the reordered 21 implementation slices below after 0.20.35.
The scope is preserved; std API/contracts precede the remaining language work.
Numbers are delivery targets, not permission for empty evidence-only releases.
Every change migrates affected current consumers, tests and EN/TR references
together. Heavy optimization retains 0.24.x/0.25.x/0.26.x.

| Release | Implementation boundary |
| --- | --- |
| **0.21.0** | Canonical PascalCase Std realms/public exposure, nonredundant type paths, case-sensitive imports and consumer migration. PascalCase .wio filenames in std and maintained tooling/CLI/scripts; native C/C++ names are unchanged. |
| **0.21.1** | Result/error-domain/code/UnitResult and ordinary/forced/propagating call consistency. Explicit user Option remains supported. Implementation/qualification: [Result contract foundation](WIO_0_21_1_RELEASE_CHECKLIST.md). |
| **0.21.2** | Bracket attributes in std, maintained consumers, project templates and both binding generators. Preserve scoped headers and legacy parser acceptance. See [source and generator checks](WIO_0_21_2_RELEASE_CHECKLIST.md). |
| **0.21.3** | Inventory, adopt the [140-column Std profile](WIO_STYLE_GUIDE.md), enforce source checks and apply safe mechanical changes. |
| **0.21.4** | Remove proven unused std helpers, wrappers and files after consumer review. |
| **0.21.5** | Justified std module/implementation consolidation, including sort/algorithms. |
| **0.21.6** | Organize surviving public/internal/native std declarations and physical sources. Review visibility and canonical public names with consumers. |
| **0.21.7** | Finish style conformance on the reorganized surface, including documentation, access and formatting. Fold into 0.21.6 if no implementation remains. |
| **0.21.8** | Result-first builtin/container retrieval for arrays, dictionaries, spans/views and string/text. |
| **0.21.9** | Remaining fallible std APIs: I/O, parsing, serialization/JSON; replace redundant Try/Result/Raw alternatives while preserving distinct capabilities. |
| **0.21.10** | Rune/scalar literals, Unicode-safe text indexing/editing and nonallocating scalar/grapheme iteration; include required language support atomically. |
| **0.21.11** | Duration/literal sugar and time/async timeout, cancellation and Await/Block/Poll contracts. |
| **0.21.12** | Fit/cast conversion matrix and defined checked numeric operations. |
| **0.21.13** | Literal inference, defaults, fixed-array sizing, empty arrays and const string/text completion. |
| **0.21.14** | Explicit ref/view depth, deref, borrow/lifetime/cleanup and invalidation rules. |
| **0.21.15** | Static members/global initialization, specialization identity and teardown. |
| **0.21.16** | Loop/while migration, range membership and genuine marker-flag use. |
| **0.21.17** | Retire legacy attribute attachment and close typed interfaces/composition/Pre/Post/Around contracts. Scoped using cpp::header stays. |
| **0.21.18** | Typed compile-time target/features/const-if, selected dependencies, cache/ABI/portable-bytecode identity. |
| **0.21.19** | Pure bounded const-fn evaluation and explicit operation/recursion/memory limits. |
| **0.21.20** | Retire remaining temporary compatibility paths, close real migration gaps and integrated acceptance. Do not create a release containing only evidence. |

Later language changes must update affected std consumers in the same patch,
not accumulate another deferred std migration. Existing behavior is audited,
not reimplemented merely to fill a row. Outstanding exact syntax/API choices in
the decision record stay explicit until resolved; no arbitrary metaprogramming,
Unicode identifiers, cycle collector or full SDK/IDE implementation is implied.

The PascalCase filename convention applies to maintained std/tooling sources
(including CLI and scripts/wio), not arbitrary user project files, C/C++ headers,
native symbol names, historical releases or a mandatory physical Std directory.

### Manifest and CLI product sugar (owner approved 2026-12-05)

Track **CLI-M01**, **CLI-T01** and **CLI-U01** in TODOLIST as explicit work,
not an ambiguous generic CLI-polish checkbox. `0.20.26` retains 20X-03/04;
`0.20.29` remains existing command-contract hardening, not an unannounced
test-framework/self-updater implementation sprint.

- **0.22.x:** additive makewio project SemVer versus a separate toolchain
  pin/requirement; conventional test discovery, optional inherited suites,
  function-level `[Test]` discovery and explicit backend/timeout/filter policy.
  Migrate to user `wio test run/list` and contributor `wio dev test` without
  silently changing existing command meanings. Running both backends is not
  automatically differential equality. Discovery/check never executes hooks.
- **0.22.x:** project `version show/set/bump`, useful benchmark dispatch
  (`wio bench ...`) and maintainer-tool dispatch (`wio tool version ...`). Reuse
  tools/SemVer logic; project metadata is not the maintainer release registry.
  No implicit Git/tag/publish actions and no second configuration language.
- **0.23.x:** `wio update latest|X.Y.Z` for the installation, distinct from
  dependency updates. Freeze platform/channel and trust policy, Windows in-use
  handling, install permissions, atomic replacement/rollback and pin/settings
  preservation. Integrity verification must not bypass security protections.

These are accepted planning directions, not implemented commands/manifest fields
in 0.20.26. Exact schema defaults, test signatures/async behavior, compatibility
aliases and updater trust/install policy are implementation acceptance decisions.

### Unicode scalar/text ergonomics (accepted 2026-11-30)

Treat a dedicated Unicode scalar value and usable text indexing/construction as
`0.21.x` language/std closure, not a feature deferred until optimization. Audit
the existing text surface first; implement the accepted scalar type `rune` and settle literal/index/error
contracts, then deliver the needed Unicode-safe append/edit and nonallocating
iteration paths. The owner confirmed the `rune` name as a required pre-v1
contract; `u'🌍'` and exact API spellings remain proposals, not current syntax. Keep scalar,
byte, grapheme and display-column units distinct, Result-first failures explicit,
and both backends consistent. Do not inherit platform-specific wchar_t layout.
See the [scalar/text contract work](WIO_V1_SURFACE_CONSOLIDATION_PLAN.md#unicode-scalar-and-text-ergonomics-closure).

Required native/SDK support or explicit capability rejection accompanies the
language change; full hosting qualification remains in `0.23.x`. Complexity and
allocation baselines accompany implementation; heavy native/std, VM and compiler
optimization remain in `0.24.x`, `0.25.x` and `0.26.x` respectively. This refines
the existing Unicode gate and does not create another release family.

### Website reference and bilingual polish (accepted 2026-11-28)

Complete the learning/reference website alongside the IDE/tooling and product
closure work, before starting the heavy optimization families. This is part of
the existing documentation/product gates, not an additional release family.

- Provide exactly two supported site languages initially: English and Turkish.
  Localization covers navigation, search, controls, examples and explanations,
  every documentation page, std/builtin references, release content and IDE/tool
  installation instructions, not only the landing page.
- Explain the language's supported behavior systematically, including ownership,
  initialization, conversions, failure, async and native boundaries. The reference
  must be usable by the language author as well as new users; an index of source
  signatures is not a substitute for explanations.
- Document all public std functions/types/enums, attributes and user-facing
  builtins with purpose, parameters, return values, errors, relevant lifetime or
  ownership rules, restrictions and runnable examples. Keep internal/compatibility
  declarations clearly distinct from recommended APIs.
- Add the shipped IDE/editor tools and their setup paths as those clients reach
  their release gates. Keep reference coverage and both translations aligned
  with each documented release; identify missing/stale translations explicitly.
- Finish the reference-inspired interaction/motion pass, including usable
  navigation previews and visible scroll transitions, with keyboard, mobile and
  reduced-motion behavior. The current website is not the final visual gate.

A live compiler/playground remains a proposed website feature. An initial
release-aligned check/VM-run service needs isolated execution, bounded time,
memory/output, network restrictions and an agreed hosting budget before public
execution is enabled. No paid execution service is authorized by this note.
This planning work does not reopen the released 0.20.5 patch or interrupt the
remaining 0.20.x build-path work.

### Language review notes for 0.21.x

Core directions were accepted on 2026-12-04, including explicit deref,
fit/cast separation, checked integer arithmetic, conditional/unconditional loop,
Duration/seconds-literal sugar and the bounded compile-time target/evaluator
model. See the decision record for all stable IDs and pending detailed matrices.
V1 direct builtin indexing remains checked/panicking with recoverable Result
retrieval; broader Result-valued operators and general outside-function
precompile execution are post-v1 candidates. Cycle collection is routed post-v1
under the owner's substantial-work condition, not declared unnecessary. Exact
weak-reference scope, optional `const when`, reference-member token and async
result table are not silently finalized by this note.

The 2026-11-28 draft review adds eight pending contract/migration tasks to the
existing language/std workstream: flag tokens versus empty components,
`fit`/`cast`, explicit reference depth, static member support, empty arrays,
range membership, a distinct duration type with contextual float sugar, and
`loop` replacing `while` before v1. The
[consolidation plan](WIO_V1_SURFACE_CONSOLIDATION_PLAN.md#4-language-contract-review-before-optimization)
records the decision boundaries and acceptance work. These notes do not claim
that the new behavior is already implemented or start another release family.

### Documentation rebuild before heavy optimization

Rebuild the current language, std, builtin, attribute, CLI, SDK and tooling
documentation from the stabilized contracts and release conformance evidence,
not by merely polishing the old draft. Keep descriptions synchronized with
each 0.21.x migration, integrate IDE/tooling material in 0.22.x and close the
complete reference in 0.23.x **before 0.24.x optimization begins**.

Cover grammar, typing, inference, evaluation, conversions, references/lifetimes,
initialization, cleanup, errors and native/async boundaries systematically.
Explain every public API and user-facing builtin/attribute with behavior,
restrictions, edge cases and runnable examples, not signatures alone. Verify
positive examples and expected diagnostics against the documented release.
Track feature/API coverage so omissions and contradictory claims are visible.
Provide the whole current reference and learning site in English and Turkish,
including examples, navigation and IDE setup, as required above.

Keep historical release notes, specifications and measurement evidence as
clearly version-labelled archives rather than erasing history. Superseded drafts
must not compete with the current authoritative reference or appear as current
guidance in navigation/search. After this rebuild, optimization patches update
affected documentation and measurements without restarting the entire rewrite.

### Historical planning scopes (v0.13-v0.19)

The former release-number assignments below are retained for provenance and
their original qualification notes. Route unfinished requirements through the
approved table above; these historical headings do not override that order or
assert what a newer release actually shipped.

### v0.13.0 - Language Coherence

Status: **released on 2026-08-22**. The 0.13 SDK foundation was intentionally
pulled forward so the compiler, runtime, std, CLI, SDK, editor, documentation,
and release metadata could share one product-version contract. The deeper
nested-value and native-lifetime work remains assigned to the later slices
below.

Goal: turn the work currently accumulated after `v0.12.0` into one internally
consistent language release.

Required scope:

- freeze the first-class `text` primitive, Unicode literals, `string`/`text`
  constants, and corresponding generic arguments;
- finish deterministic generic specialization and extension lookup edge cases;
- freeze the compact typed-attribute surface, including named arguments and
  clear legacy-syntax migration diagnostics;
- reconcile initialization, conversion, matching, enum/flagset, reflection,
  application, async, and native semantics across implementation and docs;
- update the versioned specification and stable/experimental feature tables;
- align the VS Code grammar, snippets, diagnostics, and product version;
- establish the shared editor/version contract used by the later Visual Studio
  and Rider/CLion clients;
- close stale documentation claims such as scalar-only `const` and obsolete
  async executor descriptions.

Exit gate: the changed language corpus passes on Windows and Ubuntu, sanitizer
coverage stays green, and every newly stable construct has a normative rule,
positive test, negative test, and generated-C++ validation where applicable.

### v0.14.0 - Standard Library and SDK Value Parity

Goal: make stable Wio values behave consistently inside Wio and across the host
boundary.

Status: released as `v0.14.0`; Windows, Ubuntu, and sanitizer qualification
passed.

Required scope:

- publish the SDK product version, ABI revision, capability query, and complete
  supported/unsupported type inventory;
- add SDK value parity for `text`, `Option`, `Result`, unit results, tuples,
  arrays, maps, sets, queues, spans/views, and nested combinations;
- expose concrete generic and const-generic descriptors and instantiation data;
- replace runtime surprises for unsupported public exports with compile-time
  diagnostics;
- finish stable std correctness work for Unicode normalization, JSON bounds and
  integer behavior, serialization traits, regex records/safety, numeric/hash/
  random/time vectors, and container invariants;
- add cross-platform conformance vectors for the changed std and SDK surface.

Exit gate: every stable value category has round-trip C ABI and C++ SDK tests,
or a documented compile-time rejection. No exported field path reports a
runtime “not yet supported” error.

### v0.15.0 - Typed and Behavioral Attributes

Goal: replace the parallel built-in/user annotation mechanisms with one
powerful, inspectable attribute system before application hosting expands.

Status: **frozen for release on 2026-08-25**. The method-only checked-derive
boundary and the rejection of async `around` are intentional 0.15 limits, not
silent partial implementations.

Required scope:

- canonical declaration-leading `[Attribute]` syntax, grouped/stacked lists,
  qualified names, named arguments, and the existing scoped `using` activation;
- one normalized typed model for built-ins and user declarations, including
  target policy, defaults, retention, repetition, inheritance, conflicts, and
  folded structural arguments;
- deterministic validation and checked derive processors without unrestricted
  token or AST mutation;
- separate typed pre, post, finally, and around processor interfaces, including
  entry guards, result mapping, guaranteed exit, explicit ordering, and effect
  declarations;
- user attributes composed from existing attributes, with normalized target,
  requirement, allow-list, conflict, exclusivity, cardinality, and ordering
  constraints;
- declarations for every compiler-known attribute and processor interface in
  `std::attribute`, including native/export and their compatibility rules;
- callback receiver-liveness contracts, including wrappers whose native peer
  has already been destroyed;
- sync/async phase, ownership, cancellation, thread-affinity, and ABI rules for
  every behavioral processor;
- runtime reflection and C++ SDK metadata for normalized applications and
  behavioral pipelines;
- formatter, migration, inspection, documentation, and editor support, with
  all maintained source/generated examples emitting bracket syntax.

Exit gate: built-in attributes no longer use a privileged parallel path;
metadata, validation, derive, and behavioral examples pass on Windows and
Ubuntu; expansions are deterministic and visible to diagnostics/tooling; and
ordinary project source needs neither `@Name(...)` nor postfix `with`.

The normative delivery contract is
[`WIO_ATTRIBUTE_SYSTEM_PLAN.md`](./WIO_ATTRIBUTE_SYSTEM_PLAN.md).

### v0.16.0 - Ownership, Callbacks, Async, and Application Hosting

Goal: freeze how real applications and native hosts own work and state.

Required scope:

- lifetime-safe `ref`/`view` export and callback userdata rules;
- native callback/event-loop entry, panic containment, thread entry, and
  main-thread affinity;
- a clear move-only/native-resource story for the stable boundary;
- host SDK task polling, completion callbacks, cancellation, deadlines, and
  main-executor pumping;
- application/system resources, explicit and fixed schedules, headless
  contexts, deterministic start/update/close, and host-driven lifecycle;
- cancellation-aware process/filesystem/network operations and clean runtime
  shutdown on the supported portable backend.

Exit gate: console, desktop/event-loop, game-loop, service/tool, and native-host
acceptance scenarios prove that waiting is explicit, frame polling never blocks
implicitly, cancellation is observable, and shutdown does not leak work.

### v0.17.0 - Reflection, Reload, ABI, and Platforms

Goal: make metadata and binary integration dependable outside the compiler's
own test process.

Required scope:

- canonical application/system bodies use ordinary fields and functions;
  lifecycle and schedule intent use `[Start]`, `[Update]`, `[Close]`,
  `[Fixed]`, `[After]`, and `[Main]`, with legacy v0.16 syntax retained through
  a documented migration window;
- method, parameter, generic, const-generic, attribute, field, and type metadata
  with stable identifiers;
- dynamic get/set/invoke for supported stable values;
- reload generation, stale-handle rejection, state migration policy, and
  capability negotiation;
- independent C/C++ layout and calling-convention probes;
- shared/static/PIC and debug/release qualification;
- Windows, Linux, and macOS coverage, with GCC/Clang/MSVC and x64/arm64 coverage
  where the supported toolchain permits it.

Exit gate: SDK consumers built independently from the compiler agree on layout,
calling convention, ownership, reflection, and reload behavior across the
supported release matrix.

### v0.18.0 - Packages and Release Engineering

Goal: make a Wio dependency installable and a Wio release reproducible.

Required scope:

- `wio add`, `remove`, `update`, and `restore` with lockfiles, path/Git/registry
  dependencies, checksums, an offline cache, platform variants, and deterministic
  resolution;
- the minimum binding-importer support needed by the first package set;
- initial maintained packages for the C ABI helper and representative raylib/
  SDL native application flows; further packages remain additive;
- normalized build inputs, manifests/SBOM, checksums, provenance, signed release
  metadata, upgrade/uninstall testing, and preview/stable channels;
- Windows, Linux, and macOS archives/installers with Unicode/space path and
  non-admin install coverage.

Exit gate: a clean machine can restore, build, test, package, install, upgrade,
and uninstall a pinned project without relying on the source checkout.

### v0.19.0 - Developer Experience and Product Closure

Goal: remove the daily workflow gaps that would make a stable language feel
unfinished.

Required scope:

- canonical deterministic `wio fmt` and baseline `wio lint`;
- stable diagnostic codes, primary/secondary spans, notes, fix-its, and
  terminal/JSON rendering;
- compiler-owned language-service support sufficient for diagnostics,
  completion, hover, navigation, symbols, semantic tokens, formatting, and
  workspace imports;
- qualify our Wio-native IDE baseline using that same language service rather
  than independent semantic implementations; maintain VS Code support, with
  new Visual Studio and shared Rider/CLion clients deferred post-v1;
- consistent CLI exits, quiet/verbose/color policy, cancellation, help, config
  precedence, and machine output;
- maintained templates for console, library, native library, desktop app,
  service, tests, bindings, and SDK hosts;
- versioned documentation navigation and migration guides on `wio-web`;
- product-version alignment across all shipped repositories and artifacts;
- packaged install, upgrade, uninstall, and compatibility checks for the
  shipped Wio-native IDE and VS Code scope; deferred clients are not v1 gates.

Exit gate (updated 2026-12-10): the Wio-native IDE baseline uses compiler-owned
semantics rather than an independent approximation, and each maintained template
is continuously smoke-tested from an installed toolchain. Preserve existing
VS Code support, but its new semantic-service/feature rollout is post-v1, like
new Visual Studio/Rider/CLion integrations; it is not an additional v1 gate.

### Final Pre-Beta Stage - Heavy Optimization And Performance Acceptance

The approved 2026-11-27 train places remaining heavy optimization after the
`0.20.x`-`0.23.x` usability, contract, IDE/tooling and SDK/product closure:
generated C++/runtime in `0.24.x` (targeting 5-10% overhead versus equivalent
optimized C++ where feasible), current non-JIT VM runtime in `0.25.x`, then the
compilation/preparation pipeline in `0.26.x`. See
[`WIO_BACKEND_OPTIMIZATION_PLAN.md`](./WIO_BACKEND_OPTIMIZATION_PLAN.md).
This explicitly supersedes their former immediate-after-backend scheduling;
existing progress and gate identities are unchanged. Final integrated acceptance
requalifies their combined budgets before beta/RC/stable, not a fourth heavy
optimization package. Severe regressions are fixed when found.

Required scope:

- establish reproducible baselines for compiler stages, generated native code,
  VM execution, std/Unicode, native bridges, and SDK hosts;
- optimize measured hotspots in the semantic analyzer, Typed WIR, Lowered WIR,
  code generation, allocations, copies, and repeated work;
- remove avoidable generated-code/runtime machinery, string/container copies,
  retain/release traffic, dispatch costs, and native-boundary overhead without
  weakening ownership, lifetime, overflow, or Unicode semantics;
- qualify cold/warm/incremental build time, generated and binary size, runtime,
  peak memory, allocations, and startup separately in Debug and Release;
- include Mandelbrot compute-only, formatting-only, and end-to-end workloads,
  compared with equivalent hand-written C++ under matching build settings;
- enforce reviewed numeric budgets and regression thresholds in release gates,
  with reproducible commands, toolchain versions, inputs, and correctness checks.

Exit gate: all agreed budgets pass on the supported platform matrix, all
correctness/ownership gates remain green, and measured regressions have been
fixed or explicitly reviewed against those budgets. A faster native build flag
alone does not close this stage; usable Debug performance and VM-specific costs
must also be qualified. JIT remains post-v1. Detailed measurement scope is in
[`WIO_PERFORMANCE.md`](./WIO_PERFORMANCE.md#8-final-pre-v1-optimization-stage).

### v1.0.0-beta.1 - Feature Complete

All mandatory v1 surface is implemented. Large new stable features stop here.
The beta period is for real-project qualification, migration feedback,
documentation completion, performance regression qualification against the
pre-beta baselines, and fixing compatibility mistakes while changes are still
possible.

### v1.0.0-rc.1 - Frozen Candidate

Only release blockers enter: correctness, compatibility, security,
diagnostics, documentation, packaging, and installation fixes. The RC must pass
upgrade/reinstall tests, old-host capability negotiation, the full platform
matrix, and every validation-portfolio project.

More RCs may be cut when evidence requires them; the criteria do not weaken.

### v1.0.0 - Stable

The stable tag is created only after all gates below are green, published
artifacts match their checksums/provenance, the versioned site is live, and the
release notes accurately distinguish stable, experimental, deprecated, and
post-v1 work.

---

## 4. Cross-Release Gates

| Gate | Required by |
| --- | --- |
| Normative language/std contract matches implementation | `0.21.x`; maintained throughout later releases |
| Stable value SDK round trips | `0.23.x` |
| Typed metadata/validation/derive/behavioral attributes | `0.21.x` language contract; `0.23.x` host closure |
| Ownership/callback/async/application host acceptance | `0.21.x` language rules; `0.23.x` host acceptance |
| Reflection/reload/ABI/platform matrix | `0.23.x` |
| Reproducible package and installed-toolchain workflow | `0.23.x` |
| Formatter, diagnostics, language service, templates, docs alignment | `0.22.x`; product qualification in `0.23.x` |
| Integrated heavy optimization and measured performance budgets | native `0.24.x`, VM `0.25.x`, compile/build `0.26.x`; accepted before beta |
| Result-first std, bracket-only attachment and standardized/optimized std pass | contract/style/API `0.21.x`; native internals `0.24.x`; final requalification |
| Real-world portfolio, compatibility and migration sign-off | beta/RC |
| Signed, checksummed, provenance-backed release artifacts | RC/stable |

Every release also requires:

- changed tests green on every platform the change affects;
- no unresolved P0/P1 correctness or security defect in its frozen scope;
- changelog, specification, reference docs, examples, and editor surface updated;
- compiler/runtime/std/CLI/SDK/editor/site version metadata checked together.

### 4.1 Impact-based release validation (accepted 2026-11-27)

Validation follows the change's actual dependency/behavior impact, not simply
the number of modified files or the fact that a release tag is being created.
This decision changes test-selection policy, not the v1 feature gates, backend
pass identities, or a claim that CI selection is already implemented.

- **Focused patch releases**, such as `0.19.N`: run affected existing tests and
  new/updated regressions on the platforms/backends the change affects. A full
  suite is not required merely because this is a release. Include transitive
  consumers of shared semantic, IR, runtime, ABI or build infrastructure, not
  only tests next to the changed file.
- **Broader patch releases**: plan a bounded relevant regression set, normally
  about **50-100 tests**, covering the affected subsystems and their boundaries.
  This is a planning budget, not a minimum to fill with unrelated tests or an
  arbitrary cutoff that permits dropping required coverage. If the impact cannot
  be qualified within that budget, split the patch, move the broad change to a
  minor release, or explicitly review a larger validation scope before release.
- **Minor transitions**, such as `0.19.N -> 0.20.0`: run the full maintained test
  suite against the new contract and supported release platform/configuration
  matrix, including applicable native/VM and installed-artifact gates. Record
  intentional exclusions/unsupported cases; do not silently count them as passes.
- **No affected executable behavior**: runtime/compiler tests need not be rerun
  when an impact assessment establishes that their code, inputs, dependencies
  and configuration are unchanged. Use relevant documentation/link/schema or
  packaging checks instead where applicable. A behavior-preserving refactor can
  still affect compilation, linking or execution and needs corresponding checks.
- **Changed/removed contracts**: migrate affected fixtures and expectations to
  the approved new behavior, adding explicit rejection/migration tests for retired
  features as appropriate. Preserve coverage of surviving semantics; do not
  weaken assertions or delete regressions merely to obtain a green run.

For every release, record the base/tested commit, affected areas, selected test
names or labels and rationale, actual platform/backend execution counts/results,
and deliberately omitted suites. Reused evidence must identify its revision and
why the relevant execution inputs remain unchanged; a selective patch pass must
not be reported as a new full-suite pass. An unknown or broad impact requires
triage, not an unsupported assertion that no tests can be affected.

Benchmark sampling/per-update optimization evidence remains governed separately
by [the optimization plan](WIO_BACKEND_OPTIMIZATION_PLAN.md); this test-selection
decision alone does not reduce sample counts or turn old measurements into fresh
performance evidence. The approved remaining release-family order is recorded
in section 3; validation policy does not change its scope or completion state.

#### Maintainer selector delivered in 0.20.11

The 0.20.12 follow-up closes KI-026 (finite numeric fit parity). Its reviewed
patch boundary is the Convert/NumericFit execution branch and the shared
numeric fit helper used by native code generation. NumericWiden, the bytecode
format/ABI, ownership and native dispatch are unchanged. The focused
`numeric-fit.yml` workflow runs the raw-codec boundary matrix, a real Wio
native/VM parity program, existing fit/char/generic/implicit-narrowing gates,
the C++ backend/scalar consumers, version contract and paired reference checks
on Windows, Linux and Intel macOS. This is scoped qualification, not a full
suite or a performance pass. The broad runtime/codegen path mappings remain
conservative; they are not narrowed just to make this patch's selector green.

The 0.20.13 follow-up closes KI-022. Its implementation boundary is VM default
function-value construction, not weakening place initialization/mutability or
changing std resource ownership semantics. `owned-resources.yml` qualifies
source-level Owned scope/global behavior on native and VM, raw-codec default
callable/global-state behavior and negative place-write guards, existing
callable/object/exceptional cleanup consumers and paired reference/version
checks on Windows, Linux and Intel macOS. This remains scoped qualification;
unrelated suites and performance measurements are not claimed as fresh passes.

The 0.20.14 patch closes KI-023's array Get raw-result/bounds defect using the
canonical Option result layout, without changing At, raw ArrayGet or the
planned Result-first API transition. Its scoped `array-get.yml` gates cover
Some/None, values versus object handles, bounds safety, recursive payload
lifetime, existing container/value/callable consumers and reference/version
contracts. Qualification also discovered KI-031 in an independent Some-based
object-return chain. Its failing source and destructor assertion are retained;
it stays open under 0.20.x and is not claimed fixed or hidden by the passing
Get regression that binds object payloads explicitly.

The 0.20.15 patch repairs KI-021 concrete generic return validation and the
related KI-024 VM pack-storage execution path. Native/VM gates compare construction,
access, mutation, object lifetime and exact component destructor traces. Singleton
Tuple dispatch surfaced KI-032; its retained reproducer is subsequently fixed
by 0.20.18, rather than excluded from qualification.
The patch also adds the Wio-written `tools/wio-version` maintainer tool, including
read-only plans, explicit writes, SemVer/reset rules, companion sync, drift checks,
exclusive locks, per-file atomic replacement and handled-error rollback. SDK
version assertions derive from CMake rather than duplicating patch numbers;
installer fallback versions are no longer stale implicit defaults. The cleanup
tools qualify explicit retirement of old build products without recursively
deleting source/dependency/history directories. These are scoped correctness and
maintainer-workflow gates, not a full-suite or performance qualification.

The 0.20.16 patch closes KI-025 and KI-028's concrete nullable-flow/field-place
defects. A shared true/false fact model covers compound logical conditions,
guards, branches, conditional expressions and while bodies without restoring
proofs invalidated by writes. Calls conservatively invalidate mutable/global
proofs. Object field places explicitly unwrap proven nullable receivers and
evaluate their receiver once. The scoped `nullable-flow.yml` gates include the
retained original reproducers, negative invalidation cases, control-flow/WIR/C++
consumers, previous ownership/container parity and version/reference checks on
Windows, Linux and Intel macOS. Reusing the receiver while preserving its
temporary owner also fixes the observed KI-031 double-call/cleanup defect;
the original reduced source and additional receiver lifetime cases are retained.
Neither full-suite nor performance qualification is claimed by this patch.

The 0.20.18 patch closes KI-032's short-pack canonical method dispatch. Concrete
empty packs, unavailable owner-pack signatures, retained dispatch slots,
reflection and singleton construction/copy discrimination have focused native
and VM coverage. It does not close generic-owner bound method values (new
KI-033), heavy optimization, or SDK-kit tuple marshalling acceptance.

The 0.20.19 patch closes KI-006's actionable source escape boundary: known local
ref/view captures cannot escape via callback returns, tracked aliases/branches,
direct callable forwarding or global/outer-scope assignment. Owning captures,
retained self and in-scope borrowed calls keep their existing ownership behavior.
This is intraprocedural validation, not interprocedural retention inference or a
claim that the entire lifetime/alias matrix is complete. Unknown native/callee
retention and indirect heap/container mutation remain subject to the existing
lifetime contract and v1 qualification; they are not made safe by accepting a
source file. Scoped native/VM consumers and rejection gates qualify this patch,
not a full-suite or heavy optimization pass.

The 0.20.20 patch closes KI-027's retained cancellation recipe by implementing
VM Task.Block and correcting recursive execution-gate release at synchronous
task/native callback boundaries. Shutdown can join producer completions without
holding their reentry gate; producer waits retain main-executor pumping. Scoped
gates cover cancellation outcomes, repeated/copied Block values, nested eager
execution and cleanup, plus affected callable/callback/coroutine consumers.
No std API/signature, Result-first migration, native ABI or bytecode encoding
changes are included. The independently reproduced remaining task-member
status/control surface is KI-034 and remains in 0.20.x, not silently deferred
to the 0.21.x language/std contract migration. No heavy performance or full-suite
qualification is claimed.

The 0.20.21 patch closes KI-029 with immediate-index array projection, canonical
generic binding types and explicit guard/arm/subject cleanup. Array construction
also removes backend-specific extra lifecycle copies. Selected pattern,
container, lifecycle and native/VM parity gates qualify this patch; this is not
a heavy optimization pass or full-suite claim. KI-030 was kept for the following
patch rather than folded into 0.20.21.

The 0.20.22 patch closes KI-030 by executing serialized behavioral metadata in
the VM call path, with per-invocation processor ownership, at-most-once Proceed,
phase ordering, async frame lifetime and exceptional/cancellation cleanup.
Scope-selected native/VM and malformed-bytecode/resource-limit gates qualify
this correction. It does not implement the future Result-valued skip policy,
change bytecode encoding, or close KI-034's remaining task-member intrinsics.

The consolidated 0.20.23 patch closes KI-033's bound generic-owner method
values and KI-034's current Task member surface together. Bound object/interface
callables retain the receiver and canonical dispatch identity. Task members
preserve terminal observations, snapshots, main-pumped waits and shared-timer
deadline/cancellation cleanup; native Faulted no longer reports cancellation's
internal unwind exception as an ordinary fault. CI run 47391973566 qualifies
source f848ac7b with 33/33 focused tests on Windows, Linux and Intel macOS;
the local Windows gate passed 33/33 in 779.90 seconds. This is selective
transitive qualification, not a full-suite or optimization claim. Follow-up
KI/20X work retains the consolidated 0.20.24-0.20.30 mapping above.

`tools/testing/impact.py` reads the real configured CTest JSON inventory and
`tools/testing/impact-policy.json`. Ordered path rules identify changed areas;
the consumer graph expands shared frontend/IR/runtime changes to downstream
native, VM, SDK and CLI gates. Existing CTest labels remain authoritative.
Registration-derived `scope:*` labels conservatively cover legacy tests without
rewriting their CMake labels; plans distinguish these from actual CTest labels.
Changed direct test inputs and both sides of renames are included. Unmapped
files or areas without registered coverage require review, not a zero-test pass.

Configure the current checkout and build the affected targets first. The tool
does not build code or prove that caller-provided binaries are up to date.
It requires Python 3.9+ and CTest 3.21+ for JUnit evidence. Use a clean worktree
and keep generated plans/reports under an ignored build directory:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target wio_sdk_version_contract_test --config Release
python tools/testing/impact.py plan --base v0.20.10 --build build --config Release --output build/impact/plan.json
python tools/testing/impact.py run --plan build/impact/plan.json --output build/impact/evidence.json
```

The build target above is appropriate for the 0.20.11 tooling/metadata patch,
not a universal prerequisite for compiler changes. Build their affected binaries
before creating the final plan. Changing binaries/configuration after planning
requires a new plan. Explicit `--head` must match the current checkout.

Plan exit code `0` means the focused scope is selected; `2` means a plan was
written but needs scope review; `1` is an input/configuration error. Nothing is
silently truncated at 100 tests. After inspecting the full plan, a maintainer
can explicitly pass `run --accept-review`, split the patch, or use a minor
release. `--policy minor` selects the full maintained inventory; a major/minor
manifest transition forces that policy even if patch mode was requested.

The runner uses an exact numeric CTest selection file, avoiding giant maintained
regexes and Windows command-line limits. Fixture setup/cleanup and declared
test dependencies are explicit in the plan. It checks source revision,
inventory, mapping order, environment/configuration and input fingerprints
before execution, then invalidates apparent passes if inputs changed during
the run. Failed, skipped and unobserved tests are never recorded as passed.

Historical evidence is opt-in through repeated `plan --evidence old.json`
arguments. It is unsigned local/CI data, not cryptographic attestation. A reused
test must be a genuinely passed ancestor result with the same platform,
configuration, environment, tool, mapped source/test closure and built-artifact
fingerprints. These checks are deliberately conservative: version/toolchain or
binary changes can prevent reuse even when the selected functional scope is
small. Shared test sources are conservatively fingerprinted together. Reuse is
reported separately from fresh execution with its original tested commit; it is
never promoted to a new pass or a new full-suite claim. Keep the original fresh
record when reusing evidence again. Without eligible evidence, omitted tests
remain explicitly `notRun`.

This is bounded, non-hermetic provenance, not a snapshot of the operating system
or network. GitHub orchestration metadata is omitted from the environment hash;
credentials/endpoints remain hashed. Unlisted dynamic/external dependencies need
fresh validation. Retained evidence never removes a test selected by current
impact rules: all selected gates execute freshly.

Reports cannot overwrite tracked files, arbitrary existing JSON, their own
selection plan or retained evidence. Raw process environment and configured
CTest environment values are hashed rather than copied into evidence. Test
commands/properties still appear in plans, so do not put credentials in command
arguments. Runtime outputs, SDK/product behavior and benchmark medians are not
changed by this tooling patch. The dedicated impact-selection CI workflow uses
the same planner and runner; existing reviewed release-validation modes remain
available rather than being silently replaced wholesale.
The existing lightweight `reference.yml` dispatcher can invoke it before the
new workflow is present on the default branch:
`gh workflow run reference.yml --ref RELEASE_BRANCH -f impact_selection_only=true -f base=BASE_REVISION`.
The existing paired-reference jobs remain enabled as well; this is not a request
for the compiler/runtime full suite.

---

### 4.2 Single-purpose versioned delivery (accepted 2026-11-27)

Prefer small independently usable patch releases over monolithic std/tooling
updates. Separate attribute spelling migration, style-profile decisions,
mechanical formatting, structural code organization, unused-file removal,
module consolidation and semantic/API or performance changes. Split further
by module when needed; reuse the accepted nine std rules rather than creating
a second style contract. Each completed release slice has its own version,
scope/changelog and section 4.1 validation record. It need not wait for the
entire std workstream to finish, but it must not leave an unusable migration.

Keep directly required consumer/test/docs changes together. Confirm deletion
and import/install dependencies before removing files; expose compatibility
impacts rather than hiding breaking changes under a patch number. Retiring
legacy syntax/API support remains a distinct approved migration step. Small
diffs do not automatically imply a small test dependency closure. See
[the std patch boundaries](WIO_V1_SURFACE_CONSOLIDATION_PLAN.md#single-purpose-independently-released-patches-accepted-2026-11-27).

This records delivery granularity within the approved section 3 families, not
a new v1 gate, a code migration, or a release tag for this documentation change.

## 5. Backlog Routing

The active backlog contains mixed items, so a single item may have a required
v1 core and a post-v1 expansion:

| Backlog area | Pre-v1 routing | Post-v1 remainder |
| --- | --- | --- |
| Language 1, 3, 13, 15, 17 | remaining language contracts in `0.21.x` | value kinds beyond frozen v1 |
| Language 5, 6, 7, 8, 12, 14 | current behavior hardens pre-v1 | advanced meta, ADTs, extension properties, behavioral interception, parallel scheduler |
| Std 1, 3-6, 8 | correctness/stable APIs in `0.21.x`; remaining native internals in `0.24.x` | streaming codecs, schema/patch expansion, time zones, advanced regex backend, streams |
| Std 7, 9, 10 | portable stable foundations qualify pre-v1 | TLS/HTTP/WebSocket, broad OS GUI services, databases/archives/TOML |
| Native/SDK 1-8 | remaining stable SDK/ABI/package/product closure in `0.23.x` | larger package catalog and importer convenience surface |
| CLI 1-4, 7-12 | usability `0.20.x`, tooling `0.22.x`, release workflow `0.23.x` | richer generated-doc portal features |
| CLI 5-6, 8 | correctness-critical cache/test pieces pre-v1 | REPL and advanced incremental/test UX |
| CLI-M01, CLI-T01 | manifest/user-test/project-version and tool dispatch in `0.22.x` | advanced test/suite/benchmark UX beyond frozen contracts |
| CLI-U01 | trustworthy toolchain self-update/install policy in `0.23.x` | broader distribution/channel convenience |
| Editor 1, 3, 5, 7 | shared frontend/language service, Wio-native IDE baseline and maintained VS Code in `0.22.x` | new Visual Studio/Rider/CLion clients, advanced language-service and templates |
| Editor 2, 4, 6 | not a v1 gate | debugger, package intelligence, advanced refactors |
| Performance 1, 4, 5-7 | release baselines and supported-platform safety pre-v1 | deeper optimization and broader matrices |
| Performance 2, 3, 8-9 | dual-backend parity plus bounded generated-code, native compile-time, and runtime costs are pre-v1 gates | JIT, deeper tiering, and optimization beyond the frozen budgets |
| Product 1-5 | compatibility, site integration, governance minimum, and validation portfolio pre-v1 | package portal depth and long-term governance evolution |

The detailed post-v1 destinations are in
[`WIO_POST_V1_ROADMAP.md`](./WIO_POST_V1_ROADMAP.md). Completion state remains
in [`../TODOLIST.md`](../TODOLIST.md), not in this planning document.
