# Wio Editor Ecosystem Plan

This document defines Wio's own IDE and the compiler-owned tooling shared by
editor clients. It distinguishes pre-v1 work from post-v1 integrations.

Owner decision **2026-12-10** supersedes the earlier Rider-first delivery order:
use the `0.22.x` IDE/tooling slot for **our own IDE, written in Wio native**.
New Visual Studio and Rider/CLion integrations move **after v1** and are no
longer v1 blockers. Maintain the existing VS Code integration without making
its new feature/service rollout a v1 gate; external-client expansion, including
that rollout, is post-v1. A matching package version alone does not mean its
feature set has improved. This patch
records the decision only; it does not implement an IDE.

Owner ecosystem decision **2026-12-11**: WioIDE lives independently at
`F:\Projects\wio-ide` and consumes optional WioWindow, OpenGL-first WioGraphics
and ImGui-first WioGUI repositories. WioAudio uses a separately hardened Myro
library and does not block the IDE. Independent package versions and the early
0.20.31+ source-package core are specified in the
[package/ecosystem plan](WIO_PACKAGE_ECOSYSTEM_PLAN.md); the existing 0.21.x
language/std and 0.22.x compiler-service/IDE order remains.

Owner checkpoint **2026-12-04**: VSCode is the integration currently in use,
and the owner reports many bugs there. Re-audit actual project/single-file/
library, native include, check/run, configuration and buffer behavior during
the IDE work rather than treating package version alignment as feature parity.
VS/Rider/CLion below are post-v1 targets, not a claim of currently complete
clients. [Decisions E-01 through E-05](WIO_V1_DESIGN_DECISIONS.md) reaffirm the
compiler-owned service and analysis-only default; no editor implementation is
changed by this planning update.

The product targets are:

- a Wio-native IDE, using WioWindow/WioGraphics/WioGUI as those modules mature;
- maintained `wio-vscode` for Visual Studio Code;
- post-v1 `wio-vs` for Visual Studio 2022 and later supported versions;
- one IntelliJ Platform plugin, provisionally named `wio-jetbrains`, tested and
  distributed for both JetBrains Rider and CLion.

Rider and CLion share the IntelliJ Platform, so syntax, project discovery,
language-server transport, navigation, diagnostics, formatting, and Wio
commands should live in one plugin codebase. Product-specific adapters are
allowed only where Rider or CLion exposes a genuinely different project/build
integration API. We should not maintain separate Wio parsers for the two IDEs.

