# Wio VM warm build status

The `0.20.6` work removes unnecessary adapter generation and false native cache
misses after Wio-only edits. It is not yet a qualified release or a completed
fast-build performance pass. The native bridge still spends seconds validating
dependencies even when no C++ compilation or linking is necessary.

## Build paths

Pure Wio code compiles directly through the frontend, Typed WIR, Lowered WIR
and bytecode emitter. It does not require generated C++ or a C++ compiler.

A VM application using C++ headers or libraries also needs a native adapter.
The first build, or a change to its native contract or dependencies, can require
C++ generation, object compilation and linking. A warm Wio-only edit should
reuse that adapter while emitting fresh bytecode. Preprocessing and toolchain
queries are dependency checks, not object compilation; they still add latency.

## Implemented changes

- Cache adapter C++ separately from the native artifact. Its identity includes
  the normalized retained native contract, emitted source locations, native
  global initialization order, module identity, generator contents and options.
  Unrelated VM declaration IDs no longer force native source regeneration.
- Verify cached source contents before reuse. Corruption becomes a miss;
  explicit rebuild bypasses both source and artifact reuse.
- Record actual C++ generation, preprocessing, toolchain query, object compile,
  link and combined compile/link invocation counts in dependency reports.
  Logs distinguish reused outputs from newly generated outputs.
- Track library search candidates instead of unrelated directory entries.
  New higher-priority libraries and changed library contents still invalidate
  reuse; unrelated files in a `-L` directory do not.
- Check all report/cache destinations against native inputs in one batch.
  Observe each distinct input once per guard and compare current file identities
  as well as canonical paths. Hard links and symbolic links remain protected;
  identities are not reused across guards. Unavailable identities retain the
  filesystem equivalence fallback.

The macOS native artifact cache retains its documented safe bypass. Source
reuse does not imply that macOS native compilation can be skipped.

## Local measurements on 2026 11 28

Windows Release compiler, MinGW C++ toolchain, repository Pacman starter with
raylib and `-O2`. Pacman timing invokes the compiler directly with the native
bridge, bytecode sidecar, dependency reports and a private cohort. It excludes
the CLI launcher and game startup. Each emitted cohort also passed `--check`.

| Case | Local measurement |
| --- | --- |
| Pure VM compilation of a small arithmetic program | 42, 44 and 53 ms wall time |
| Pacman warm compiler time before batching input guards | 9.446 s, one sample |
| Pacman warm wall time after batching, latest three samples | 4.991, 5.208 and 5.219 s |
| Pacman warm wall median after batching | 5.208 s |
| Input protection in those latest warm samples | 223–239 ms total per build |

These are small diagnostic samples, not controlled cross-language benchmarks
or universal latency guarantees. The latest Pacman samples recorded zero C++
generation, object compilation and link invocations, but still performed two
preprocessing passes and 28 toolchain queries per build. Source and artifact
cache status were both `hit`.

The remaining warm time is dominated by native dependency preparation and
revalidation, not the Wio lexer/parser/analyzer/WIR pipeline. A cache hit at
roughly five seconds does not close the fast warm-build acceptance gate.

## Local validation

All eight affected Windows CTest gates passed: native adapter cache, native
dependency observations, bytecode-first builds, native requirements, cache
unit tests, snapshot unit tests, requirements unit tests and SDK version
contract. This is scoped validation, not a full suite or cross-platform release
qualification. The cache integration group includes VM helper insertion with
native `any` and coroutine values, corrupt cached source recovery, input/output
alias protection, explicit rebuild and fresh private-cohort execution.

## Remaining acceptance work

Reduce repeated native preparation without dropping content verification,
negative include/library lookup invalidation, toolchain/environment changes,
concurrent input-change checks or output/input alias protection. Measure both
the direct compiler path and end-to-end `wio project run`, including a real
native-library project and a small header-backed fixture.

Qualify the affected cache, requirements, dependency and bytecode-first gates
on supported platforms before publishing `0.20.6`. Shared/static host-wrapper
separation remains a distinct subsequent build-path slice, as recorded in the
[release plan](WIO_V1_RELEASE_PLAN.md#native-vm-warm-build-followup).
