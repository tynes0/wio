# Public reference coverage review

Reviewed: 2026-11-29. Implementation baseline: unchanged 0.20.8.

## Initial review before the publication pass

**The reference is not exhaustive.** The initial consolidation to 38 topic pairs
preserved a useful navigation skeleton but compressed several independent rules
into summaries. A topic existing in the catalog is not evidence that every
behavior, overload, lifetime boundary or failure mode is explained.

This follow-up adds seven focused topic pairs: lexical/literals, numbers,
nullable flow, closures, pattern matching, async recipes and SDK ownership.
The catalog now has 45 topics, with 90 English/Turkish pages. This is a content
expansion, not a declaration that documentation closure has been achieved.

Those counts describe the first follow-up. The final publication pass below
expands this baseline to **49 topics / 98 EN/TR pages**. The initial gap table
is preserved as review history, not as an instruction to keep the publication
blocked after the follow-up material has been added.

## Three separate kinds of coverage

Incremental correction in 0.20.22: KI-030's retained behavioral recipe now runs
its serialized processors in VM invocation. Selected gates cover direct/composed
ordering, nested/skipped/result Around, typed receivers, processor/argument
lifecycle, failures in body/Pre/Post, async suspension and cancellation, and VM
resource limits. Historical counts below are not rewritten as full-suite evidence.

Incremental correction in 0.20.21: KI-029's retained array-pattern recipe now
has separate immediate-index VM projection, canonical generic binding types and
arm/guard/temporary cleanup. Scoped parity includes component value snapshots,
object identity and early returns. Historical 0.20.8 counts below are unchanged;
this does not qualify all patterns, container operations or the full suite.

Incremental correction in 0.20.20: the retained KI-027 cancellation recipe now
has a VM Block execution path and scoped native/VM regression gates, including
pending/ready cancellation and cleanup. Historical counts below retain their
original 0.20.8 scope. This does not qualify the remaining task member intrinsic
surface (KI-034), all async APIs, or a full platform/toolchain suite.

1. **Discovery:** every current std source declaration is indexed, including
   private declarations when selected, type members, realm state and attributes.
   The inventory has 60 modules / 3,858 declarations; the built-in table has
   164 rows. A generated operation-family description is not a manually reviewed
   behavioral specification for every declaration.
2. **Explanation:** a user needs inputs, result/ownership, mutation, units,
   failure behavior, constraints and an actual example. Headings/signatures alone
   do not satisfy this. The table below records the remaining explanation gaps.
3. **Qualification:** source analysis, native execution, VM execution, host ABI
   tests and platform coverage are distinct. No total API-conformance percentage
   can honestly be inferred from passing documentation programs.

## Initial area-by-area gap review

“Expanded” describes this pass, not completeness. Retained engineering documents
remain valid evidence within their stated scope; they are not a substitute for
a readable bilingual user guide.

