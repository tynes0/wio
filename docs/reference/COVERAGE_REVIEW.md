# Public reference coverage review

Reviewed: 2026-11-29. Implementation baseline: unchanged 0.20.8.

## Conclusion

**The reference is not exhaustive.** The initial consolidation to 38 topic pairs
preserved a useful navigation skeleton but compressed several independent rules
into summaries. A topic existing in the catalog is not evidence that every
behavior, overload, lifetime boundary or failure mode is explained.

This follow-up adds seven focused topic pairs: lexical/literals, numbers,
nullable flow, closures, pattern matching, async recipes and SDK ownership.
The catalog now has 45 topics, with 90 English/Turkish pages. This is a content
expansion, not a declaration that documentation closure has been achieved.

## Three separate kinds of coverage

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

## Area-by-area review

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

## Verification of this follow-up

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

Do not label this reference “everything documented” or deploy it as a completed
rewrite solely because all navigation links resolve. Keep the website PR open
while the remaining high-priority tutorials and behavior matrices are written.
Before closure, map the remaining legacy Language Draft, SDK, native, async,
CLI/project and std behavioral sections to a concrete new explanation, or record
why a stale/removed contract was intentionally not migrated. All supported public
rules need an English/Turkish explanation, examples and explicit current/v1 status.
Historical sources remain recoverable at the immutable v0.20.8 Git tag.
