# Wio 0.20.33 — transitive local source-package graphs

Work in progress. This is not a release announcement or a full-suite claim.
The owner authorized main merge and publication after scoped qualification.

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

## Evidence so far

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
  Both original reproducers/logs are retained. This is not a full graph pass;
  native-production CLI stress and the corrected fixture still require receipts.
- [x] Corrected development fixture and new ambiguous/root-collision/IR identity
  scenarios pass 4/4 in 3.898s on the VM-development CLI.
- [x] Native-production CLI: full graph suite 23/23 in 27.383s, no skips,
  including the 1,024-node stress limit, symlink diamond, both IR identities,
  preserved-mtime edits and failed-graph output protection. This qualifies the
  shipped CLI executing VM applications, not a claim that the interpreted
  development CLI's earlier stress timeout passed.
- [x] Version tool checks 76 files with no drift at 0.20.33. Real CLI help
  snapshot includes 28 command forms and 111 reviewed EN/TR descriptions.
- [ ] Native-production CLI and impacted adjacent CTest closure.
- [ ] Windows/Linux/Intel macOS affected platform gates and standalone consumers.
- [ ] Installed/bundled-toolchain native and VM graph acceptance.
- [ ] Distribution hashes/scans, main/PR/tag/assets, aligned VSIX/web and live checks.
- [ ] Last-five core branch retention after unique-work/worktree audit.

VM-first development uses a disposable CLI launcher/adapter generated from the
qualified isolated 0.20.32 toolchain. It is not a shipped 0.20.33 binary. Its first
manifest collided native and VM executable paths; this was rejected safely and
the development-only names were separated. Final receipts must use the rebuilt
native CLI and shipped 0.20.33 artifacts, not relabel a development run.

No heavy compiler/runtime optimization benchmark or full suite is claimed.
Native dependency inputs/cache composition and real Window/Graphics package
integration remain 0.20.34; registry/Git distribution remains the integration family.
