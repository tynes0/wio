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
