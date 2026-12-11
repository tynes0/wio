# Wio 0.20.32 — typed makewio and source-package publicity

Implementation and local source qualification are in progress. This is not a
publication announcement or a full-suite claim. The owner authorized merge and
publication after qualification; the 0.21.x scope remains unchanged.

## Implementation

- Wio-written, position-aware makewio parser. UTF-8/BOM, original CRLF offsets,
  comments, escaped/literal strings, Unicode scalar escapes, multiline string
  arrays and empty arguments are supported. Invalid syntax, duplicate keys/
  sections and value/table collisions return diagnostics without starting build.
- Separate schema binding and named typed section components. `Setting<T>`
  preserves missing versus explicitly empty values; typed dependency records
  replace dynamic string-key parsing in resolution. Unknown fields, wrong types,
  NUL, unsupported schema versions and integer overflow fail before orchestration.
  Existing simple bare tokens and boolean spellings stay compatible. This is
  bounded makewio grammar, not full TOML. See [model contract](WIO_MANIFEST_MODEL.md).
- Manifest `package.exports` explicitly opens source-root-relative submodules.
  Owner-side short imports remain unchanged. Canonical path validation includes
  exported modules and the primary file, including symlink aliases.
- Optional value-owned frontend visibility policy closes loaded internal symbol
  access (calls, callable values, types/constants, aliases and overloads).
  Per-use overload views and call candidate filtering prevent private overloads
  stealing public selection. Wildcard imports do not publish private members.
  Existing object member accessibility remains a separate rule.
- Package aliases view one set of declarations; realm-less modules are not moved
  into the first alias's realm. No automatic package realm is introduced. Use
  explicit realms to avoid conflicting unqualified global declarations.
- AST, Typed WIR and Lowered WIR retain source-module ownership, root-relative
  canonical identity, physical provenance and public/internal status. This is
  source/IR metadata, not a binary SDK/bytecode format change.
- macOS qualification exposed libc++ instantiation of a vector element before
  its component definition. Native declaration ordering now follows nested
  component storage in arrays/maps/tuples/nullable layouts as well as direct
  fields. Strong layout edges are never broken; dynamic-container cycle edges
  remain weak. The forward component/container native regression passes locally.

## Verification and evidence boundaries

- [x] Parser/model contract written in Wio passes VM. It exercises every typed
  field binding, missing/empty distinction, UTF-8, escapes, positions, numeric
  limits and malformed inputs. Orchestration tests also pass all repository
  manifests and unchanged multiline/empty arguments reaching a VM application.
- [x] Native parser/model contract passed (94.05 seconds before adding the
  additional all-field assertions); latest all-field native run follows below.
- [x] Latest package suite: 36/36 methods, 24.858 seconds, no skips locally.
  Includes public/internal access, wildcard/overload selection, aliases sharing
  initialization, Typed/Lowered identity and primary-file symlink deduplication.
- [x] Latest adjacent rerun: 6/6 frontend/pipeline/package API, analysis-only
  project check and reference inventory/link gates, 5.52 seconds.
- [x] Earlier scoped run: 13/14 gates passed. The one failure pinned the obsolete
  generic `Invalid makewio` text; it now checks the precise located missing-`=`
  diagnostic and passed the adjacent rerun. This was not counted as a 14/14 pass.
  Early development failures/reproducers are preserved under `artifacts/02032-*`.
- [x] Version tool: 76 files checked, no drift at 0.20.32. SDK descriptor/ABI
  versions are unchanged. VS Code receives metadata alignment, not new features.
- [ ] Latest native acceptance and affected local gate receipt.
- [ ] Windows/Ubuntu/Intel macOS: 14 affected CTests + 2 standalone consumers.
- Windows and Ubuntu passed the original 14 gates + 2 standalone consumers at
  `259e3966`. macOS failed during bootstrap on the incomplete component type;
  that failure is preserved, not a platform pass. Follow-up qualification runs
  the expanded 16-gate closure on macOS and the four affected backend/native gates
  on Windows/Ubuntu. The earlier `325504d6` run was cancelled because the root
  CMake version edit was omitted from staging; it is not a qualification pass.
- [ ] Isolated installed package: parser and source-package acceptance with the
  bundled native toolchain; exact archive contents and remote asset digests.
- [ ] Antivirus scans, PR/main merge, tag and public assets.
- [ ] Companion releases, production web/reference and download checks.
- [ ] Core branch retention: main plus last five releases, after unique-work audit.

No full compiler/runtime suite or heavy optimization benchmarks are claimed.
Package privacy is source access control, not a security sandbox against arbitrary
native code. Public source modules and binary `[Export]` remain distinct.
Transitive graphs/conflicts/cycles are 0.20.33; native input/cache composition and
real Window/Graphics package acceptance are 0.20.34. No registry restore is added.
