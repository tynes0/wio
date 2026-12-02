# Wio VM warm build status

The `0.20.6` patch removes unnecessary adapter generation and false native cache
misses after Wio-only edits; `0.20.9` extends reuse to custom-native libraries.
`0.20.10` reduces dependency-observation memory and redundant GNU driver queries.
`0.20.17` removes foreign-format library candidate probes for classified GNU
ELF and PE linkers; unknown toolchains retain the conservative search union.
These changes do not complete the fast-build performance pass. The native bridge
still spends seconds validating dependencies even when no C++ compilation or
linking is necessary.

## Build paths

Pure Wio code compiles directly through the frontend, Typed WIR, Lowered WIR
and bytecode emitter. It does not require generated C++ or a C++ compiler.

A VM application using C++ headers or libraries also needs a native adapter.
The first build, or a change to its native contract or dependencies, can require
C++ generation, object compilation and linking. A warm Wio-only edit should
reuse that adapter while emitting fresh bytecode. Preprocessing and toolchain
queries are dependency checks, not object compilation; they still add latency.

## 0.20.10 bounded preparation pass

- File fingerprints and native-artifact verification use streaming SHA-256 with
  a 64 KiB read buffer instead of allocating each complete input. The public std
  hash API and digest values are unchanged; incremental state is internal.
- Binary library classification reads only its eight-byte prefix, after the
  existing full-content fingerprint. Text linker scripts retain bounded parsing.
- Classified GNU plans provide the actual `cc1plus`, assembler and `collect2`
  executable paths, avoiding duplicate `-print-prog-name` subprocesses. Every
  executable is still content-hashed in each fresh observation. Missing or
  unrecognized plan entries keep explicit-query fallback; Clang/macOS policy is
  unchanged. This is not timestamp-only validation or a persistent probe cache.
- Preprocessing, independent post-build observations, library search candidates,
  environment checks and corruption rejection remain active.

### Controlled Windows before/after measurement

Seven warm samples per case, one excluded cold prime, Release compiler. Both
compilers use the identical frozen 0.20.9 distribution prefix/toolchain/runtime;
only the compiler executable changes. The candidate contains the 0.20.10 code
before its version-label rebuild. The header case changes only Wio code between
samples; Pacman is an unchanged-source warm invocation followed by its headless
scene check. These are direct compiler-path measurements, not project-CLI totals
or game runtime/FPS measurements.

| Case | 0.20.9 median | Candidate median | Time reduction | Compiler peak RSS median before → after |
| --- | ---: | ---: | ---: | ---: |
| Small native header | 3.840 s | 3.576 s | 6.9% | 57.68 → 26.14 MiB (-54.7%) |
| Pacman native bridge | 4.314 s | 3.941 s | 8.6% | 68.08 → 49.39 MiB (-27.5%) |

Warm work counts in both cases: C++ generation/object compilation/linking remain
**0/0/0**, preprocessing remains **2**, toolchain queries fall **24 → 18**. All
fourteen warm samples are classified cache hits. Standard deviations are
0.051 → 0.069 s (header) and 0.059 → 0.080 s (Pacman). Peak RSS excludes child
compiler/linker processes; this is a local observation, not a platform-wide SLA.
The isolated 8 MiB dependency/artifact test observes a largest heap allocation
of 11,191 bytes, with the separate fixed read buffer on the stack.

Reproduce with `python tools/wio-bench/native_warm_build.py --help`; use
`--case header` for the portable fixture. Pacman's maintained link configuration
is Windows-only. The harness retains raw samples only at the requested ignored
output path and cleans its own temporary build cohorts. Several-second warm
latency remains open for the later compile-time optimization pass.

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
- Hash complete SHA-256 blocks directly with a fixed 128-byte padding tail,
  rather than allocating and copying an input-sized padded vector. Digests
  and the public hash API are unchanged.

The macOS native artifact cache retains its documented safe bypass. Source
reuse does not imply that macOS native compilation can be skipped.

## Local measurements

