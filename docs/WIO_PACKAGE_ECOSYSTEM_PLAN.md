# Wio Package and Native Application Ecosystem

Accepted owner decisions, **2026-12-11**. This is a future implementation
contract, not a claim that package resolution, ImGui, WioAudio or a graphical
WioIDE already ships. Existing WIR/binary module contracts remain in
[WIO_MODULE_SDK_MODEL.md](WIO_MODULE_SDK_MODEL.md).

## Products, repositories and ownership

| Product | Authoritative checkout | Role |
| --- | --- | --- |
| Wio | `F:\Projects\wio` | Compiler, CLI, runtime, std and SDK |
| WioWindow | `F:\Projects\wio-window` | Optional window/input/platform package |
| WioGraphics | `F:\Projects\wio-graphics` | Optional graphics package; OpenGL initially |
| WioGUI | `F:\Projects\wio-gui` | Optional GUI package; Dear ImGui initially |
| WioAudio | `F:\Projects\wio-audio` | Optional audio package using Myro |
| Myro | `F:\Projects\Myro` | Independent C++ audio library |
| WioIDE | `F:\Projects\wio-ide` | Independent Wio-native IDE application |

The five `wio-*` ecosystem products have independent repositories, not nested
checkouts or mandatory compiler dependencies. With explicit owner approval,
their existing source history was published publicly on 2026-12-11:
[Window](https://github.com/tynes0/wio-window),
[Graphics](https://github.com/tynes0/wio-graphics),
[GUI](https://github.com/tynes0/wio-gui),
[Audio](https://github.com/tynes0/wio-audio) and
[IDE](https://github.com/tynes0/wio-ide).
Local Myro edits were not committed or published.

Window/Graphics were moved from Desktop with file-hash verification; their
native dependencies and generated files were preserved. GUI/Audio are empty
library scaffolds and IDE is a console bootstrap, not a graphical editor.
Local sibling development uses path dependencies once supported. Do not require
Git submodules or vendor copies of sibling repositories for ordinary development.

Optional official packages and WioIDE have independent SemVer, explicit supported
toolchain requirements and tested compatibility matrices. Do not mechanically
bump them for every compiler patch. The existing compiler/runtime/std/SDK product
alignment and maintained VS Code/web release policy remain separate contracts.

## Package, module and realm are distinct

- A package has a manifest, identity, version, dependencies and distribution rules.
- A source module is an importable source/API unit owned by one package.
- A realm qualifies symbols; package loading must not silently wrap declarations
  in a new realm or require every realm to match its package name.

No additional language-level `module` keyword is required by this decision.
The manifest names the main facade. Exact new manifest field names are not frozen
here and must not appear in generated projects before they are implemented.

## Imports and public boundaries

External consumers may import the manifest-selected facade with `use WioWindow;`
or an exported submodule with `use WioWindow::Input;`. Inside that package,
authors may retain short imports such as `use Core;`, `use Types;` and
`use Internal::Native;`. Fully qualified self-package imports may also work but
are not mandatory for library authors.

Resolution must carry the importing file's package identity. Short imports search
the source-relative directory and then the owning package root; they must not
fall through unrelated dependency roots based on global `usePaths` order.
Cross-package imports use a declared dependency name. Ambiguities, missing
modules and undeclared dependency access produce explicit diagnostics.

The package prefix maps through its manifest to its source root; it is not a
directory nested under the facade filename. Normalize short/qualified imports
and aliases to one module identity, with one semantic analysis and initialization.
Source/package identities must survive into frontend/IR metadata and tooling.

The manifest selects the facade and public submodules, rather than implicitly
exporting every source file. Existing declaration-level public/private rules
still apply. Internal modules are private to the package. Checking only import
paths is insufficient: already loaded internal symbols must not become accessible
to another package through fully qualified names or transitive import leakage.

Resolve transitive dependencies once, reject cycles/conflicting requirements
explicitly, and initially support one version of each package in one source
closure. Local path checkouts stay editable; later immutable Git/registry inputs
require pinned identities, integrity checks and reproducible restore behavior.

## Native inputs, build behavior and ABI

The early package core is source integration, not one DLL per package. Source
packages feed the selected native or VM pipeline. Native include/library/source
inputs carry package ownership and explicit platform/architecture/toolchain and
configuration requirements. Do not blindly inherit a dependency's entry point,
executable target, build configuration or run arguments into its consumer.

State-sharing adapters may initially use the same native producer/cohort. A
header-level `inline` registry is not an independent-DLL sharing contract.
Later binary packages need an explicit state owner, checked service/handle ABI
and correct lifetimes; they must not duplicate window or audio runtime registries.

Wio-only body changes must not rebuild unchanged native adapters. Cache keys
include the actual native binding surface, headers/sources/assets, toolchain,
ABI and effective flags. Preserve safe invalidation, transactional outputs and
analysis-only check. Never solve warm-build latency by dropping dependency checks.

## Library boundaries and lifecycle

- Window owns window/input/events/monitors/clipboard/cursors and window/context
  lifetime. Graphics and widgets do not migrate into Window.
- Graphics initially supports raw OpenGL only. Keep renderer-backend selection
  distinct from OS platform selection. Future Vulkan/Metal/other backends are not
  advertised as working enum choices. The core can use an external context
  provider; the optional Window adapter connects context/surface/presentation.
- GUI initially uses ImGui behind separate window/input and graphics/render
  adapters. This does not automatically provide a full code editor, IME,
  shaping, accessibility or debugger.
- Audio is independent of Window/Graphics and uses Myro through a Wio-facing
  Result/ownership API. Myro remains independently useful to C++ consumers.
- IDE consumes these libraries; it is not a compiler build prerequisite.

Imports/dependency resolution never initialize platform runtimes. Application or
host code has one explicit runtime owner. Optional System adapters simplify the
same lifecycle without making manual loops or SDK hosts second-class users.
Window event publication, GUI input routing, application update, layout, render
and present have an explicit schedule. Destroy GPU/context users before windows
and platform shutdown. Startup failure/rollback and exactly-once cleanup must
match native and VM. Audio does not depend on the window frame pump.

## Myro preparation

Before the WioAudio bridge, harden allocator/owner and handle copy/move rules,
buffer sharing across multiple sources, init/shutdown failure reporting,
concurrent loading/shutdown, capture device lifecycle, bounded capture-to-worker
transport, and codec success/failure cleanup. Do not hide failures with logging
or a Wio wrapper that cannot observe the native error.

The review used upstream commit `4ae2ef7972935db1957950afa5f49a23a464b73d`
and was static inspection, not a runtime qualification or a claim about the
owner's additional local edits. In particular, buffer allocator mismatch,
ignored backend init failure, unguarded parallel source registration, default
native-handle copy/move, capture null-encoder paths and WAV cleanup need review.
Myro fixes are a separate workstream; do not make Audio an IDE prerequisite.

## Delivery order and acceptance

### Accepted source-package patch train (2026-12-11)

The owner approved four implementation releases after the 0.20.30 baseline.
This numbering replaces the previously unallocated `0.20.31+` range, without
changing 0.21.x language/std scope. Do not add an evidence-only closure release.

| Release | Implementation boundary |
| --- | --- |
| **0.20.31** | Manifest identity/version/source root/facade, direct editable local path dependencies and package-owned import resolution. External consumers import the facade by dependency name; package authors keep short local imports. No cross-package global search-root fallthrough. |
| **0.20.32** | Wio-written position-aware makewio parser and validated typed manifest model, separated from project/path resolution; explicit exported submodules and public/internal symbol boundaries, including already-loaded symbol leakage; canonical short/qualified/alias identity and frontend/IR ownership metadata. |
| **0.20.33** | Transitive dependency graph, diamond deduplication, cycles/missing dependencies/version and canonical source conflicts, optional exact SemVer edge requirements, direct-owner access and manifest-relative relocation/CWD behavior across the graph. |
| **0.20.34** | Package-owned native source/header/library/configuration inputs, target constraints and safe cache composition; native/VM Window/Graphics consumers, installed acceptance and documentation close the early core in this same implementation release. |

Registry/Git restore and broader binary distribution/SDK contracts remain in
0.23.x. Optional libraries keep independent versions; these four compiler
patches do not claim complete Graphics/GUI/Audio implementations.

1. Complete the existing **0.20.29 CLI** and **0.20.30 integrated baseline**
   scope, including open correctness/qualification requirements. A version
   number or workaround does not close a known defect.
2. Begin the bounded source-package core in **0.20.31+**: ownership/import/public
   boundaries, local/transitive dependencies and native build inputs. Deliver
   meaningful implementation slices; do not preallocate evidence-only releases.
   The 0.20.30 baseline remains a maintained checkpoint, not a promise that no
   further 0.20.x patch can exist.
3. Keep **0.21.x language/std contracts unchanged**. Develop/qualify Window,
   basic OpenGL Graphics and ImGui integration around those migrations; do not
   freeze public library APIs before the relevant contracts settle.
4. **0.22.x** delivers the Wio-native IDE baseline and compiler-owned service,
   formatter/diagnostics. New external editor feature rollout remains post-v1;
   existing VS Code behavior stays supported.
5. **0.23.x** completes broader package distribution/restore, binary/SDK/native
   contracts, compatibility, packaging and installed-product acceptance.
6. **0.24/0.25/0.26.x** retain native-runtime, non-JIT VM and compile-time heavy
   optimization order. Freeze representative IDE/application workloads first.

Early package acceptance includes two packages with identical local filenames,
short/qualified identity equivalence, transitive diamond deduplication,
dependency conflicts/cycles, public/internal access rejection, relocation,
different launch CWDs and platform mismatches. Check/build/run/emit must preserve
their stopping points and native/VM observations. Use Window/Graphics as real
consumers, not only synthetic manifests. Real desktop/device qualification is
separate from analysis-only checks and console scaffold runs.
