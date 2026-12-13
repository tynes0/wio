# Wio workspace and release workflow

- The authoritative Wio working directory is `F:\Projects\wio`. Make all Wio
  source changes here, never in a second checkout under `build/`.
- Work on `releases/<version>` branches opened in this root. Do not create
  `codex/`, feature or tools branches for Wio work without an explicit request.
- Preserve unrelated working edits, untracked sources and saved stashes. The
  `workspace-before-root-alignment-2026-12-02-preserve-user-edits` stash contains
  older user edits; do not drop or blindly apply it to the current compiler.
- Finish a patch with scoped verification, commit/push, a PR to `main`, merge
  and release packaging/publication when the user has authorized that release.
  Explain actual implementation changes, not just test counts.
- After release, retain only `main` and the five latest release branches,
  locally and on origin. Audit unmerged commits and active worktrees before
  deleting other branches; preserve unique work until merged or explicitly
  determined unnecessary. Tags and published releases are not cleanup targets.
- `build/` is for reproducible outputs. Never delete it recursively: it may
  still contain legacy worktrees, benchmark history and manual files. Use the
  cleanup audit/plan/review/apply workflow and explicit validated paths.
- Patch tests are selected by impact. A selective run is not a full-suite pass;
  preserve failing reproducers and disclose skipped/unqualified cases.
- Standard-library and maintained tool/CLI/script Wio source filenames use
  PascalCase (including Main.wio). Public/internal realms use PascalCase,
  including the canonical Std root. This is a repository convention, not a
  restriction on filenames or realm identifiers in user projects. Do not rename
  native C/C++ std namespaces/headers or rewrite historical release evidence.
