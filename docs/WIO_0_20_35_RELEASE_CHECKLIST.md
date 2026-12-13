# Wio 0.20.35 — model linkage and truthful Playground warm-build gates

The owner authorized both fixes, scoped CI qualification, main merge and release.
Published 0.20.34 tags/assets are immutable. This is a corrective release, not an
evidence-only version or a new language/stdlib feature slice.

## Implementation

- The Lowered WIR verifier calls `lowerHierarchy` to check canonical cast,
  dispatch and lifecycle metadata. Its implementation now belongs to the
  `wio_lowered_wir_model` archive, shared by the verifier and higher lowering
  passes. No upward dependency, static archive cycle, whole-archive flag or
  implementation duplication is introduced. The helper's C++ body is unchanged.
- A consumer links **only** that model, canonicalizes a tiny object hierarchy,
  verifies it, then corrupts its cast table and requires LIR1530. The same source
  is built as an external CMake consumer and an ordinary compiler test target.
- Playground's old tests captured stdout and stderr separately but searched only
  stdout for `up to date`. CLI progress is intentionally stderr (`Progress` in
  `cli/common.wio`). Tests now check the correct channel and independently compare
  executable and argument-receipt content hashes and write timestamps across warm
  builds. A delay makes rewrites observable on whole-second timestamp filesystems.
- Application stdout has an explicit marker and must not contain compiler
  progress. Quiet warm reuse must retain application output, suppress progress
  and leave both artifacts untouched. Changed flags still change actual program
  behavior; invalid compiler flags must fail, retain the last executable and
  invalidate the success receipt before a successful recovery rebuild.
- No CLI output-channel reversal, cache invalidation bypass, VM/macOS adapter
  policy change, runtime ABI change or generated-code optimization is needed.

## Before / after receipts

- [x] Existing local Playground profile/signature tests fail 0/2 in 27.78s at
  the 0.20.34 implementation, matching broad Windows/macOS CI symptoms.
- [x] New model-only consumer fails to link with MinGW GNU ld before the CMake
  source-ownership correction: unresolved `lowerHierarchy` from both the consumer
  and Lowered verifier. The first unconfigured-target invocation is retained
  separately and is not counted as the linker reproducer.
- [x] Corrected local model, original scalar consumer and Playground gates: 4/4
  pass in 165.11s. Standalone model consumer separately builds from a fresh
  external project, links only model/core/source dependencies and passes.
- [x] Standalone model-only consumer and scoped matrix: GNU Linux Release,
  Windows Debug and macOS Release. Preserve failed/reused source identity.
  Source `2e8a8c10c430e5651e741afa5c36a72f8336821f`,
  [scoped matrix](https://github.com/tynes0/wio/actions/runs/49057314178): Ubuntu
  and macOS each pass the standalone gate plus all 10 adjacent CTests in
  93.21s/76.83s. Windows Debug also passes the standalone gate and all 10 CTests
  in 199.47s.
  The workflow's unrelated full frontend job is intentionally unselected, not a
  skipped supported scenario. Original broad failed runs are retained as history.
- [x] Rebuilt production version metadata, isolated installed acceptance and
  packaged native/VM smoke. Selective verification is not a full-suite claim.
  All production tools rebuild successfully. Post-build model/scalar/pipeline/
  hierarchy/C++ backend/SDK group passes 7/7 in 19.03s. An earlier local invocation
  was started before two test executables existed: 9 passed, 2 were Not Run; that
  attempt is retained and is not a green 11/11 run. Both missing cases pass in
  the final group. Its CLI/Playground gates had passed against the rebuilt CLI.
  Fresh isolated installation passes the strengthened native signature/quiet/
  flag/failure-recovery fixture, native/VM application stdout parity, VM package
  production and execution after relocation to a Unicode/spaced path from an
  unrelated CWD with WIO_ROOT pointing to a nonexistent toolchain.
- [x] Version tool checks 76 core/SDK/web/VSCode files with zero drift at 0.20.35;
  SDK ABI remains unchanged. Web's 52 local tests/build and Windows/Ubuntu VSIX
  CI pass; VS Code receives metadata alignment only.
  ZIP/staged/installed content matches for all 4,331 files; six critical shipped
  binaries match the final producer. Final ZIP SHA-256 is
  `bb0af3ebc6415f43370dbdf3fbb911e26522538d17ca9e7864720e8b54012a43`.
- [ ] Protected final scans, remote download hashes.
- [ ] PR/main merge, public tag/release, live web download/documentation checks.
- [ ] Close issues #71/#72 only after the applicable corrected tests pass.
- [ ] Retain main and release branches 0.20.31–0.20.35 after auditing unique work.

Logs and scratch reproducers remain under ignored `artifacts/` and `build/`.
Do not replace failing expectations with unconditional skips or claim unrelated
full CI/benchmarks have passed. Follow-up broader CI results must be reported.

This packaged checklist is frozen before publication. The final protected
scan/installer/publication/download receipts belong in the public release notes;
unchecked publication items here are not a claim of a failed functional test.
