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
- Reuse successful toolchain query results within one observation only. The
  independent post-build snapshot still queries the toolchain afresh; failed
  queries are not memoized.
- Compare initial file observations against the independently captured
  post-build observations instead of reading and hashing the same inputs a
  third time. Unshared inputs still receive a direct read, and content or
  resolved-path changes still reject reuse. A snapshot cannot validate itself.

The macOS native artifact cache retains its documented safe bypass. Source
reuse does not imply that macOS native compilation can be skipped.

## Local measurements on 2026 11 28

Windows Release compiler, MinGW C++ toolchain, repository Pacman starter with
raylib and `-O2`. Direct Pacman timing invokes the compiler with the native
bridge, bytecode sidecar, dependency reports and a private cohort; it excludes
the CLI launcher and game startup. The end-to-end series instead measures
`wio project run --backend vm -- --check`, including the CLI, executable
packaging and scene check. Neither path opens a graphical window.

| Case | Local measurement |
| --- | --- |
| Pure VM compilation of a small arithmetic program | 42, 44 and 53 ms wall time |
| Pacman warm compiler time before batching input guards | 9.446 s, one sample |
| Pacman warm wall median after batching input guards | 5.208 s, three samples |
| Pacman direct warm wall time after sharing fresh observations | 3.425, 3.631 and 3.652 s |
| Pacman direct warm wall median after sharing fresh observations | 3.631 s |
| Pacman end-to-end warm wall time | 4.095, 4.446 and 4.250 s |
| Pacman end-to-end warm wall median | 4.250 s |
| Final file comparison and artifact hashing in latest direct samples | 9.8–10.4 ms total per build |

These are small diagnostic samples, not controlled cross-language benchmarks
or universal latency guarantees. Every emitted cohort passed the scene check.
The latest Pacman samples recorded zero C++ generation, object compilation and
link invocations, but still performed two preprocessing passes and 24 toolchain
queries per build, down from 28 queries. Source and artifact cache status were
both `hit`. The Pacman snapshot contains about 113.5 MiB across 368 inputs;
sharing fresh observations avoids one additional full content-read/hash pass
over the already revalidated inputs, without relying on timestamps alone.

The remaining warm time is dominated by native dependency preparation and
revalidation, not the Wio lexer/parser/analyzer/WIR pipeline. A cache hit still
taking several seconds does not close the fast warm-build acceptance gate.

## Local validation

All eight affected Windows CTest gates passed: native adapter cache, native
dependency observations, bytecode-first builds, native requirements, cache
unit tests, snapshot unit tests, requirements unit tests and SDK version
contract. This is scoped validation, not a full suite or cross-platform release
qualification. The cache integration group includes VM helper insertion with
native `any` and coroutine values, corrupt cached source recovery, input/output
alias protection, explicit rebuild and fresh private-cohort execution.
Snapshot tests also cover independent toolchain queries, retrying failed
queries, shared-content change detection, same-content symlink retargeting
when supported, unshared-input fallback and rejecting self-revalidation.

## Remaining acceptance work

Reduce repeated native preparation without dropping content verification,
negative include/library lookup invalidation, toolchain/environment changes,
concurrent input-change checks or output/input alias protection. Extend the
direct and end-to-end timings with more samples under controlled load before
closing the latency gate; retain both real native-library and small
header-backed acceptance cases.

The [SHA-256 implementation](../runtime/src/std_hash.cpp) still copies each
entire input into a padded vector. A bounded followup can remove that temporary
full-input allocation while preserving every digest and all cache validity
checks. Toolchain content hashing and preprocessing remain separate costs to
measure, rather than reasons to trust old dependency metadata blindly.

Qualify the affected cache, requirements, dependency and bytecode-first gates
on supported platforms before publishing `0.20.6`. Shared/static host-wrapper
separation remains a distinct subsequent build-path slice, as recorded in the
[release plan](WIO_V1_RELEASE_PLAN.md#native-vm-warm-build-followup).
