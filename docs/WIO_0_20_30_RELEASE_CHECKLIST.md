# Wio 0.20.30 closure

Status: implementation and scoped qualification in progress. This document is
not a publication announcement or a claim of a full-suite pass.

## Actual product changes

- KI-036: preserve both declared-place and payload identity when verifying a
  borrowed nullable opaque native result; retain strict alias/expiry checks.
- KI-037: preserve Console UTF-8/newline bytes under Windows redirection without
  changing the host CRT descriptor mode; preserve earlier buffered host stdio.
- Track Console private headers in backend runtime dependencies so incremental
  builds cannot silently reuse an old archive after writer changes.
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

- [ ] Scoped local and three-platform compiler/runtime gates.
- [ ] Installed Windows package acceptance and WioWindow native/VM recheck.
- [ ] Version-tool validation of core/SDK/VSCode/web; companion package/build.
- [ ] Fresh protected Defender scan of final artifacts, archive hashes and
      relocated/installed paths; no exclusion, quarantine restore or AV disable.
- [ ] Main PR/merge, source tag, assets and companion publication/deployment.
- [ ] Retain main plus the five latest release branches after checking unique
      work/worktrees; preserve tags, stashes and manual build files.

The withheld 0.20.23 binary is not a cleanup target or a cleared artifact. Its
separate vendor-review status is not resolved by a clean successor build.
