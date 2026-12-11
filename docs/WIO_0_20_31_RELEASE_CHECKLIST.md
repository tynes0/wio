# Wio 0.20.31 — direct local source packages

Status: implementation and scoped compiler qualification complete at 2aec5145;
final distribution/publication gates follow below. This frozen pre-publication
record is not a publication announcement or full-suite claim.

## Product changes

- `[package]` name/version/sourceRoot/entry and direct `[dependencies.NAME] path`
  manifests are read by the Wio CLI. Existing projects do not need package
  metadata. Existing assets/files and empty legacy deployment sections remain
  valid. Names, SemVer, paths, facade containment and partial identities/missing
  dependency paths are validated. Dependency manifests are selected explicitly.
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

- [x] Standalone frontend/API consumers without backend/runtime: 2/2 locally
      and 2/2 on each qualification platform.
- [x] 26 package CLI scenarios pass VM-first; native warm-edit/no-op final
      differential passes, including preserved source modification times.
- [x] Local 12/12 adjacent CLI, frontend, pipeline, SDK and reference CTests
      pass in 87.43 seconds. Impact-tool unit tests: 46/46.
- [x] Windows/Ubuntu/Intel macOS each pass 12 scoped CTests and 2 standalone
      consumers at 2aec5145e1badeab6daf9a490dae6da9a2279f52:
      https://github.com/tynes0/wio/actions/runs/48840983675 .
- [x] Isolated installation: 26/26 package scenarios and the bundled-toolchain
      native warm-edit/no-op final pass. Final data-complete distribution has
      identical qualified core/CLI/VM/std-adapter/tool binaries; its bundled
      Geometry reference passes check and prints package-reference:42 in both
      VM (standard adapter, no project C++ build) and native. No user install or
      environment variables were changed.
- [x] Version tool: 76 files, no drift. VSCode 33 pass / 9 opt-in skips;
      web 47 pass, 225 crawlable pages / 100 EN/TR reference pages. VSCode is
      metadata alignment, not a new editor resolver/debugger implementation.
- [ ] Final distribution integrity, protected security scans and installer.
- [ ] Main PR/merge/tag/assets, web deployment and last-five branch retention.

Early development failures remain in local `artifacts/02031-*` logs. In
particular, an initial CLI snapshot preceded missing-path validation, and
the Windows symlink fixture exposed MinGW canonical-path behavior. A later
successful source revision must replace those failures explicitly; they are
not silently counted as passes. Reused 0.20.30 evidence keeps its original
source/platform identity and does not become a new full-suite run.

The superseded aaed7107 CI run 48839214305 was cancelled after finding legacy
deployment-field opt-in incompatibility; it is not reported as passed.

The automatic conservative impact plan selected 1,145 tests and required review.
It was preserved, not silently truncated or executed as a full-suite pass. The
reviewed set above covers new resolution/context behavior and adjacent users;
sema/WIR/bytecode/VM/runtime implementation remained unchanged, and empty source
contexts preserve legacy import lookup. Runtime changes are a private CLI path
adapter and installation of its shared header, not generic std filesystem changes.

Distribution follow-up: the old docs install glob copied Markdown/JSON but not
the new runnable reference's source/manifest files. A dedicated data-only install
component now includes exactly five files. Its local CTest passes in 0.70 seconds;
the follow-up does not change any qualified compiler/runtime/SDK implementation.
Final publication receipts belong to
https://github.com/tynes0/wio/releases/tag/v0.20.31 .
