# Wio 0.20.33 — transitive local source-package graphs

Scoped qualification record, not a full-suite claim. The owner authorized main
merge and publication after qualification. Final asset, security, publication
and deployment receipts belong to the published release notes; this file is
frozen before publication.

## Implementation

- Separate Wio `project_package_graph.wio` owns manifest discovery, canonical
  source identity and iterative DFS. Parse/cache each physical manifest once;
  relative paths belong to the declaring manifest, not a global consumer CWD.
- One canonical source and one version per package. Diamonds deduplicate;
  cycles, missing/ambiguous manifests, mismatched names, conflicting versions
  and same-version/different-source identities fail with dependency-chain context.
- Optional typed dependency `version` is an exact SemVer string. Every incoming
  edge checks it, including cache hits. Ranges/registry restore remain later work.
- Value-owned frontend dependency edges govern imports and loaded-symbol access.
  A root consumer cannot import or name transitives without declaring them.
  Package-owned local short imports and public/internal module rules remain intact.
- Describe exposes deterministic closure/direct/dependency metadata. Content
  invalidation includes all graph sources/manifests and the root consumer manifest,
  including preserved-mtime edits. Invalid graphs must preserve prior outputs.
- Legacy non-package manifests retain their fast empty-context path. Iterative
  resolution is bounded to 1,024 nodes including project and 65,536 edges.
- EN/TR contract and impact-labelled graph CLI/native final gates are added.
  No SDK ABI/descriptor change; no package-native composition in this patch.

## Qualification evidence

- [x] New Wio CLI frontend `--dry-run` passes. The first manual attempt used the
  nonexistent `--analyze-only` spelling; it failed argument parsing, not analysis.
- [x] Typed dependency-field/parser contract passes in VM (`makewio-parser-ok`).
- [x] Standalone source-package API graph/visibility/cycle tests pass locally.
- [x] VM-development CLI: initial diamond/owned-project/cycle cases 3/3 in 5.486s.
- [x] VM-development CLI: existing package scenarios 36/36 in 25.065s, no skips.
- The first 20-case development run failed: deep-graph stress exceeded the
  interpreted development CLI's 240-second limit, and a local-import fixture
  incorrectly exposed a declaration from an internal file. The latter was
  correctly rejected by privacy rules; its facade now declares a public wrapper.
  Both original reproducers/logs are retained. This failed run is not a full
  graph pass; the corrected/native-production receipts are listed separately.
- [x] Corrected development fixture and new ambiguous/root-collision/IR identity
  scenarios pass 4/4 in 3.898s on the VM-development CLI.
- [x] Native-production CLI: full graph suite 23/23 in 27.383s, no skips,
  including the 1,024-node stress limit, symlink diamond, both IR identities,
  preserved-mtime edits and failed-graph output protection. This qualifies the
  shipped CLI executing VM applications, not a claim that the interpreted
  development CLI's earlier stress timeout passed.
- [x] Version tool checks 76 files with no drift at 0.20.33. Real CLI help
  snapshot includes 28 command forms and 111 reviewed EN/TR descriptions.
- [x] Native-production CLI local affected closure: 18/18 CTests in 370.47s.
  This includes four native graph final scenarios (97.57s), the three prior
  package native final scenarios (84.46s), native parser (70.87s), graph VM
  scenarios (23.56s), existing package suite, frontend/pipeline/SDK, reference,
  daily CLI and analysis-only boundaries. This is selective, not a full suite.
- [x] Qualified compiler source: `79c865525819a3d81057c687c6b7641e4ad9ad25`.
  [Windows/Ubuntu/Intel macOS CI](https://github.com/tynes0/wio/actions/runs/49019142361)
  passes all 18 affected CTests on each platform, with zero skipped CTests;
  reported durations are 257s/168s/275s respectively. Two independent frontend
  consumer tests also pass on each platform. No full-suite claim is made.
- [x] Fresh isolated Windows installation, using only its bundled toolchain:
  graph VM 23/23 (38.608s), previous source-package VM suite 36/36 (28.247s),
  typed manifest/parser suite 4/4 (5.939s), no skips. Bundled Geometry passes
  check and prints `package-reference:42` with both native and VM backends;
  VM reuses the standard adapter without a project C++ build.
- [x] Installed native graph final: 4/4 in 143.105s (diamond identity, owned
  project, preserved-mtime edit and failure-safe outputs). An earlier manual
  invocation misspelled two unittest selectors; its two AttributeErrors are
  retained in the original log and are not counted as product failures/passes.
  The corrected four-selector invocation passed without skips.
- [x] All 4,329 files match exactly across final ZIP, staging and installation.
  Six critical binaries match the qualified producer. No VM-development CLI
  launcher/adapter is included in the distribution.
- [x] VS Code local package: 33 passed, 9 opt-in skipped; Windows/Ubuntu checks
  pass. This is metadata alignment only, not an IDE feature update. Web local
  build passes 52 tests and produces 225 crawlable pages, 100 bilingual reference
  pages and the 60-module std inventory. Source-package navigation headings and
  both languages describe the current transitive/direct-owner contract.
- Publication gates: final protected asset scans, PR/main/tag/assets,
  companion alignment and anonymous live checks.
  Record their final outcomes in release notes, not as pre-emptive passes here.
- Branch retention: audit unique commits and active worktrees before removing
  0.20.28; retain main and 0.20.29–0.20.33. Preserve detached historical worktrees
  and both saved stashes. Final execution receipt belongs to release notes.

VM-first development uses a disposable CLI launcher/adapter generated from the
qualified isolated 0.20.32 toolchain. It is not a shipped 0.20.33 binary. Its first
manifest collided native and VM executable paths; this was rejected safely and
the development-only names were separated. Final receipts must use the rebuilt
native CLI and shipped 0.20.33 artifacts, not relabel a development run.

No heavy compiler/runtime optimization benchmark or full suite is claimed.
Native dependency inputs/cache composition and real Window/Graphics package
integration remain 0.20.34; registry/Git distribution remains the integration family.
