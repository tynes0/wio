# Wio v1 Surface Consolidation Plan

Status: **accepted pre-v1 release blockers; scoped implementation in progress**.
Decision recorded on **2026-10-07**. This document changes the intended v1
contract, not the behavior of the current compiler or released std.
Owner decisions recorded on **2026-12-04** refine the pending directions below:
see [the stable CT/DL/ST/M/AT/AS/E decision record](WIO_V1_DESIGN_DECISIONS.md).
That record distinguishes approved policy from open grammar/API details; none
of those decisions is implemented by this documentation update.
The std source-style and explicit-visibility requirements below were added on
**2026-10-13**; they are accepted cleanup requirements, not a completed migration.

On 2026-10-15 std consolidation was integrated module by module into native
optimization pass 1. The first `builders`/`binary` slice implements the accepted
source rules and Result-first ByteReader APIs, with native/VM correctness gates.
See [scope, migration and measurements](WIO_STD_BUILDERS_CONSOLIDATION.md).
Other std/intrinsic APIs and language-wide bracket-only retirement remain open;
this is not a completed v1 or SDK migration.

These requirements refine the existing language-coherence, std-correctness,
migration, tooling, SDK-parity and performance gates. They do not renumber the
backend closure list or silently replace any existing v1 gate. Complete this
pass before beta and qualify its performance again in the final integrated
optimization stage.

## 1. Result-first standard APIs

### Accepted contract

- `std::Result<T>` is the single default recoverable-failure model for standard
  APIs and compiler-provided member methods. Success returns a value; failure
  returns a standardized `ResultError` with a stable domain/code and useful
  context.
- `Foo(...)` exposes the result, `Foo!(...)` explicitly unwraps or panics, and
  `Foo?(...)` unwraps or propagates the error from a Result-returning caller.
  Member and generic calls must behave consistently with free functions.
- Missing values, missing keys and invalid indices in checked retrieval use
  Result errors rather than an automatically selected `Option` return.
  Invalid values, parse failures, range failures, timeouts and cancellation
  retain distinguishable error contracts rather than collapsing into one
  generic failure.
- This does **not** wrap every infallible operation in Result. Methods such as
  `Count()` and `Empty()` retain their direct return types when their semantic
  operation cannot fail.
- The owner-approved v1 builtin direct-indexing boundary is checked access with
  panic on failure; recoverable retrieval uses Result. Result-valued operator
  overloads remain a post-v1 candidate. Do not silently change an established
  operator's result type after v1; see ST-05 in the decision record.
- `std::Option<T>` remains an explicitly chosen user-facing optional-value
  utility, analogous in purpose to C++ `std::optional`. It is not removed from
  the language/library, and user-authored Option fields, generic composition,
  matching and SDK round trips must remain supported.
- Standard operations must not force users through `Option.Value()` or
  `IsSome()` merely to retrieve a checked value. Do not replace this with an
  implicit Option-to-Result conversion or new Option-specific `?`/`!` sugar.
  Explicit Option construction and conversion helpers may remain for users
  who deliberately choose that type.

Proposed call-site contract after implementation, **not current behavior**:

```wio
items.Get(index)  // Result<T>: value or a standardized index error
items.Get!(index) // T: explicit unwrap; panic on error
items.Get?(index) // T: propagate the error from a Result-returning caller
```

### Required audit and implementation

- Inventory Option-returning std and intrinsic operations across arrays,
  strings, dictionaries, spans/views, algorithms, iterators, JSON, numeric
  helpers, reflection and async helpers. Include nested Option results and
  cross-module generic signatures, not only intrinsic `Get`.
- Inventory fallible operations currently returning raw values or panicking,
  including parse and strict retrieval, and give them the same checked Result
  contract, apart from the explicitly approved builtin-index operator boundary.
  Resolve redundant `At`/`Get`/`First`/`Last` spellings in the std API
  audit rather than preserving conflicting failure models by accident.
