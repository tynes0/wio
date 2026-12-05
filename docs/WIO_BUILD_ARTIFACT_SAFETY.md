# Build and artifact safety

This is the implementation contract for the 0.20.27 build-safety pass. Release
qualification is recorded separately; an implemented boundary is not a full-suite
or all-platform acceptance claim.

## Process and lock ownership

Synchronous CLI/build children use Windows jobs or POSIX process groups. Ctrl+C
requests cooperative shutdown, then bounds termination of the owned tree. The
waiting thread unwinds ordinary cleanup; signal handlers do not perform filesystem
work. CLI cancellation returns 130. Ordinary successful `process::Run` handoff is
not cancellation: detached applications may continue after their launcher exits.
Internal compiler commands additionally own leftover descendants on completion.

Native outputs, VM wrapper configure/build/install and package publication have
OS-owned leases. Waiting is cancellable. Small lock files intentionally remain;
removing the lock pathname while another process waits would create two identities.
Kernel ownership, not a stale timestamp or a deleted filename, releases the lease.

## Publication boundaries

- Native compiler/linker outputs are staged and replaced from the destination
  filesystem. Failed compilation and cancellation do not replace the old image.
- VM project modules/hosts link privately. Only a completed build publishes images
  and their immutable native bundles. Configure discards an unrecorded private
  image left by an interrupted linker; installation checks the published record,
  private image hashes and native manifest before copying anything.
- `wio package --clean` prepares a separate owned transaction instead of deleting
  the last package at startup. Replacement requires a package ownership marker;
  controlled promotion failures roll back. Failed rollback preserves recovery
  material rather than recursively deleting it. The source build's configured
  distribution directory is not changed to the temporary install prefix.
- The visual installer uses a private source junction and separate output stage,
  then replaces the final installer. No manually managed global drive mapping is
  required. Source packages and dependency trees are not moved or deleted.

Each published image is an atomic file replacement. Multiple image paths are not
one power-loss-atomic filesystem transaction. Artifact records reject incomplete
or mismatched generations; rebuild before using an unqualified generation.
SIGKILL, power loss and temporary files owned by external compilers are not a
promise of complete cleanup. Unknown files created by explicit compiler flags
are not blindly erased. Workspace cleanup still uses audit/plan/review/apply.

## Windows paths

Compiler/runtime OS I/O uses UTF-16 extended-length paths where needed, without
changing source identities or user-facing path spelling. Recursive removal uses
one-pass wide enumeration and does not descend into directory reparse links.

GNU Windows VM project builds use stable short ASCII directory views and private
link filenames; CMake publishes the original requested Unicode destinations.
These views are local directory junctions, not source/dependency copies. A short
ASCII temporary root is required; set `WIO_BUILD_SCRATCH` if the default temporary
directory cannot provide one. Local junction support is required. MSVC does not
acquire this GNU-specific requirement. Re-enter a generated CMake build through
its configured view (recorded in CMakeCache), or through `wio project`.

Views are retained for incremental CMake builds and recreated by the CLI when
needed. Do not remove an active view behind a running build. OS/path limits and
arbitrary path-bearing native compiler flags remain their own qualification
boundaries; this is not a claim that every third-party tool accepts every path.

## Fresh cache validity and warm preparation

Windows compiler-side file fingerprints can use the system CNG SHA-256 provider,
with the portable implementation as fallback. Both paths produce the same SHA-256
content identities. Bounded reads, independent pre/post observations, toolchain
queries, preprocessing, link resolution and artifact checks remain enabled.
There is no persistent timestamp-only dependency cache. The accepted macOS cache
bypass remains a bypass, not cache parity. Timing gains require measurements;
functional cache hits alone do not close the warm-latency gate.

### Measured Windows warm preparation

On 2026-12-05, the retained 0.20.26 compiler and the 0.20.27 compiler were
measured with the same current std, SDK, runtime archive and
`C:/mingw64/bin/g++.exe`. Both resolved input configurations were recorded.
Each case excludes one priming compile and reports seven warm samples; every
emitted cohort was executed and checked. These are build timings, not language
runtime or FPS benchmarks, and not cross-platform performance promises.

| Fixture | 0.20.26 median | 0.20.27 median | Change |
| --- | ---: | ---: | ---: |
| Header-backed native bridge, Wio body edits | 3.309 s | 2.875 s | -13.1% |
| Existing Pacman native bridge / headless check | 3.897 s | 3.501 s | -10.2% |

Sample standard deviations were 0.077/0.064 s for the header fixture and
0.132/0.079 s for Pacman (old/new). Median compiler-process peak RSS was
25.81/26.02 MB and 44.60/44.76 MB respectively: essentially flat, not a claimed
memory reduction; child-tool memory is excluded. Both versions retained zero
warm C++ generations, object compilations and links, with two preprocessing
and eighteen toolchain queries. Fresh validation has not been removed to
produce a faster timing. Raw traces/reports remain in ignored build evidence,
not in the source repository. Heavy compiler/build optimization remains planned.