The shared plugin core depends only on IntelliJ Platform modules available in
both products. Rider- or CLion-specific modules belong in optional descriptors
and adapter source sets, and the compatibility matrix is verified with the
JetBrains Plugin Verifier. The Wio client must not depend on CLion Classic C++
PSI APIs: CLion 2026.2 ships Nova as its only bundled C++ engine, while Wio
syntax and semantics already belong to the compiler-owned service. See the
[JetBrains product compatibility guide](https://plugins.jetbrains.com/docs/intellij/plugin-compatibility.html)
and [CLion plugin guide](https://plugins.jetbrains.com/docs/intellij/clion.html).

---

## 1. Shared Architecture

The compiler is the semantic authority. Every editor uses the same layers:

1. a small editor-native client handles activation, settings, commands, UI,
   installation discovery, and protocol transport;
2. the Wio CLI/compiler owns project discovery, parsing, name resolution,
   types, generics, extensions, attributes, diagnostics, formatting, and
   language intelligence;
3. a versioned language-service protocol carries diagnostics, completion,
   hover, signatures, definitions, references, symbols, semantic tokens,
   formatting, and workspace/project state;
4. lightweight TextMate or IDE-native syntax rules provide immediate color
   before the semantic service is ready.

No editor extension may silently invent different Wio semantics. A temporary
source index may provide a fallback, but compiler results win and the fallback
must be removable.

### Compiler-stage libraries and future self-hosting (accepted 2026-11-27)

Prepare the compiler for reuse and eventual incremental self-hosting by splitting
its stages into linked library targets in the same repository/release. This is
an architecture/refactoring decision, not authorization to rewrite the compiler
in Wio now or an additional v1 feature gate. Small interface/dependency changes
are acceptable when required; preserve language behavior, stable identities,
source locations, ownership, diagnostics and native/VM results.

Provisional target boundaries, subject to an actual dependency audit:

- source management and diagnostics, with shared AST/type/IR models placed in
  narrowly owned support libraries as needed;
- lexer;
- parser;
- semantic analysis, name/type resolution, generics and attributes;
- Typed WIR construction and verification;
- canonical lowering;
- IR optimization passes;
- C++ backend;
- bytecode backend;
- a thin compiler orchestration/facade target that composes those stages.

Owner reaffirmation on 2026-11-30: the source/AST, semantic API, Typed/Lowered WIR
ownership and thin backend/native-driver boundaries are **0.20.x** acceptance
items 20X-01 through 20X-04, not work silently postponed until the IDE sprint.
CLI check uses that reusable frontend. Persistent workspace/language-service
state and the Wio-native IDE remain 0.22.x; the complete diagnostic-code system also
remains there, while existing CLI streams/exits/machine-output consistency is
20X-06. See the [full nine-item ledger](WIO_V1_RELEASE_PLAN.md#explicit-020x-remaining-work-ledger-reaffirmed-2026-11-30).

Begin with CMake/source ownership and dependency direction rather than a broad
algorithm rewrite. Break genuine cycles with small interfaces instead of
duplicating semantic logic or putting every private helper in a shared library.
Retain convenient compiler-facing APIs and qualify target builds, installed
headers/linking and existing behavior. The VM/runtime remain independently
usable; this preparation must not pull the compiler into deployed VM programs.

These are in-process libraries, normally static targets, not one executable or
repository per stage. Do not introduce mandatory serialization, IPC, or temporary
files between stages. Keep data/lifetime contracts explicit so a future Wio
implementation can cross a deliberate language-neutral adapter boundary without
depending on private C++ class layouts. This does not require adding an ABI
adapter to every current C++-to-C++ call or claiming today's SDK can host every
compiler-internal value.

Delivery is separate from IDE incremental analysis: an independent mechanical
refactoring slice may precede the IDE sprint; the language service then reuses
the same frontend and adds persistent workspace state, dependency invalidation,
unsaved buffers and request cancellation. Project-aware analysis-only checks
must replace build-on-save independently of the larger split. Splitting targets
alone does not implement incremental analysis or establish a compile-time win.

Future self-hosting can replace the lexer first, then parser and later stages,
using the existing compiler as the seed and differential tests at each boundary.
Actual Wio rewrites/bootstrap are separately scheduled future work, distinct from
the already self-hosted CLI; see [the roadmap](WIO_POST_V1_ROADMAP.md).

---

## 2. Version and Compatibility Contract

Official shipped editor artifacts use the same product version as Wio.
Unimplemented clients do not need placeholder packages or release artifacts:

| Wio | VS Code | Visual Studio | Rider/CLion | Website docs |
| --- | --- | --- | --- | --- |
| `0.13.0` | `0.13.0` | planned | planned | `0.13.0` |
| current pre-v1 | version-aligned | post-v1 | post-v1 | version-aligned |
| `1.0.0` | `1.0.0` | post-v1 | post-v1 | `1.0.0` |

The product version and language-service protocol version are independent.
Clients perform a handshake and report an actionable compatibility diagnostic
instead of guessing when the protocol is unsupported.

All official extension packages are produced and tested during the matching
Wio release freeze. An editor-only emergency patch may advance first within the
same major/minor compatibility line, but the next Wio patch realigns it.

---

## 3. Delivery Plan

Scheduling decision updated 2026-12-10: necessary compiler-stage separation
and analysis-only project-check preparation belong to `0.20.x`; shared
frontend/language-service, the Wio-native IDE, formatter and diagnostics
belong to `0.22.x`, followed by product/SDK qualification in `0.23.x`. This is
the current [release train](WIO_V1_RELEASE_PLAN.md#approved-remaining-order-2026-11-27).
The v0.13-v0.18 scopes below are historical planning notes, not completed
deliveries or current deadlines. Their external-client work is now post-v1;
compiler-owned semantics remain mandatory.

### 0.22.x - Wio-native IDE and Shared Service

This slice runs in `0.22.x`, after daily usability and language/std contract
closure and before `0.23.x` SDK/product qualification. Build the IDE in usable
increments rather than requiring a complete Rider/C#-level feature set upfront.

Delivery order is intentionally user-driven:

1. audit the existing VS Code command/project behavior and retain its support;
2. establish the compiler-owned service, diagnostics and formatting boundaries;
3. build a Wio-native editor shell: project tree, tabs, text buffers, clear
   Rider-inspired semantic colors, settings, and build/check/run output;
4. connect manifest-aware Wio/native C/C++ projects to the shared service;
5. qualify an installable baseline and decide the small debugger scope then;
6. after v1, add Visual Studio and a shared Rider/CLion client using that service.

The IDE should be conventional and modern, with good Wio/C/C++ integration,
not a new parser or build system. Generic files can initially open as text.
Native/VM debug surfaces should share compiler source mappings; full debugging
is not silently added as a v1 blocker. The detailed MVP/acceptance scope is
settled when this family starts. There is no calendar deadline imposed by this
decision and no IDE implementation hidden in the current compiler patch.

This is a delivery-scope change: new external clients and VS Code feature
expansion no longer block v1; existing shipped behavior remains supported.
Shared compiler authority, analysis-only checks, and conformance fixtures remain.

### v0.13.0 - Alignment Baseline

- align `wio-vscode` package/VSIX version with Wio;
- add `text`, Unicode literals, named typed attributes, textual const generics,
  match guards, fixed-array extent inference, and generic extension methods to
  syntax/completion/snippets/tests;
- fix stale README and compatibility claims;
- publish machine-readable product/SDK/editor/docs version metadata;
- freeze project-versus-standalone invocation behavior as a shared client rule.

### v0.14.0-v0.15.0 - Compiler Service Foundation

- stable diagnostic codes and JSON spans;
- compiler-owned project discovery and incremental workspace sessions;
- language-service handshake, capabilities, cancellation, and process lifetime;
- diagnostics, symbols, completion, hover, definition, references, signatures,
  semantic tokens, and formatting protocol slices;
- shared fixtures proving identical answers across clients.

### v0.16.0 - New Client Previews

- create `wio-vs` with VSIX packaging, Wio project/file recognition, syntax,
  diagnostics, build/run/test, and compiler-service transport;
- create the IntelliJ Platform plugin with Rider and CLion compatibility,
  `.wio` recognition, syntax, diagnostics, project discovery, commands, and
  compiler-service transport;
- publish preview artifacts using the Wio product version;
- test installation, upgrade, uninstall, paths with spaces/Unicode, and missing
  or incompatible toolchains.

### v0.17.0 - Package and Native-project Integration

- package restore/status and native dependency diagnostics in every client;
- Visual Studio solution/project integration where useful without requiring a
  second build system;
- Rider/CLion CMake/native-project integration through shared manifest truth;
- source navigation into packages and generated/native boundaries;
- preview-channel packaging in the Wio release pipeline.

### v0.18.0 - v1 Editor Parity Gate

Historical capability inventory (applied to the shipped client scope, not a
requirement to ship all external clients before v1):

- diagnostics and fix information;
- completion and signature help;
- hover, definition, references, document/workspace symbols;
- semantic tokens and canonical formatting;
- manifest-aware build, run, test, restore, and doctor commands;
- compiler/SDK version and protocol compatibility reporting;
- settings and command documentation;
- install, upgrade, uninstall, and smoke-test automation.

Advanced refactors and debugger support remain post-v1 unless they become
release blockers. The current pre-v1 scope is the Wio-native IDE baseline and
maintained VS Code support; new external clients are post-v1.

Owner checkpoint (2026-12-05): discuss a small source-level debugger before v1
when the IDE/debugging stage is reached; full debugging remains a post-v1 goal.
This is an undecided scope checkpoint, not approval to add a complete debugger
to 0.20.25 or to make C#-level debugging a new v1 blocker automatically.

---

## 4. Repository and Naming Rule

- keep `wio-vscode` as the VS Code client;
- use `wio-vs` for Visual Studio;
- prefer `wio-jetbrains` for the shared Rider/CLion plugin so its name does not
  promise support for only one IntelliJ product;
- keep protocol fixtures and compiler-owned semantics in the main `wio`
  repository;
- keep each client thin, independently packageable, and version-aligned.

If marketplace naming later favors `wio-rider`, it may be the published product
name while the source remains shared and CLion-compatible. That is a branding
decision, not an architectural fork.

---

## 5. Release Gate

For each actually shipped client and supported platform (not deferred clients):

1. install the packaged matching Wio toolchain;
2. install the packaged editor extension/plugin;
3. open console, library, native, and application fixtures;
4. compare diagnostics and language queries with compiler-owned golden results;
5. build, run, test, restore, and invoke doctor through the client;
6. verify an incompatible compiler produces a compatibility message;
7. verify upgrade and uninstall leave no stale executable or protocol process.

An editor is not declared v1-ready solely because syntax highlighting works.