Windows Release compiler, MinGW C++ toolchain, repository Pacman starter with
raylib and `-O2`. Initial measurements were taken on 2026-11-28; the final
0.20.6 series below was taken on 2026-11-29. Direct Pacman timing invokes the
compiler with the native
bridge, bytecode sidecar, dependency reports and a private cohort; it excludes
the CLI launcher and game startup. The end-to-end series instead measures
`wio project run --backend vm -- --check`, including the CLI, executable
packaging and scene check. Neither path opens a graphical window.

| Case | Local measurement |
| --- | --- |
| Pure VM compilation of a small arithmetic program | 42, 44 and 53 ms wall time |
| Pacman warm compiler time before batching input guards | 9.446 s, one sample |
| Pacman warm wall median after batching input guards | 5.208 s, three samples |
| Pacman direct warm wall median after sharing fresh observations | 3.631 s, three samples |
| Final Pacman direct warm wall time | 3.054, 3.176 and 3.218 s |
| Final Pacman direct warm wall median | 3.176 s |
| Final Pacman end-to-end warm wall time | 3.958, 3.941 and 3.970 s |
| Final Pacman end-to-end warm wall median | 3.958 s |
| Final file comparison and artifact hashing | 9.1–9.6 ms total per build |
| 8 MiB SHA-256 largest measured heap allocation before/after | 16,777,216 / 32 bytes |
| 8 MiB SHA-256 diagnostic median before/after | 32.982 / 30.969 ms, seven samples each |

These are small diagnostic samples, not controlled cross-language benchmarks
or universal latency guarantees. Every emitted cohort passed the scene check.
The latest Pacman samples recorded zero C++ generation, object compilation and
link invocations, but still performed two preprocessing passes and 24 toolchain
queries per build, down from 28 queries. Source and artifact cache status were
both `hit`. The Pacman snapshot contains about 113.5 MiB across 368 inputs;
sharing fresh observations avoids one additional full content-read/hash pass
over the already revalidated inputs, without relying on timestamps alone.
The SHA-256 allocation measurement excludes the caller's existing input and
does not represent process peak RAM; the implementation also uses fixed-size
stack storage for padding, state and round words.

The remaining warm time is dominated by native dependency preparation and
revalidation, not the Wio lexer/parser/analyzer/WIR pipeline. A cache hit still
taking several seconds does not close the fast warm-build acceptance gate.

## Local validation

