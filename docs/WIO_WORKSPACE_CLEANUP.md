# Safe workspace artifact maintenance

The cleanup tools operate outside the compiler/runtime/SDK/VM implementations.
They do not run `git clean`, prune worktrees, rewrite history, remove branches,
change permissions, or recursively remove build trees.

## Why the workspace grows

Many CMake integration tests create new randomly named scratch directories on
each run. Installed SDKs, native cohorts, object files, PDB/ILK files and package
stages remain afterwards. Release qualification can retain several installed
copies of the complete portable toolchain, in addition to the ZIP and installer.

Benchmark preparation intentionally retains frozen sources, manifests, samples,
executable identities and build records. These are reproducibility history;
they must not be treated as ordinary cache. `.gitignore` prevents indexing,
not disk accumulation.

Legacy Git worktrees may live beneath `build/`, and editor dependency
junctions can point outside this repository. Never delete `build/` recursively.
Consider placing future worktrees outside disposable output roots, but migrate
existing worktrees deliberately using Git rather than filesystem moves. Wio
development now uses only the repository root and `releases/<version>` branches.

## Audit, review, apply

Finish build/test/package processes first. Preserve any exact old executable
needed for debugging or benchmark reproduction. The following commands use
Python and work without a PowerShell cleanup script:

```text
python tools/workspace_cleanup.py audit --root . --report-dir artifacts/workspace-cleanup/SESSION/before
python tools/workspace_cleanup.py plan --root . --inventory-dir artifacts/workspace-cleanup/SESSION/before --plan artifacts/workspace-cleanup/SESSION/plan.json --min-age-hours 168
python tools/workspace_cleanup.py review --root . --inventory-dir artifacts/workspace-cleanup/SESSION/before --plan artifacts/workspace-cleanup/SESSION/plan.json
python tools/workspace_cleanup.py apply --root . --plan artifacts/workspace-cleanup/SESSION/plan.reviewed.json
```

The last command is **dry-run by default**. Inspect the plan and its digest.
Only then explicitly apply it:

```text
python tools/workspace_cleanup.py apply --root . --plan artifacts/workspace-cleanup/SESSION/plan.reviewed.json --confirm PRINTED_DIGEST --yes
```

The default age threshold is 24 hours; 168 hours is a conservative weekly
maintenance choice. `--archive-copies-approved` is a separate opt-in for staged
distribution copies. It requires a retained ZIP member with the same SHA-256;
it does not authorize deleting original source/dependency trees. Final release
packages and release archives remain protected.

After a replacement build has been verified, `plan --retire-build build/OLD`
can explicitly retire that old CMake configuration's core compiled products and
intermediates. Its cache/project files remain. The nearest owning CMake cache
is used: retiring an outer build does not retire a nested active configuration.
Source/dependency/benchmark protections, producer evidence and age checks still
apply; this is not permission to recursively remove a build tree.

Makefile/MinGW outputs are recognized from the literal compiled-output lists
in generated `cmake_clean.cmake` manifests. These manifests are parsed, never
executed. Source files, symbolic expressions and paths outside the nearest
owning build are rejected. `build/current` products stay protected unless that
exact configuration is explicitly retired for a clean rebuild. Its CMake cache,
toolchain selection and dependency sources remain intact.

`review --only-prefix build` can narrow a workspace-wide audit/plan to build
outputs only. Review never adds deletion candidates. Once a plan has captured
source fingerprints, finish source edits before generating a fresh final plan;
apply refuses changed protected sources or changed producer recipes.

After a completed session, `compact --root . --report-dir
artifacts/workspace-cleanup/SESSION` can compress the large generated inventory,
plan and deletion journals into a SHA-256-verified proof ZIP. Summaries, the
human-readable report and the separate historical JSON backup remain directly
accessible. Extract the proof ZIP to a new directory when inspecting old full
manifests; do not force a completed deletion plan to run again.

An optional `prune-empty` command, with the same plan/digest and `--yes`, removes
only empty generated parent directories of files actually deleted. It never
recurses or follows junctions. Without `--yes`, it only reports a dry-run.

## Guarantees and limits

- Git-tracked files are never eligible for the normal artifact cleanup.
- Nested worktree sources, original dependencies, benchmark history, primary
  compiler/VM products and build configurations are protected.
- Untracked alone is never evidence that a file is disposable.
- Generated build outputs need CMake/CTest provenance. Unknown binaries, scratch
  sources and unproven generated C++ stay in place for individual review.
- File identity, size, timestamp, hardlinks, SHA-256, retained regeneration proof
  and path containment are checked. Changed or locked files are skipped.
- Reparse points are not followed, Git metadata cannot be targeted, and all
  paths must remain inside the explicit workspace.
- No operation forces locks or changes ACLs/read-only attributes. Stop builds
  first; this is not a live-build garbage collector.
- Each deletion is recorded in a JSONL journal. After interruption, audit and
  generate a fresh plan rather than forcing a stale plan to run.
- Reports/plans may only be written beneath ignored
  `artifacts/workspace-cleanup/` so a report argument cannot overwrite source.

## Historical JSON decluttering

`tools/archive_workspace_evidence.py` is separate because removing tracked
historical data requires explicit owner approval. Its `prepare` command makes
a verified ignored ZIP, scans source/build consumers, preserves manual edits
and prepares citation-only Markdown rewrites. `apply` requires the reviewed
manifest digest. It only removes the explicitly reviewed flat
`docs/evidence/*.json` snapshots after archive/source verification.

This does not remove raw benchmark history: original bytes remain in the ZIP
and immutable Git revision, while source/verifier scripts and versioned raw ZIPs
stay in the repository. See [historical evidence](evidence/README.md).

## Focused tooling tests

```text
python -m unittest discover -s tests/tools -p "test_*workspace*.py" -v
```

These tests use synthetic temporary files; no Wio compiler build or full
language test suite is required. Windows sandbox ACL restrictions may require
running the focused tests from a normal user terminal.
