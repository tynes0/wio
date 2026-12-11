# Wio 0.20.30 closure

Status: implementation and scoped product qualification complete; final
distribution/security/publication gates are recorded below. This pre-publication
snapshot is not a publication announcement or a claim of a full-suite pass.

## Actual product changes

- KI-036: preserve both declared-place and payload identity when verifying a
  borrowed nullable opaque native result; retain strict alias/expiry checks.
- KI-037: preserve Console UTF-8/newline bytes under Windows redirection without
  changing the host CRT descriptor mode; preserve earlier buffered host stdio.
- Track Console private headers in backend runtime dependencies so incremental
  builds cannot silently reuse an old archive after writer changes.
- Visual installer ZIP input uses a unique, finally-cleaned extraction stage,
  not a recursively replaced `.build/package` directory. Windows PowerShell
  module-path differences do not select an incompatible archive module.
- Atomically replacing an existing installer passes a real null backup name
  to .NET on Windows PowerShell 5.1; failure preserves the last-good output.
- KI-038/039/040: prefix Result call parsing, temporary Result ownership release,
  and safe Windows native command quoting, found during WioWindow acceptance.
- KI-005: align the freeze snapshot with accepted pending v1 decisions, without
  advertising Result-first/attribute/explicit-deref/loop migrations as shipped.

## Qualification boundaries

- Routine Wio development runs VM; native Wio builds are final differential and
  installed-toolchain acceptance, not the default development loop.
- The manually dispatched closure workflow selects 20 nearby CTests on Windows,
  Linux and macOS. It is not the full compiler suite. Source-equivalent earlier
  0.20.x gates retain their own revisions/platforms, not new pass labels.
- Original free-native-borrow, forged-wire and expired-root assertions stay in
  place. New console tests compare stdout/stderr bytes, not normalized text.
- Installed acceptance must exercise console, library and native GUI inputs on
  both backends; check/build/run/test/package and standalone library checks.
- WioWindow real desktop acceptance is Windows MinGW only. Portable mocks are
  not Linux/macOS desktop qualification; physical hotplug/DPI/fullscreen remain
  separate external-library hardware gates, not invented compiler test passes.
- The accepted macOS native-cache bypass remains a bypass, not cache parity.
- Heavy native/VM/build optimization, SDK-wide hardening, language/std migration
  and IDE work retain their accepted release families. No JIT or source-package
  implementation is implied by this closure.

## Publication gates

- [x] Scoped local and three-platform compiler/runtime gates: 20/20 local and
      20/20 each on Windows/Linux/macOS, source 52445f13, run 48786261230.
- [x] Installed Windows package: 60 independent std imports and their union,
      external project build/run/test/package and native interop. Isolated
      installed native/VM exact stdout/stderr and OpenGL/static-library rechecks
      pass; physical input/DPI/hotplug and non-Windows desktop are not claimed.
- [x] Five Windows Python installer staging cases: success, replacement,
      compiler failure, invalid ZIP and traversal. Manual files and last-good
      outputs survive; only invocation-owned stages are cleaned.
- [x] Version-tool validation of core/SDK/VSCode/web; VSCode 33 pass / 9 opt-in
      skips, web 47 pass / 223 crawlable pages. No new editor feature claimed.
- [ ] Fresh protected Defender scan of final artifacts, archive hashes and
      relocated/installed paths; no exclusion, quarantine restore or AV disable.
- [ ] Main PR/merge, source tag, assets and companion publication/deployment.
- [ ] Retain main plus the five latest release branches after checking unique
      work/worktrees; preserve tags, stashes and manual build files.

The withheld 0.20.23 binary is not a cleanup target or a cleared artifact. Its
separate vendor-review status is not resolved by a clean successor build.

The compiler/runtime qualification source is `52445f134cddc1ed104bb1107dc2b87913dd0fe2`.
Later closure changes are limited to installer orchestration, its tests/CTest
registration and documentation. They do not change the qualified compiler,
runtime or SDK implementation. Final publication receipts belong to the
[release record](https://github.com/tynes0/wio/releases/tag/v0.20.30).

Cleanup receipt: all 4,315 files (720,485,919 bytes) of this invocation's legacy
`.build/package/wio-0.20.30-windows-x64-release` extraction matched the retained
ZIP by SHA-256 before removal. No tracked, extra or reparse-point files were
present; the ZIP, final package, manual build files and old worktrees remain.