- Standardize missing-index, missing-key, missing-value and invalid-value
  error categories and their source/context details. Reuse existing error
  infrastructure where appropriate; freeze the domain/code mapping with tests.
- Keep async pending/readiness status distinct from a completed failure.
  Migrate timeout/completion payloads and checked task helpers without treating
  ordinary pending work as an error or weakening cancellation semantics.
- Update semantic intrinsic typing, overload resolution, Typed/Lowered WIR,
  cleanup and Result propagation, C++ lowering, VM execution, native bridges,
  reflection descriptors and SDK signatures together. Remove automatic Option
  selection for standard operations, not support for explicit user Option
  values.
- Update CLI consumers, templates, examples, tests, documentation, SDK samples
  and editor signatures. Publish return-type/name migration guidance and
  actionable diagnostics before freezing the replacement surface.

Acceptance: canonical checked retrieval and fallible APIs work with ordinary
calls, `!()` and `?()` on both backends; errors preserve their identity and
cleanup is correct on propagation. The audited standard-operation inventory
has no remaining implicit Option returns, except explicitly opt-in Option
construction/conversion utilities. User-chosen Option remains usable and
host-visible. No silent compatibility coercion masks an old return type.

### Unicode scalar and text ergonomics closure

Accepted planning addition on **2026-11-30**: close this language/std contract in
`0.21.x`, before the heavy optimization families. Existing Unicode support is
not absent: `text`, validated literals, scalar/grapheme operations, transcoding
and normalization already provide a foundation. The weak single-character,
indexing and construction surface must be audited rather than called complete
because those lower-level primitives exist.

The owner subsequently confirmed **`rune`** as the type name on the same date.
Its Unicode scalar contract and text integration are required pre-v1 closure,
not optional post-v1 work. Implementation and the remaining API details are pending.

- Adopt a first-class **validated Unicode scalar** type named `rune`, with a
  platform-independent 32-bit representation. Its valid range is
  U+0000..U+10FFFF excluding U+D800..U+DFFF. A scalar is not a UTF-8 byte, UTF-16
  code unit, or entire user-perceived grapheme. Do not copy `wchar_t` semantics:
  Windows wide characters are UTF-16 code units, and their platform layout is
  not a portable language contract. The current C++ `uchar` mapping is
  `unsigned char`, not this Unicode scalar contract.
- Review a matching scalar literal, such as proposed `u'ğ'` / `u'🌍'`, alongside
  the existing `u"..."` text literal. Freeze literal validation, numeric
  conversions, comparison/hash, default initialization and invalid-value errors
  together. The `rune` name is accepted; literal spelling and API details still
  need review, and the type is not implemented by this note. Do not silently
  reinterpret existing byte-oriented `char` APIs.
- Audit `text` indexing and iteration. Currently indexing returns one-code-point
  `text` and `CodePoints()` returns `u32[]`, not a dedicated scalar value. Review
  checked scalar retrieval (for example proposed `Get(index) -> Std::Result<rune>`),
  direct-index failure behavior, slicing and replacement under the Result-first
  contract. Keep byte offsets, scalar indices, grapheme indices and display
  columns explicit; decide any operator/return-type migration before changing it.
- Provide practical append/construction from scalar and text values, plus the
  necessary insert/remove/replace/slice operations and efficient iteration.
  Support ordinary GUI character input without a native AppendCharacter shim;
  grapheme-aware editing must also handle combining marks and joined emoji.
  Specify receiver mutability, copy-on-write/alias behavior, reserve/capacity
  units, invalid input and bounds errors. Preserve valid Unicode and ownership.
- Do not make an allocating `u32[]`/`text[]` conversion the only iteration path.
  Specify complexity and allocation expectations early: linear streaming
  traversal and amortized append, without claiming constant-time UTF-8 random
  scalar access by default or disguising repeated scans/copies. Baseline these
  properties during implementation; heavy native/std tuning belongs to `0.24.x`,
  VM tuning to `0.25.x` and compiler/build tuning to `0.26.x`.
