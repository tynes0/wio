# Wio 0.20.32 — typed makewio and source-package publicity

Implementation, scoped platform qualification and installed acceptance are
complete. This is a frozen pre-publication record, not a full-suite claim.
Final security/publication receipts belong to
https://github.com/tynes0/wio/releases/tag/v0.20.32 . The owner authorized merge
and publication after qualification; the 0.21.x scope remains unchanged.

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
- [x] Latest native parser/model contract, including every typed field binding,
  passed in 70.086 seconds with the rebuilt backend/CLI.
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
- [x] Latest local backend/layout CTests: 2/2 in 40.58 seconds. Parser CLI/VM
  harness: 4/4 in 2.875 seconds. The first manual invocation supplied a nonexistent
  runner filename; that invocation failed and is preserved, not counted as a
  pass. Repeating with the actual `wio-vm.exe` passed. The harness now accepts a
  separate fixture source root for installed-toolchain acceptance.
- [x] Windows/Ubuntu/Intel macOS scoped platform qualification.
- Windows and Ubuntu passed the original 14 gates + 2 standalone consumers at
  `259e3966`. macOS failed during bootstrap on the incomplete component type;
  that failure is preserved, not a platform pass. Follow-up qualification runs
  the expanded 16-gate closure on macOS and the four affected backend/native gates
  on Windows/Ubuntu. The earlier `325504d6` run was cancelled because the root
  CMake version edit was omitted from staging; it is not a qualification pass.
- [x] Windows follow-up: 4/4 backend/native gates in 129.77 seconds at
  `5677f610`, https://github.com/tynes0/wio/actions/runs/48900004091 .
- [x] Ubuntu follow-up: 4/4 backend/native gates in 60.94 seconds at
  `5677f610`, https://github.com/tynes0/wio/actions/runs/48900008642 .
  The original Windows/Ubuntu 14 gates + 2 consumers remain source-identified
  evidence at `259e3966`; they are not relabelled as fresh full-suite runs.
- [x] Intel macOS follow-up: 16/16 affected CTests in 237.15 seconds and 2/2
  backend-free standalone consumers at `5677f610`,
  https://github.com/tynes0/wio/actions/runs/48899999556 .
- [x] Isolated installed package: parser/manifest CLI 4/4 in 14.921 seconds,
  source-package VM scenarios 36/36 in 71.671 seconds (no skips), and four native
  scenarios in 172.024 seconds. Native acceptance includes warm edits/no-op,
  exported aliases, realm-less alias initialization and public-generic selection
  in the presence of a private exact overload. Bundled MinGW is used.
- [x] Bundled Geometry reference: check succeeds; VM and native both print
  `package-reference:42`. VM reuses the standard native adapter without compiling
  project C++. Build outputs remain outside the installed source tree; no user
  installation or persistent environment variables were changed.
- [x] All 4,328 archive/staged/installed files have identical SHA-256 hashes.
  Six compiler/CLI/VM/std-adapter/benchmark/version-tool binaries also match the
  qualified local build exactly. Final ZIP SHA-256:
  `5a96c24177dd85787fc7c919acdb5802d164155cd495dd8735f26b75e3299d31`.
- [ ] Remote asset digests and final protected security scans.
- [ ] Antivirus scans, PR/main merge, tag and public assets.
- [ ] Companion releases, production web/reference and download checks.
- [ ] Core branch retention: main plus last five releases, after unique-work audit.

No full compiler/runtime suite or heavy optimization benchmarks are claimed.
Package privacy is source access control, not a security sandbox against arbitrary
native code. Public source modules and binary `[Export]` remain distinct.
Transitive graphs/conflicts/cycles are 0.20.33; native input/cache composition and
real Window/Graphics package acceptance are 0.20.34. No registry restore is added.
