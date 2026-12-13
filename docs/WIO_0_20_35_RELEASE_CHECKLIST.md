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
- [ ] Corrected local model, original scalar consumer and Playground gates.
- [ ] Standalone model-only consumer and scoped matrix: GNU Linux Release,
  Windows Debug and macOS Release. Preserve failed/reused source identity.
- [ ] Rebuilt production version metadata, isolated installed acceptance and
  packaged native/VM smoke. Selective verification is not a full-suite claim.
- [ ] Version tool checks core/SDK/web/VSCode alignment; SDK ABI remains unchanged.
- [ ] Final package/ZIP/install hashes, protected scans, remote download hashes.
- [ ] PR/main merge, public tag/release, live web download/documentation checks.
- [ ] Close issues #71/#72 only after the applicable corrected tests pass.
- [ ] Retain main and release branches 0.20.31–0.20.35 after auditing unique work.

Logs and scratch reproducers remain under ignored `artifacts/` and `build/`.
Do not replace failing expectations with unconditional skips or claim unrelated
full CI/benchmarks have passed. Follow-up broader CI results must be reported.
