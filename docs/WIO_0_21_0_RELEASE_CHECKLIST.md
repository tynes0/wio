# Wio 0.21.0 — canonical Std and maintained source names

## Scope

The owner approved the std-first 0.21.x train, PascalCase maintained Wio source
filenames, main merge and publication. This patch implements naming/public
exposure, not the later Result-first, attribute retirement, style, or heavy
optimization passes. See [migration](STD_NAMING_MIGRATION.md) and the accepted
train in [the v1 plan](WIO_V1_RELEASE_PLAN.md).

- [x] Canonical `Std` root and PascalCase module/realm spellings.
- [x] Public root aliases expose natural type names without new nominal types,
  ownership handles, generic specializations or layout changes.
- [x] Function groups avoid collisions with root types; vector math groups do
  not shadow Vector2/3/4 components. Span remains a non-generic range token.
- [x] Case-sensitive std import validation on Windows as well as case-sensitive
  filesystems; arbitrary user filenames remain allowed.
- [x] Maintained std/CLI/tool/script source paths, manifests and CMake inputs
  migrated; case-only renames recorded correctly in Git.
- [x] Compiler-owned type checks, mangling, SDK logical unit identity and
  synthetic async/application references use the new Wio names.
- [x] Forwarding type aliases retain contextual/argument constructor inference;
  transformed, constrained or defaulted aliases keep their explicit path.
- [x] Regenerated EN/TR API data covers 60 modules and 3965 declarations;
  historical release/benchmark evidence is unchanged.
- [x] Web examples and VSCode language/snippet data migrated, not version-only.
- [x] Wio version tool applied and verified 76 core/SDK/web/VSCode version files.
- [x] VM executable warm packaging verifies cohort content rather than treating
  newly written private bytecode/producer timestamps as changes. Runner and
  manifest policy still invalidate the image; changed bytecode, dependency
  hashes and missing deployed libraries still trigger safe repackaging.

## Verification receipts (not a full-suite claim)

- [x] Migration unit tests: 23 passed; native C++ std/binding spelling, invalid
  encoding bytes, interpolation and Python f-string content protected.
- [x] Std reference inventory: 14 tests passed; paired link validation passed.
- [x] All 98 complete documentation examples pass the real frontend; complete
  application examples are checked in executable context, not library context.
- [x] Initial std impact run: 76/84 passed. Eight failures isolated alias
  constructor inference, preserved and fixed rather than removed from selection.
- [x] Those eight tests plus canonical native/full-VM/pruned-VM parity, import
  spelling and migration units: 11/11 passed. Serialized full/pruned bytecode and
  native/VM stdout/stderr matched.
- [x] Web: 35 examples and Pulse project frontend checks passed.
- [x] VSCode: 33 passed, 9 environment-dependent tests skipped (not 42 passed).
- [x] New wildcard/reimport/dependency-isolation/alias-collision checks qualified
  with the real frontend; a facade alias cannot merge into a user realm.
- [x] Three-platform Std qualification: 90/90 each on Windows, Ubuntu and macOS
  in [run 49087124394](https://github.com/tynes0/wio/actions/runs/49087124394),
  at compiler/std commit `c64205da965b653773da60b3c6ff8c55b43d729c`.
- [x] Sanitizers passed in that same baseline run.
- [x] Broad Windows and Ubuntu freeze initially passed 387/392 each. Five stale fixtures failed:
  implicit Async/Time mock-import filtering, case-sensitive alias collision,
  the renamed CLI migration module, and mutable opaque narrowing across calls.
  Corrected fixture rerun: 5/5 locally. The opaque fixture now snapshots its
  checked value; the conservative call invalidation rule is not weakened.
  The adjacent manifest-parser fixture also uses its renamed CLI imports.
- [x] Isolated installed toolchain: project generation/check and VM/native
  canonical Std execution agree; installed Wio version manager succeeds.
  Initial ZIP/staging/install verification: 4332 exact file hashes matched.
- [x] Website local/CI checks pass: 53 tests, 225 crawlable pages. Final editor
  checks pass on Windows/Linux; nine optional local integration skips retained.
- [x] Guarded fixture continuation at `adcd9755ddb8f29358e95b9fa2c0104ccc67d37d`
  in [run 49091253359](https://github.com/tynes0/wio/actions/runs/49091253359):
  corrected/adjacent contracts 14/14, core release matrix 57/57, ownership and
  hosting 18/18, application 15/15, lowered C++ 12/12, native discovery 2/2 and
  native/VM differential parity 26/26, on both Windows and Ubuntu.
  The final artifact group was 19/21: two cases exposed warm executable reuse
  and stale stdout/exit-code assertions. These failures are not a green-suite
  claim; the CLI fix and strengthened artifact checks are qualified separately.
- [ ] Affected VM/CLI artifact matrix qualified after the warm-packaging fix.
- [x] Final native CLI, installed package/toolchain, SDK and VM acceptance.
- [ ] Immutable publication assets, checksums, scans and download verification.
- [ ] PR merged into main; public tag/release and companion alignment verified.

## Compatibility

The fixture-only CI continuation enforces an explicit changed-path allowlist
against `c64205da965b653773da60b3c6ff8c55b43d729c`. It rechecks corrected cases
and runs previously unexecuted release matrices, rather than claiming the failed
baseline run was green or silently repeating unchanged tests. Product source
changes are rejected by this continuation and require separate impact-qualified
validation instead. The subsequent CLI packaging change is not covered by the
fixture-only continuation: its VM/CLI artifact matrix runs separately. Its
regressions check unchanged image hash and write time, changed bytecode without
forced rebuild, repaired dependency hashes, failure preservation and the CLI's
usage-error exit code 2 with diagnostics on stderr.

The physical `std/` directory and C++ names (`std::vector`, native header paths,
`wio::runtime::std_*`) do not change. Lowercase Wio standard imports are retired.
Rebuild dependent Wio modules/adapters for the changed logical names. Runtime
ABI and descriptor layout versions are not bumped by a source naming change.
