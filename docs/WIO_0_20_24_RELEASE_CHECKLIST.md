# 0.20.24 combined release qualification

Source/package qualification snapshot, 2026-12-05. Publication state is tracked
by the release itself; security scan results are not a security certification.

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

## Fresh combined qualification

Implementation `b81d1f82` passes 16/17 tests on each of Windows, Linux and Intel
macOS in [run 47432753869](https://github.com/tynes0/wio/actions/runs/47432753869).
The sole failure was a missing CI prerequisite, the native std adapter needed
by the installed-runtime component. `c9222f9e` changes only workflow setup and
builds that target. The one affected test then passes on all three platforms
in [run 47434645461](https://github.com/tynes0/wio/actions/runs/47434645461).
Together this is **17 qualified gates per platform**, not two green complete
runs or a full suite. Already-passing lifecycle gates were not rerun needlessly.

`26401ae5` changes only Windows workflow setup/recovery. Its extra Windows-only
recovery run was cancelled when the original Windows follow-up succeeded;
cancelled work is not a pass. No compiler/runtime source changed after b81d1f82.

The freshly built Windows compiler reports 0.20.24. Local scoped CTest passes
17/17 (472.53 seconds), including the SDK version unit. The separate installed
portable-package acceptance passes project new/check/native+VM, bound methods,
Task members and real full shared SDK globals/rollback, outside the checkout
with WIO_ROOT/WIO_HOME unset. Dependency manifests resolve compiler/runtime/SDK
inputs within the package. This does not close the separate KI-017 MinGW Unicode
installed-wrapper reproducer described above.

ZIP: 194,482,120 bytes; visual installer: 108,317,945 bytes. Eleven critical ZIP
entries match the tested loose package by SHA-256, including the new headers.
The visual installer compiles successfully; an interactive installation that
changes the user's environment was not performed. VSIX is 32,916 bytes.

The new compiler/staged bin and final installer/ZIP custom Defender scans
complete with no new detections, real-time protection enabled and signatures
1.463.599.0. Final archives finish scanning on 2026-12-05 at 01:28 Istanbul;
the ZIP's scan-completed event is verified, not inferred from file presence.
ZIP SHA-256: `9041843864A5FC272827F0C930E63E51831660224C15FF0ADA56C90BAF60079D`.
Installer SHA-256: `14DB884F3CEFEDBF26A78BD2B8D3A0257AC7C78950DB3946558F9F9635112975`.
This is not a security certification. The withheld 0.20.23 executable is not
restored or redistributed; its vendor review remains unfinished (KI-035).
Source PR #56 is merged. Final notes/checksums and companion publication record
these frozen binaries; the later source differences are reviewed documentation
and workflow records, not regenerated compiler/runtime code. Public core
sequence: 0.20.22 -> 0.20.24.