All nine affected Windows CTest gates passed: native adapter cache, native
dependency observations, bytecode-first builds, native requirements, cache
unit tests, snapshot unit tests, requirements unit tests and SDK version
contract, plus bounded SHA-256 workspace. The existing Wio std hash/random/time
test also passed. This is scoped validation, not a full suite. Cross-platform
and packaged-release evidence is recorded in the
[release qualification](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_6_RELEASE_NOTES.md#release-qualification).
The cache integration group includes VM helper insertion with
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

The padding copy is removed, but file observation still reads full inputs into
memory. Toolchain content hashing and preprocessing remain separate costs to
measure, rather than reasons to trust old dependency metadata blindly.

Version 0.20.7 extends standard-producer reuse to
shared/static libraries. It skips project adapter C++ generation/compilation,
while retaining necessary bytecode embedding-wrapper and C++ host builds.
Unchanged bytecode preserves the wrapper's incremental build. Custom-native
library builds now extend the adapter cache/private-cohort path to shared and
static outputs. The CMake project retains hash-addressed matched inputs before
the CLI removes the request cohort, so unchanged wrappers remain incremental.
Necessary embedding-wrapper and host compilation remains distinct from adapter
cache work; see [library build selection](WIO_VM_ARTIFACTS.md#project-cli-sharedstatic-modules-and-hosts).

## 0.20.9 publication checkpoint

Published on 2026-11-30 from main `cdfba4b`, whose tree is identical to the tested
candidate `df8446f`. See [release assets and qualification](https://github.com/tynes0/wio/releases/tag/v0.20.9).
This closes custom-native shared/static adapter reuse and retained private inputs,
not the remaining several-second warm dependency-preparation cost.

The explicit-source local fixture records actual adapter work separately:

| Build | Adapter C++ generation | Object compilations | Links |
| --- | ---: | ---: | ---: |
| Cold | 1 | 2 | 1 |
| Unchanged | 0 | 0 | 0 |
| Wio body edit | 0 | 0 | 0 |
| Native header edit | 0 | 2 | 1 |
| Native source edit | 0 | 2 | 1 |

Header/source edits can reuse generated adapter source but must rebuild native
objects. Fresh dependency preprocessing/queries still occur on a hit. Wrapper
compile counts are independently asserted as 1/0/1 for cold/unchanged/Wio edits;
they are not included in the adapter table. No runtime speedup is claimed.

| Qualification | Commit scope | Result |
| --- | --- | --- |
| [Windows CI](https://github.com/tynes0/wio/actions/runs/46333344412) | `df8446f` | Five library/build gates pass, 304.47 s |
| [Ubuntu CI](https://github.com/tynes0/wio/actions/runs/46333226945) | `df8446f` | Five library/build gates pass, 189.30 s |
| [macOS CI](https://github.com/tynes0/wio/actions/runs/46332156904/job/141564240845) | Cache/CMake implementation `59a73ab`, before the small CLI prefix guard and fixture follow-ups | Five library/build gates pass, 251.86 s; safe cache bypass |
| Local GNU Windows | Final `df8446f` implementation | Five scoped gates pass, 392.53 s; includes SDK version, std library, custom-native library, frozen inputs and executable selection |
| Packaged Windows CLI/runtime | Exact published binaries/prefix | Static cold/warm/Wio/native edit, preservation, package relocation pass, 54.36 s |
| [Reference CI](https://github.com/tynes0/wio/actions/runs/46332160139) | Reference/metadata in `59a73ab` | Windows/Ubuntu, 14 inventory tests plus paired pages/links and regeneration |

The custom-native gate includes four shared/static host/bare scenarios and eight
fast input-safety tests. The initial Ubuntu attempt inherited setup-python's
`LD_LIBRARY_PATH` and correctly selected production bypass; fixture-only loader
cleanup establishes the classified cache baseline. Production validation was not
relaxed. A cancelled initial Windows job is not counted as passing evidence.
No full suite was run for this bounded patch. KI-017's GNU Windows Unicode wrapper
limitation remains open; the CI project-library path uses the configured platform
toolchain, not a claim that local MinGW Unicode support was fixed.

ZIP key-file hashes match the tested package. GitHub's SHA-256 digests and sizes
match all five uploaded assets, including the checksum file. Installer generation
used a temporary short drive mapping for the existing long-source-path limitation;
the mapping was removed. Prior archives and dependency sources were preserved.

## 0.20.10 publication checkpoint

Release source/tag: main merge `1da0899`, identical source tree to tested
candidate `c86eadf`. The Intel macOS follow-up `6036a9f` changes only the runner
selection, not compiler/runtime/test sources or test selection.

| Platform or surface | Evidence | Result |
| --- | --- | --- |
| Windows | [Scoped job](https://github.com/tynes0/wio/actions/runs/46500181062/job/142135763240), `c86eadf` | 14/14 gates, 671.20 s |
| Ubuntu | [Scoped job](https://github.com/tynes0/wio/actions/runs/46500181062/job/142135763608), `c86eadf` | 14/14 gates, 489.92 s |
| macOS Intel | [Scoped job](https://github.com/tynes0/wio/actions/runs/46503149705/job/142146264786), `6036a9f` | 14/14 gates, 495.05 s |
| Reference | [Paired inventory/link/regeneration checks](https://github.com/tynes0/wio/actions/runs/46500910220), `c86eadf` | Windows and Ubuntu pass |
| Local MinGW final compiler | Ten hash/dependency/ABI/native–VM parity gates | 10/10, 102.00 s |
| Actual Windows package | Installed compiler/runtime static native-cache and relocation scenario | Pass, 60.924 s |

The original macOS ARM64 job never acquired a hosted runner and was cancelled
because of GitHub capacity constraints. That cancellation is not counted as
passing, and the original multi-platform run is not described as wholly green.
The successful Intel follow-up preserves the accepted macOS safe-cache bypass.
No full suite was run for this bounded patch.

The packaged scenario verifies cold compilation, unchanged and Wio-body cache
hits, native header/source invalidation, retained inputs and relocation. A
separate deeply nested MinGW Makefiles path fails on both published 0.20.9 and
0.20.10; the same 0.20.10 scenario passes with a shorter build root. That known
path limitation remains open under [KI-017](WIO_KNOWN_ISSUES.md#ki-017--vm-library-cmake-output-paths-with-mingw-on-windows-open)
and is not hidden by reporting the shorter-path pass alone.

## 0.20.17 classified library-search preparation

The dependency snapshot now classifies the freshly queried GNU linker's
`OUTPUT_FORMAT`, rather than assuming that the host OS identifies its target.
Ordinary `-l` candidates per library/search directory decrease from eleven to
two for GNU ELF and eight for GNU x86 PE. The policy follows
[GNU ELF library lookup](https://sourceware.org/binutils/docs/ld/Options.html)
and [GNU PE import-library lookup](https://sourceware.org/binutils/docs-2.39/ld/WIN32.html).
Unknown, mixed or malformed formats and Clang retain the prior conservative
union. Exact `-l:filename` requests and explicitly named files are never removed
by this format filter; custom PE DLL prefixes remain observed.

Every applicable missing candidate and existing file is still freshly observed.
Content fingerprints, driver/linker/environment observations, preprocessing,
input protection and independent post-build verification remain enabled. There
is no persistent timestamp-only dependency cache. A foreign-format file no
longer causes a false invalidation, but a real higher-priority library or changed
library content still invalidates reuse. `librarySearch.policy` and
`librarySearch.candidateChecks` are additive schema-1 report fields; the count
describes the reported snapshot, not all snapshots combined.

### Controlled Windows measurement, 2026-12-02

Both compilers use the same frozen 0.20.16 package root, GNU toolchain, runtime
and VM runner. The baseline is the published 0.20.16 compiler; the candidate is
the 0.20.17 implementation before its metadata bump. Two rounds each contain
seven measured warm samples per case, with cold priming excluded. Every emitted
cohort is executed successfully. No concurrent compiler build ran during timing.
Raw reports remain in ignored build output, not checked-in benchmark evidence.

| Warm case | Baseline median / sample SD | Candidate median / sample SD | Median change | Compiler peak RSS, before → after |
| --- | ---: | ---: | ---: | ---: |
| Header, Wio-body edit | 2.448 / 0.116 s | 2.449 / 0.052 s | +0.03% | 25.51 → 25.65 MiB |
| Headless Pacman, unchanged native contract | 2.879 / 0.221 s | 2.794 / 0.120 s | −2.92% | 47.79 → 47.76 MiB |

These are medians of fourteen warm samples per compiler/case, not best cases.
The two separate rounds vary: header medians move 2.433→2.483 s and
2.475→2.385 s; Pacman moves 2.801→2.774 s and 3.121→2.821 s. Therefore the
header result is effectively unchanged and Pacman's modest improvement is not
a universal latency guarantee. Compiler-process RSS excludes child tools;
neither case demonstrates a meaningful memory reduction.

All 56 measured warm builds remain cache hits with zero adapter C++ generation,
object compilations and links. Two preprocessing invocations and eighteen
toolchain queries remain. The candidate records 1,144 header or 1,632 Pacman
library-candidate checks per reported snapshot. On Windows the ordinary search
set is 27.3% smaller; GNU ELF's policy set is 81.8% smaller, but no Linux timing
speedup is inferred from Windows measurements.

The several-second warm latency gate remains open. macOS retains its accepted
safe cache bypass; classification unit tests are not macOS cache-parity evidence.
This patch does not claim runtime speedups, full-suite qualification or completion
of the heavy 0.26.x compile-time optimization pass.
