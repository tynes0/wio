# Wio 0.20.31 — direct local source packages

Status: implementation and scoped qualification in progress; not a publication
announcement or full-suite claim.

## Product changes

- `[package]` name/version/sourceRoot/entry and direct `[dependencies.NAME] path`
  manifests are read by the Wio CLI. Existing projects do not need package
  metadata. Names, SemVer, paths, facade containment and duplicate/empty
  declarations are validated. Dependency manifests are selected explicitly.
- `use Package;` selects the manifest facade. Short author-side imports search
  source-relative and owning-package roots only, without global-root fallback.
  No implicit realm or native-runtime initialization is introduced.
- Value-owned `wio::frontend::SourcePackages` provides a standalone source-tree
  C++ resolver API. The common header-only host path utility and private CLI
  adapter use real handle-resolved Windows paths; generic std filesystem APIs
  are unchanged. The Windows symlink reproducer is retained as a regression.
- Project/file check and emit inherit the same context. Describe reports package
  metadata; dependency files/manifests participate in VM/native invalidation.
  Content hashes catch package edits even if modification times are preserved.
  Package output paths cannot overwrite dependency source roots.
- EN/TR guides and a runnable two-project reference fixture demonstrate the
  package/realm distinction and supported boundary.

## Explicit boundaries

0.20.32 owns exported submodules, full public/internal symbol isolation, alias
identity and IR ownership metadata. 0.20.33 owns transitive graphs/conflicts/
cycles. 0.20.34 owns package-native inputs/cache composition and real Window/
Graphics acceptance. Those unimplemented dependency inputs are rejected now,
not silently inherited or presented as implemented. Git/registry restore and
binary/SDK package contracts remain later work. The 0.21.x plan is unchanged.

## Gates

- [ ] Standalone frontend/API consumers without backend/runtime dependencies.
- [ ] New package CLI scenarios, VM-first; explicit native final differential.
- [ ] Adjacent CLI, analysis-only, pipeline and reference gates, by impact.
- [ ] Three-platform scoped qualification and source identity receipt.
- [ ] Isolated installed package reference check, VM/native run and tool checks.
- [ ] Core/SDK/VSCode/web version alignment; companion package/build receipts.
- [ ] Final distribution integrity, protected security scans and installer.
- [ ] Main PR/merge/tag/assets, web deployment and last-five branch retention.

Early development failures remain in local `artifacts/02031-*` logs. In
particular, an initial CLI snapshot preceded the empty-section validation, and
the Windows symlink fixture exposed MinGW canonical-path behavior. A later
successful source revision must replace those failures explicitly; they are
not silently counted as passes. Reused 0.20.30 evidence keeps its original
source/platform identity and does not become a new full-suite run.