| Area | Current destination | Evidence checked / coverage | Still needed before documentation closure |
| --- | --- | --- | --- |
| Lexing, literals, escapes | [literals](../en/literals.md) | Expanded against lexer.cpp, utility.cpp and old Language Draft lexical sections; Wio block comments corrected | Keyword/reserved-word reference; remaining invalid-token examples |
| Numeric typing and conversion | [numbers](../en/numbers.md), [operators](../en/operators.md) | Common-type helper, numeric promotion tests, runtime fit.h, direct native/VM example | Full operator/overflow/NaN/infinity matrix after language decisions; KI-026 |
| Declarations/defaults | [variables](../en/variables.md) | Current default-initialization and const budget rules | Full per-type default/constructor/access matrix; global initialization order |
| Nullable types and flow | [nullable flow](../en/nullable-flow.md), [types](../en/types.md) | Expanded against nullable target tests; new guarded object/callable recipe | Aliasing/reassignment/cross-suspension matrix; KI-025 and KI-028 |
| Function values and capture | [closures](../en/closures.md), [functions](../en/functions.md) | Expanded; snapshot/shared-object/ref/self behavior from capture test and new programs | Bound-method overload cases; native callback tutorial with retained userdata |
| Match | [patterns](../en/patterns.md), [control flow](../en/control-flow.md) | Expanded; scalar/range, arrays, Option/Result, guards and rejection rules | Type-pattern combinations; precise overlap diagnostics; KI-029 |
| Components/objects/inheritance | [components](../en/components.md), [objects](../en/objects.md), [interfaces](../en/interfaces.md) | Basic value/identity/visibility/cycle model | Construction order, overloads, destructor failures, base dispatch and protected access need detailed examples |
| References/lifetimes | [references](../en/references.md), [memory](../en/memory.md) | Ownership model and accepted lifetime direction | Full legal/illegal borrow matrix, nested ref/view decision and cleanup examples |
| Generic system | [generics](../en/generics.md) | Defaults, specialization, constraints, const string/text and packs summarized | One complete example per constraint/pack/specialization combination; export identities |
| Result and failure | [errors](../en/errors.md) | Checked call meanings, current versus target std distinguished | Error-domain cookbook, recovery boundaries and every propagation/cleanup combination |
| Text/containers/enums | [text](../en/text.md), [containers](../en/containers.md), [types](../en/types.md) | Units, value semantics and current API links | Detailed indexing/invalidation/equality/iteration examples; enum/flagset operation matrix |
| Attributes | [attributes](../en/attributes.md) | Declaration/policy vocabulary, execution phases and 49 built-in contracts indexed | Complete validator/composition/around/derive and async failure walkthroughs, not only prose |
| Reflection | [reflection](../en/reflection.md) | Runtime/compile-time distinction and metadata retention | Worked descriptor enumeration/invocation examples; generic/export visibility limits |
| Async | [async recipes](../en/async-patterns.md), [async](../en/async.md) | Expanded scopes/deadlines, task states, cancellation, detachment | Executor pumping and cancellation races with expected observations; KI-027 |
| Concurrency | [concurrency](../en/concurrency.md) | Thread safety versus reference-count safety separated | Channel/lock/condition/atomic recipes, shutdown and race examples |
| Application/system | [application](../en/application.md) | Lifecycle and current scheduler surface | Complete multi-system app and host-driven pump; ordering/fixed-step/error cases |
| Native interop | [native](../en/native.md), [ABI](../WIO_NATIVE_ABI.md) | Source-level POD/ref extension and detailed engineering ABI retained | Full copyable native project, compiler/linker setup, callbacks, ownership and exception boundaries |
| SDK | [SDK values](../en/sdk-values.md), [SDK](../en/sdk.md) | Expanded against NativeValue/NativeModule definitions and session host fixture | Full shared/static/session/task/reflection/reload host projects; legacy-to-canonical migration |
| CLI/manifest | [CLI](../en/cli.md), [projects](../en/projects.md) | Main command families/options and project resolution tables | Exhaustive option/default/conflict reference for each subcommand, command-specific failures |
| Backend/build/deploy | [backends](../en/backends.md), [projects](../en/projects.md) | Native/VM stage distinction, cache and cohort caveats | Relocatable installed artifact tutorial for each platform/target; debugging source mapping |
| std/built-ins | [stdlib](../en/stdlib.md), [builtins](../en/builtins.md) | Source-aligned bilingual inventory + 60 module examples | Manual behavior/failure/complexity review per API family; not just generated description; known tuple/resource/Get limits |
| Editors, diagnostics, troubleshooting | [editors](../en/editors.md), [diagnostics](../en/diagnostics.md), [troubleshooting](../en/troubleshooting.md) | Workflow and current code inventory | IDE-specific task/debug tutorials and reproducible problem-resolution recipes |
| Testing/performance | [testing](../en/testing.md), [performance](../en/performance.md) | Measurement cautions and preserved historical evidence | End-to-end benchmark tutorial and fresh qualified result pages; no invented ratios |

## Verification of the first follow-up

- Paired headings, identical Wio code and local links: 90 pages / 89 complete
  programs (including the existing 60 std samples), structurally checked.
