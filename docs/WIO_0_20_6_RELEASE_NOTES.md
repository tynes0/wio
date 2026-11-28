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

Module ABI descriptor **11** and bytecode **1.1** are unchanged. SDK, runtime,
compiler, CLI, standard library, VS Code metadata and web documentation advance
together to 0.20.6. This patch does not freeze the remaining warm-latency gate
or claim subsecond native-backed VM builds. See
[the measurements and remaining work](WIO_VM_WARM_BUILD_STATUS.md).