- Qualify lexer/typing, constants, generic containers, WIR, both backends,
  intrinsic/std APIs and error/cleanup behavior together. Cover ASCII, Turkish
  letters, supplementary scalars, embedded NUL, combining sequences, joined
  emoji, invalid UTF encodings, surrogates and out-of-range numeric values.
  Update EN/TR examples and IDE signatures with the migration. Native/SDK value
  layouts must either support the new type with explicit capabilities or reject
  it clearly; full native/SDK hosting qualification remains in `0.23.x`.

The semantic distinctions follow the [Unicode glossary](https://www.unicode.org/glossary/)
and [Microsoft's character-type documentation](https://learn.microsoft.com/en-us/cpp/cpp/char-wchar-t-char16-t-char32-t?view=msvc-170).
This is a pending contract/ergonomics slice, not a claim that the current release
has scalar literals, a `rune` primitive or the proposed text methods.

## 2. Bracket-only attribute application

### Accepted contract

- Declaration-leading `[Attribute]` is the only supported attribute attachment
  spelling in the final v1 compiler. Preserve its qualified names, arguments,
  grouped/stacked applications and existing typed validation/processor model.
- Remove compatibility parsing of `@Attribute(...)` and postfix attribute
  `with ...` applications before v1, including maintained native/export and
  attribute-policy/composition declarations that still use these spellings.
- Preserve scoped `using` activation, including
  `using cpp::header("header.h");`. It expresses lexical activation rather
  than a competing attachment spelling and was explicitly retained by the
  design decision.
- Do not remove unrelated language uses of a token merely because it also
  appeared in an old attribute grammar.
- Built-in canonical names and their existing aliases remain accepted inside
  bracket attributes: `[Native, CppName("engine::Tick")]` and
  `[native, cpp::name("engine::Tick")]` resolve to the same contracts. The
  2026-10-09 decision retains these names; retiring attachment syntax does not
  retire built-in name aliases or make user attributes case-insensitive.
- A dedicated migration tool may still recognize legacy source as input and
  rewrite it; this is not permission for the v1 compiler to accept it.

### Required migration and acceptance

Inventory compiler/runtime/std/CLI/SDK declarations, tests, examples, generated
Wio, templates and all maintained editor/documentation repositories. Convert
maintained input first, retain historical release notes as history, then retire
legacy parser branches and semantic normalization paths. Diagnose obsolete
spellings with a clear bracket-syntax replacement rather than silently accepting
them. Update lexer/parser tests, formatter, migration tooling, IDE grammars,
completion/snippets and source examples in the same delivery window.

Acceptance: bracket attributes and scoped `using` preserve metadata, native
mapping, export, reflection and behavioral semantics on both backends. Legacy
attachment syntax is rejected with tested migration diagnostics; maintained
current source does not depend on it. No capability is lost merely because its
attachment spelling changed.

## 3. Standard library standardization, cleanup and performance pass

### API and implementation cleanup

- Produce a module-by-module inventory of canonical operations, names,
  overloads, parameter conventions, return types, mutability/ownership,
  bounds behavior, errors, Unicode units and native requirements.
- Apply the Result-first contract throughout that inventory. Remove `Try...`
  function/method spellings from the canonical std surface and migrate their
  consumers to ordinary names with the fixed Result-based failure contract.
  Remove redundant `...Result`, `...Raw` and other duplicate compatibility
  surfaces when they only expose a second failure/unwrap convention.
- Preserve distinct nonblocking, probing or low-level capabilities, but do not
  keep `Try...` as an alternative public failure model. Give necessary operations
  meaningful canonical names or consolidate their implementation internally.
  Pending/readiness is not itself an error; keep its semantics separate from
  completed failure. Infallible operations still return their values directly.
- Remove unused modules/helpers, duplicated wrappers and obsolete convenience
  APIs only after checking consumers and publishing a replacement/migration
  path. Consolidate shared implementations and avoid layering overhead.
- Treat compiled-in methods as part of the same std-facing contract. Keep the
  builtin-method reference synchronized with implementation; document each
  surviving operation once with its complete signature and failure behavior.

### Realm naming and nonredundant qualification

Accepted on **2026-11-30** for the `0.21.x` language/std contract pass:

- **All realm identifiers use PascalCase, including the standard root.** The
  canonical root is `Std`, not `std`: use `Std::Console`, `Std::Math` and
  `Std::Result<T>` as applicable. Apply the convention to public, nested and
  internal realms too; the standard library is not an exception. This is a naming
  convention/migration, not a new parser restriction on arbitrary user identifiers.
- **Remove redundant std qualification.** Patterns such as the reported
  `std::vector::Vector2` and actual `std::span::Span` are undesirable API shapes.
  Renaming the latter to `Std::Span::Span` does not solve the repetition.
  The current vector file already declares `std::Vector2`; distinguish a source
  module/import path from a realm-qualified symbol when auditing the surface.
- Audit all public exported paths, not only these examples. The 2026-12-04
  direction exposes public types directly under their canonical names, with
  meaningful grouping for function families. Realm versus static-object group
  representation remains open; removing realm support or requiring dummy group
  instances is not approved. Preserve distinct symbols and unambiguous lookup.
- Settle module/import spelling and physical file layout explicitly alongside
  the exported API. PascalCase realm names do not by themselves require renaming
  every file/directory. Audit implicit std lookup, builtin signatures, generic
  identities, reflection/export/SDK metadata, native bindings, CLI consumers,
  examples, IDE completion and both EN/TR references for the `std` -> `Std`
  migration. Do not leave an accidental lowercase canonical root or silently
  introduce case-insensitive lookup.
- Deliver the naming/exposure migration as a dedicated API patch, separate from
  mechanical formatting and performance work. Freeze the replacement paths,
  collision rules and migration diagnostics first; update necessary consumers,
  tests and documentation atomically. Any temporary compatibility aliases must
  have an explicit retirement plan before v1, not duplicate the final API forever.

This records the target contract; the released `0.20.9` std and compiler have not
been renamed by this documentation change.

### Std source-style and readability requirements

These are mandatory acceptance criteria for the std cleanup, including native
declarations. They are std source conventions, not new syntax restrictions on
user Wio projects. Source migration, formatter support, generated std-facing
declarations and maintained std API examples must agree on the rules.

1. **No one-line function or method bodies.** Expand every function/method body
   over multiple lines, even if it only returns a value or is empty. The early
   return exception in rule 8 applies to an `if` statement, not a function body.
2. **One blank line after closing a block.** Follow every function, method and
   control-flow block's closing brace with exactly one empty line before the
   next source line. This also applies between nested closing braces and before
   an `else` continuation; do not write `} else {` on one line. A required
   semicolon remains attached to its closing declaration. Literal/initializer
   delimiters are not control-flow blocks and must not be reformatted as such.
3. **Private object defaults and explicit access.** Std objects keep the private
   member default; do not override it to public/protected. Write `private` or
   `public` explicitly on every function/method signature and object member,
   including native signatures, so access is visible at the declaration. Keep
   intended public APIs explicitly public and helpers explicitly private; this
   rule is not blanket privatization or an excuse to widen access silently.
4. **Bracket-only attributes on separate lines.** Use only `[Attribute]`
   attachment, never legacy `@...` or postfix attribute `with ...`. When short
   enough, group the declaration's attributes in one bracket list; split long
   groups across multiple bracket lists. Attribute lists precede the declaration
   on their own lines, never share the signature's line, and remain attached to
   that declaration. Scoped `using cpp::header(...)` is unchanged.
5. **Width-based parameter wrapping.** Keep parameters on the signature line
   when they fit the configured line-width limit. Otherwise wrap deterministically
   between parameters into indented continuation lines, continuing to respect
   the limit. Never split tokens or damage generic/type/attribute expressions.
6. **One Result-based fallible API, no Try family.** Remove `Try...` std API
   spellings and parallel failure conventions. Canonical fallible operations
   return `Result<T>` and support ordinary, `!()` and `?()` calls. Keep infallible
   operations direct and Option as an explicit user utility, as in section 1.
7. **Separate all declarations.** Put exactly one blank line between definitions
   and declarations, even when they are bodyless native functions. Treat an
   attribute group and its following declaration as one declaration unit; the
   separating blank line goes before the next unit, not inside the group.
8. **Braced blocks with one narrow exception.** Every control-flow body uses
   braces, including `if`, `else`, loops and block-valued match branches. Only a
   single-statement early-return `if` is written without braces, on one line:
   `if (condition) return value;`. Multi-statement branches, `else`, loop bodies,
   and break/continue/throw cases do not inherit this exception. Function/method
   bodies still follow rule 1.
9. **Space before control-flow parentheses.** Where parentheses are used after
   a control-flow keyword, use `if (...)`, `match (...)`, `for (...)`,
   `while (...)`, etc., never `if(...)`. This is not a request to add parentheses
   where the Wio grammar does not require them, or to write `Function (...)`.

The numeric line-width limit is not frozen yet. **120 columns** is the initial
proposal, consistent with the repository's C++ `.clang-format` setting, for both
parameter wrapping and attribute grouping. The Wio formatter needs its own std
profile: the C++ formatter does not implement these Wio-specific blank-line,
visibility, attribute and early-return rules. Additional style decisions can be
recorded later; this note does not quietly introduce more mandatory conventions.

Acceptance: audit all std modules and native declaration groups against all nine
rules; add focused syntax-aware style/formatter fixtures for nested blocks,
`else`, early returns, grouped/stacked attributes, generic/multiline signatures
and explicit visibility. Formatting must be deterministic and idempotent, while
the API/access/Result migration must preserve intended semantics, produce useful
migration diagnostics and pass both-backend/SDK acceptance. Do not use a blind
brace or declaration regex to rewrite strings, interpolation, comments or literals.

### Performance requirements

- Profile representative algorithms, collections, builders, string/text,
  byte/buffer/pool, parsing/formatting, serialization, hashing/random and async
  std operations. Measure native and VM paths separately.
- Optimize measured complexity, allocation, copying, ownership traffic,
  iteration, bounds checks, conversions and native-boundary overhead while
  preserving correctness and lifetimes. In particular, prove amortized builder
  append behavior and efficient byte/buffer output rather than hiding repeated
  whole-value copying behind a builder API.
- Measure Result success and failure paths, explicit user Option storage and
  generated code/build costs; do not introduce avoidable heap wrappers or
  dynamic machinery merely to express the new API.
- Record reproducible Debug/Release baselines, workloads, toolchains,
  correctness checks, memory/allocation data and regression budgets. Compare
  equivalent native algorithms when useful; do not claim "fastest" or a fixed
  performance ratio without evidence.

Acceptance: the canonical std inventory, migration guide, docs and editor/SDK
surface agree, and the std source-style requirements above are satisfied;
focused positive/negative, lifetime and cross-platform
conformance tests pass; both backends agree on errors and results; measured
hotspots are addressed and reviewed budgets pass. The final pre-beta heavy
optimization stage requalifies the combined compiler/runtime/std product.

## 4. Language contract review before optimization

The owner settled the core directions on 2026-12-04; the review text below
retains the detailed acceptance questions, not competing open defaults. The
[decision record](WIO_V1_DESIGN_DECISIONS.md) now governs fit/cast, checked
integer arithmetic, explicit deref, static access, empty arrays, membership,
Duration/seconds sugar, loop spelling, flags and bounded compile-time work.
Exact conversion, syntax and lifecycle matrices still need specification.

Review notes accepted on **2026-11-28**, routed to the existing `0.21.x`
language/std closure work. These are pending design and migration tasks, not
changes to released behavior. Keep them in independently usable patches; this
section does not freeze an extra patch count or renumber the v1 gates.

1. **Flag tokens instead of empty std components where appropriate.** Audit
   zero-field std components used solely as marker/presence tokens and prefer
   the language's `flag` type when it expresses the same contract. Do not
   mechanically replace every empty component: check nominal identity, generic
   unit/payload use, construction, reflection and native/SDK representation.
   Migrate affected consumers together with any public type change.

2. **Separate the fit and cast contracts.** Reconcile the implemented `fit`
   surface with the planned `cast` operator and define a conversion matrix:
   numeric widening/narrowing, overflow, char/enum conversions, object/interface
   conversions, `any`, references and nullable values. For each operator, state
   which conversions succeed, fail or are rejected, and how failures participate
   in Result-first calls. Do not assume that `cast` means unchecked pointer
   reinterpretation or silently change existing `fit` behavior. Freeze the
   division before migrating consumers and examples.

3. **Explicit reference depth.** Evaluate removing recursive implicit
   dereferencing in favor of explicit operations. The proposed rule is one
   `deref` per reference layer: four reference layers require four operations to
   reach the underlying value. Specify value reads, assignment, member/index
   access, receivers and argument binding separately; distinguish a Wio `ref` or
   `view` layer from an object's internal managed handle. Preserve mutability,
   readonly, nullability and lifetime checks. The removal and any narrowly
   retained conveniences require a reviewed contract before implementation.

4. **Static member access.** Audit what declaration forms, type-level lookup
   and member-access spellings actually support. Distinguish namespace/free
   functions, constructors, enum members, instance/extension methods and native
   C++ static bindings rather than treating them all as static Wio members.
   Decide the v1 support boundary; unsupported forms need clear diagnostics and
   must not be advertised as implemented merely because a draft mentions them.

5. **Empty array literals.** Freeze contextual element-type inference for
   `[]`, inference without an expected type, dynamic versus fixed/zero-length
   arrays, and behavior in generic calls and overload resolution. Define where
   explicit typing is required and what an ambiguous literal reports. Include
   accepted and rejected examples; an internal unknown element type is not a
   sufficient public language contract.

6. **Range membership in conditions.** Review the intended `if s in 5...10`
   style as a membership expression, not a new iteration form. Settle grammar,
   precedence, supported operand types, inclusive/exclusive endpoints, reversed
   or empty ranges and evaluation order. The spelling is illustrative until
   that decision is frozen. Test both endpoints, out-of-range values and
   single evaluation of operands.

7. **A distinct duration type with contextual numeric sugar.** Duration
   literals should infer a duration value rather than erase the unit into a
   bare float. Preserve the requested ergonomic `let a: f32 = 10ms;` through a
   defined contextual conversion. Freeze the numeric unit (seconds versus
   milliseconds), precision, rounding, overflow and which conversions are
   implicit or explicit; the example alone does not select that unit. Use the
   canonical duration contract consistently in time/async APIs, including
   sleeps, timeouts and scheduling, rather than unrelated raw-float conventions.

8. **Loop as the canonical loop keyword.** Migrate from `while` to `loop` and
   retire `while` before v1. First freeze conditional and unconditional syntax
   and preserve the applicable scope, `break` and `continue` semantics. Update
   maintained std/CLI code, templates, tests, examples, formatter, editor grammar
   and documentation before the final parser-removal patch. Historical,
   version-labelled examples may retain their original spelling; a global
   textual replacement is not a semantic migration.

Each semantic patch needs a versioned contract, positive/negative conformance
cases, both-backend parity and migration/diagnostic coverage for affected uses.
Propagate native/ABI, SDK and IDE consequences to their existing `0.22.x` and
`0.23.x` gates without postponing the language decision until optimization.
The full documentation rebuild is governed by the
[pre-optimization documentation gate](WIO_V1_RELEASE_PLAN.md#documentation-rebuild-before-heavy-optimization).

## Delivery boundaries

Scheduling decision accepted 2026-11-27: remaining language/std API, attribute
and source-style contracts close in `0.21.x`; coordinated heavy native/std
internal optimization follows in `0.24.x`, after IDE/tooling `0.22.x` and
SDK/product closure `0.23.x`. Preserve existing combined migration/performance
slices and investigate serious regressions earlier. This supersedes the earlier
decision to do all remaining std consolidation inside native optimization;
the three consolidation workstreams and their acceptance criteria are unchanged.
See [the approved train](WIO_V1_RELEASE_PLAN.md#approved-remaining-order-2026-11-27).

### Single-purpose, independently released patches (accepted 2026-11-27)

Do not bundle the std migration into one large release. Deliver small, coherent
patches with a single stated purpose; split again by module/family when a
whole-library sweep would make its dependency/test scope too broad. Each
completed, independently usable release slice receives its own version and
changelog instead of waiting for the entire std pass. A work-in-progress commit
or this planning note alone does not create a release tag.

Separate these kinds of work rather than combining them in one diff:

- **Attribute migration:** move a bounded set of std declarations to accepted
  bracket syntax without unrelated formatting, API or implementation changes.
  Retiring compiler acceptance of old syntax is a separate migration gate after
  maintained consumers are ready, not an automatic part of the first std patch.
- **Style-profile definition:** confirm the nine already accepted rules and
  settle remaining profile details, such as line width and wrapping fixtures.
  Do not invent a competing std style; apply the agreed profile in later slices.
- **Mechanical formatting:** apply that profile to bounded module groups without
  changing logic, public signatures, visibility or ownership. Visibility/access
  corrections with semantic effects require their own reviewed migration.
- **Realm naming/API exposure:** implement the accepted PascalCase convention,
  including `Std`, and the separately reviewed nonredundant export paths. Keep
  lookup/import, metadata and consumer migration together; do not present this
  source-breaking API change as mechanical formatting.
- **Code organization:** relocate/group helpers or declarations as a separate
  structural change when needed, preserving initialization and declaration-order
  semantics. Do not duplicate a formatting sweep under a different patch name.
- **Unused-file/helper removal:** prove that removed internal files are unused
  by imports, build/install manifests, tests, examples and maintained consumers.
  Public API retirement requires the approved migration path; untracked files
  or old-looking names are not evidence that deletion is safe.
- **Module/implementation consolidation:** combine one justified overlap at a
  time, update its imports/consumers/docs atomically or preserve a deliberate
  compatibility path, and verify that packaging installs the intended modules.
- **Semantic/API migration and optimization:** keep Result-first/error-contract
  changes module-scoped and separate from mechanical edits. Later performance
  changes use comparable before/after workloads and do not hide API redesign.

Every published patch must build and work on its own. Do not publish a broken
half-migration, accumulate unrelated changes just to fill a release, or call a
source-breaking API removal harmless merely because the diff is small. Version
and migration implications must be explicit before publication. Keep required
consumer updates, regression tests and documentation with the change they enable.

Use [impact-based validation](WIO_V1_RELEASE_PLAN.md#41-impact-based-release-validation-accepted-2026-11-27):
affected tests for a focused patch, a normally 50-100-test relevant budget for a
broader patch, and the full maintained suite at a minor transition. Include
transitive build/import/ABI consumers; splitting commits cannot conceal a broad
combined impact. Even formatting requires appropriate parsing/build checks when
code is changed. Record actual executed/omitted scope, never infer a full-suite
pass from a small patch's green result. The goal is smaller test scope per
delivery, not a claim that total validation cost necessarily decreases.

This is a planning decision, not a completed migration. Existing reference
signatures continue to describe current implementation until changed by tested
implementation slices. Complete source migration and both-backend/SDK parity
before removing compatibility paths, and close all three workstreams before
the v1 feature freeze. No release tag or version bump is implied by this note.
