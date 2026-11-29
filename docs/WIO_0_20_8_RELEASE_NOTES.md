# Wio 0.20.8 native and VM behavior fixes

This patch fixes three native/VM behavior mismatches found while running the
Pacman project. It is a correctness release, not the heavy non-JIT VM
optimization pass and not a claim of universal backend parity.

## Fixes

- The synthesized application entry now samples the existing monotonic
  nanosecond clock, retains the previous frame timestamp and passes elapsed
  seconds to Update. It no longer calls Update with a hardcoded zero delta.
  The first frame may legitimately have a zero delta at clock resolution.
- Owned component loads now snapshot value storage. Nested component/container
  values copy independently, while object fields retain their handle identity.
  Borrowed component loads and intentional ref/view mutation paths still alias.
- VM f32 constants and unary/binary arithmetic round at the f32 boundary,
  rather than retaining double precision until a later conversion. Later
  promotion therefore observes the same rounded value as native code.

The minimal copy case keeps the source x at 13.5 after modifying its copy to
14.0. The existing Pacman movement logic now advances x to 13.7 for speed 5
and delta 0.04, and to 18.5 in both its 500-frame and 25-frame one-second
traces, matching native output without changing the user's game code.

## Rebuild existing applications

```sh
wio project run --backend vm --rebuild
```

Recompile and repackage existing VM applications: previously emitted entry
bytecode still contains Update(0.0), which a runner update cannot rewrite.
Module ABI descriptor 11 and bytecode format 1.1 remain unchanged. Existing
bytecode is readable, and the component/f32 runtime fixes apply when it is
executed by the updated VM.

## Parity contract and remaining limits

Native and VM implement the same Wio semantics. Identical controlled program
inputs must produce identical observable output and state; performance does
not excuse behavioral differences. Differential tests fix or replay time,
randomness, I/O and scheduling inputs. They do not hide numeric differences
behind a backend-specific tolerance.

The new movement fixture compares full double bit patterns, checks f32
operations against a native float reference, and covers large/small finite and
signed operands. Component tests cover local/nested copies, ref/view behavior,
object identity, arrays and native POD fields. Application tests require real
time progression and normal five-frame close behavior.

Existing hand-written object/dictionary bytecode fixtures are updated to the
current owned-result and cleanup metadata required by the verifier. Verification
is not weakened. Full SDK kit parity, other known gaps, custom-native library
cache work and heavy optimization remain separate. KI-016/KI-017 retain their
documented Windows workarounds. This patch does not claim a new FPS benchmark.

## Release qualification

The selected scope is the three new differential gates and affected VM value,
ownership, POD, coroutine, application, compiler metadata, CLI and SDK-version
regressions. This is not a full-suite claim.

- Product revision `8e6a68a1b822b5970d247e908147e3a655130802` passes
  **21/21 selected CTest gates on each of Windows, Linux and macOS (63/63)**.
  [Scoped CI run](https://github.com/tynes0/wio/actions/runs/46222308647).
  Subsequent release-evidence changes are documentation only.
- The same 21 gates pass locally with the Release MinGW build. Three existing
  delta-context, schedule and attribute/fixed-stage application fixtures also
  produce matching native/VM success markers on Windows.
- A standard-adapter VM application runs without generating project C++.
  Existing headless Pacman movement bytecode, with its existing producer DLL,
  gives native-equivalent fixed-input traces on the updated VM runner.
- VS Code 0.20.8 packaging passes 21 source/manifest checks and 33 Node tests;
  nine optional integrations are skipped. The web catalog passes 27 tests and
  covers 66 documentation entries. Companion changes only align release data.

The Windows distribution is additionally checked using its own bundled native
toolchain, runtime, std and SDK, including all three new differential fixtures.
Archive integrity and release asset checksums are verified before publication.
