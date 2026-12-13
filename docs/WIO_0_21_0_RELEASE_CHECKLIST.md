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

## Verification receipts (not a full-suite claim)

- [x] Migration unit tests: 22 passed; native C++ std/binding spelling, invalid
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
- [ ] Broad release/freeze and platform CI qualified at a recorded commit.
- [ ] Final native CLI, installed package/toolchain, SDK and VM acceptance.
- [ ] Immutable publication assets, checksums, scans and download verification.
- [ ] PR merged into main; public tag/release and companion alignment verified.

## Compatibility

The physical `std/` directory and C++ names (`std::vector`, native header paths,
`wio::runtime::std_*`) do not change. Lowercase Wio standard imports are retired.
Rebuild dependent Wio modules/adapters for the changed logical names. Runtime
ABI and descriptor layout versions are not bumped by a source naming change.