- Only the **10 new** complete Wio programs were executed natively: 10/10 exit 0.
- Seven new programs pass VM execution. Three do not qualify: numeric fit has
  differing results (KI-026), cancellation raises WVM1036 (KI-027), array patterns
  raise WVM1054 (KI-029). The relevant examples carry explicit warnings.
- Two additional reduced sources reproduce frontend/WIR failures: KI-025 and
  KI-028. They are expected-failure evidence, not passing cookbook examples.
- The SDK values C++ fence passes C++20 syntax-only checking against current
  headers. No DLL/shared/static SDK runtime qualification is claimed by it.
- 13 focused std-inventory tests pass, including actual Wio comment syntax.
  No compiler implementation, full suite or cross-platform runtime rerun.

The baseline has not been patched to make the documentation green. Findings
are recorded in the [issue register](../WIO_KNOWN_ISSUES.md), with exact scope
and unknown causes labelled as unknown.

## Publication gate

The publication pass supplies the missing practical guides and deepens existing
chapters. It is ready to publish as the current target-v1 documentation baseline,
not as a claim that every language combination or platform has passed runtime
conformance. Unimplemented/unfrozen v1 contracts keep their development markers.

| Initial gap family | Published explanation |
| --- | --- |
| Lexical/reserved words and literal rules | literals now lists keyword groups, contextual names, escapes, numeric suffixes and duration status |
| Initialization, constructors and access | variables has a per-family table/global boundary; objects covers constructors, access, inheritance/super and destruction |
| Borrow escape and reference depth | references has a legal/illegal matrix and current auto-read versus target depth distinction; nullable-flow records exact defects |
| Generic inference, packs, traits, specialization | generics has default/order/constraint/pack rules and a call-site matrix; reflection explains user traits and descriptors |
| Result, enums, containers, text | errors adds recovery boundaries; types defines raw enum values/validity; containers separates ordering/mutation/failure and current extent spelling; builtins enumerates concrete members and Unicode units |
| Attribute execution and composition | attribute-recipes adds complete metadata, Around/Pre/Post and checked-derive programs, validator and native-liveness boundaries |
| Async/concurrency/application | async-patterns covers ownership, deadlines/cancellation; concurrency adds joined atomic work and channel/promise shutdown; application adds a system-owned example and fixed-step/resource rules |
| Native integration | native-project provides a complete C++ POD/ref extension → Wio → canonical SDK host project, compiler/link/VM/deployment boundaries |
| SDK contracts | sdk includes legacy typed-wrapper migration; sdk-values documents owning wires; sdk-hosting adds a tested shared/static session project, lifecycle, tasks, reflection and reload |
| CLI and project option detail | cli-options contains 28 current command forms plus direct compiler switches, 103 reviewed EN/TR descriptions; projects retains manifest/default/discovery/packaging rules |
| std behavior and examples | 60 reviewed module guides, 3,858 source-aligned declarations, 60 complete std examples and 164 built-in rows; stdlib explains visibility, return/failure, units, mutation and cost interpretation |
| IDE/debugging/testing/performance | editors adds a concrete mismatch-diagnosis workflow; testing adds reproducible benchmark/report steps; performance retains qualified scope rather than invented new ratios |

Publication checks cover 98 paired pages and 95 complete language-identical
programs structurally. Across the two content passes, **16 new Wio programs pass
native execution; 12 pass VM**. The four non-parity examples carry exact warnings
(KI-026, KI-027, KI-029, KI-030). KI-025/KI-028 remain separate rejected-source
reproducers. No compiler fix was hidden in the documentation work.

The new native C++ → Wio → SDK host runs with output 42. The new installed-runtime
shared/static VM session host passes its isolated CTest, including state isolation
and save/restore. Fourteen inventory/CLI tests, bilingual/link/redirect checks and
deterministic regeneration form the focused publication gate. Runtime project
qualification here is Windows, not a newly claimed full Linux/macOS suite.

Historical sources remain recoverable at immutable v0.20.8. Obsolete syntax or
release-delta prose is not restored as a second current specification. Future
semantic decisions, SDK/IDE features and the std migration update the matching
topic/API record and remove `*` only when the corresponding implementation lands.
