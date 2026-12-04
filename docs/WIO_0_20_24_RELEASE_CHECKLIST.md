# 0.20.24 combined release qualification

Status: development candidate, not a published or security-cleared package.

## Product changes

- Includes the unreleased 0.20.23 KI-033 bound-method and KI-034 Task fixes.
- KI-011: full native shared producers defer Wio global initialization until
  the updated SDK/VM loader acquires an additive module-globals sidecar.
- Completed cells are visible to initialization callbacks, shared by loader
  leases, rolled back on failure and destroyed in reverse order before unload.
- Native-library initialization runs outside the process-wide loader cache
  mutex. Discarding a concurrent duplicate lease does not shut down the winner.
- Native executables/static archives keep their prior startup behavior.
  Raw hosts must negotiate the sidecar; foreign C++ dependency globals are not
  transformed. This is not a claim of complete SDK parity.

## Development evidence (Windows, 2026-12-05)

- Original callback-global reproducer: native O0/O2, full/pruned VM producers
  passed. Removed the old KI-011 full-producer skip from the actual test.
- Declaration-order globals, container aliases (KI-013) and nullable opaque
  payload identities (KI-015): native O0/O2, full/pruned VM producers passed.
  Opaque callback payloads still reject WVM1225 in VM, deliberately not positive
  native/VM parity.
- Actual OS/classic/canonical SDK fixture: metadata-only loading, two host
  handles, threaded initialization/teardown and initialization rollback passed.
- Runtime unit: constant/trivial cell storage, concurrent loader publication,
  recursive acquisition rejection, rollback and exactly-once leases passed.
- Focused existing consumers: 12/13 passed, including native POD layout/array
  differential cases (KI-014), SDK/application/reflection and discovery.
- The failed consumer is the preserved installed SDK artifact reproducer:
  Windows MinGW Makefiles cannot resolve the relocated Unicode package path's
  EmbedWioVmModule.cmake dependency (KI-017). It is not counted as a pass or
  silently changed to an ASCII path. KI-017 remains assigned to 0.20.27.
- Bilingual reference checks: 98 paired pages/examples and 14 inventory tests
  passed. These are documentation checks, not a full compiler suite.

Earlier 0.20.23 callable/task evidence is reusable only for unchanged source
and the recorded platform/toolchain scope; it is not fresh 0.20.24 packaging
acceptance. The consolidated lifecycle workflow covers Windows, Linux and Intel
macOS and retains failures/evidence separately.

## Publication gates still required

- Fresh 0.20.24 compiler/runner build and scoped lifecycle CI.
- Final installed ZIP/installer checks outside the source checkout, including
  the new SDK header, updated loaders and carried callable/task fixes.
- Security qualification of the new binaries. The withheld 0.20.23 executable
  must not be restored or redistributed. Its vendor review is not a confirmed
  false positive (KI-035).
- Main/PR/tag, package checksums, VSIX and web alignment, followed by branch
  retention audit. The public core sequence is 0.20.22 -> 0.20.24.
