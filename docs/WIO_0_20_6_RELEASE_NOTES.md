# Wio 0.20.6 native VM warm build improvements

Wio-only edits that preserve the native contract can now reuse both adapter
C++ source and the compiled native adapter on classified Windows/Linux
toolchains. VM bytecode is still freshly generated. Adding an unrelated VM
helper no longer causes a native rebuild merely by shifting internal IDs.

## Changes

- Separate SHA-256-verified source and native artifact cache records. Source
  reuse includes native source locations, initialization order, module and
  generator identity, retained native code and emission options.
- Distinguish generated and reused outputs in logs. Dependency reports expose
  `buildWork` counts for C++ generation, preprocessing, toolchain queries,
  object compilation, linking and combined compile/link commands.
- Revalidate qualified library candidates rather than unrelated directory
  entries. New higher-priority libraries and changed contents still invalidate
  reuse, including projects using `-L .`.
- Batch output/input alias checks while preserving hard-link and symlink
  protection. Share successful tool queries only within one observation;
  post-build toolchain checks remain independent.
- Reuse independently captured post-build file observations instead of making
  a redundant full content-read/hash pass. Missing observations still receive
  a direct read, and content/path changes still reject reuse.
- SHA-256 reads complete input blocks directly and uses a fixed 128-byte tail
  buffer. It no longer creates a padded full-input heap copy. Digests and the
  public hash API are unchanged.

## Use

```sh
wio project run --backend vm
wio project describe
wio project build --backend vm --rebuild
```

The report paths and `vm.nativeAdapterCache` are available from
`project describe`. A warm eligible build records both source/artifact cache
hits and zero C++ generation, native object compilation and link invocations.
Fresh preprocessing and dependency checks still cost time; a cache hit does
not mean that every native preparation step has disappeared.

## Limits and compatibility

The first native build and changed native requirements/dependencies can still
require C++ compilation. Explicit rebuild bypasses both cache records;
corruption causes regeneration. Unowned caches are not adopted or cleared.
Unknown options, volatile macros and unclassified dependency contexts retain
the conservative one-shot path.

macOS retains `apple-toolchain-cache-reuse-pending`: native adapters rebuild
through the safe fallback. Source reuse alone does not imply artifact reuse
or macOS native cache parity. Shared/static host-wrapper separation and full
SDK kit closure remain separate work.

Windows `wio package --clean` can stall while deleting a previous toolchain
copy in a deeply nested checkout. This was observed during release packaging;
use a new empty output directory, or stop that packaging process and clean only
its verified disposable version folder with Windows filesystem tools before
retrying. Source/dependency directories must not be removed. See
[KI-016](WIO_KNOWN_ISSUES.md#ki-016--deep-windows-package-staging-cleanup-stall-open).

Module ABI descriptor **11** and bytecode **1.1** are unchanged. SDK, runtime,
compiler, CLI, standard library, VS Code metadata and web documentation advance
together to 0.20.6. This patch does not freeze the remaining warm-latency gate
or claim subsecond native-backed VM builds. See
[the measurements and remaining work](WIO_VM_WARM_BUILD_STATUS.md).

## Release qualification

Qualification follows the approved affected-area policy, not a new full suite.
The implementation at `b706591` passed eight of nine scoped gates on each of
Windows, Ubuntu and macOS in the
[base run](https://github.com/tynes0/wio/actions/runs/46189969016).
That run is red: its only failing gate on all three platforms was the new
snapshot test constructing a broken relative symlink, not a compiler/runtime
failure. Commit `9001f14` changes only that test fixture and its scoped CI mode.
The corrected snapshot gate passed on all three platforms in the
[unit-only followup](https://github.com/tynes0/wio/actions/runs/46190756077).
The eight unchanged gates were retained rather than rerun. Together the two
runs cover all nine affected gates per platform; neither the failed base run
nor macOS cache reuse is represented as green.

The final Windows distribution also passed five native/cache project smoke
scenarios, a pure-bytecode incremental scenario and a Wio VM SHA-256 smoke
using the prebuilt standard adapter. Its ZIP metadata, CRC and shipped binary
identities were verified. A host compiled with the bundled toolchain and
packaged SDK reported version 0.20.6 and module ABI descriptor 11. Local
validation passed all nine gates and the existing Wio std hash/random/time
test. Boundary/binary SHA-256 vectors and the bounded-allocation test passed.

The VS Code metadata-only companion passed 33 Node tests and 21 JavaScript/
manifest checks; nine optional editor integration fixtures were skipped.
Web release alignment passed 27 Node tests and its production build, with
64 version-pinned documentation entries. No editor or website redesign is
part of this patch.
