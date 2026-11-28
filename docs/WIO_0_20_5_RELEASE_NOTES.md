# Wio 0.20.5 native VM adapter cache

On classified Windows/Linux GNU toolchains, project-specific VM executable adapters can now be reused after a Wio-only
change that preserves the native binding contract. The program is still checked
and compiled to fresh bytecode; a hit skips native object compilation and linking.
This is a correctness/build-path patch, not a claim that all warm builds are fast.

## Use and inspect

```sh
wio project run --backend vm
wio project describe
wio project build --backend vm --rebuild
```

`project describe` exposes `vm.nativeAdapterCache`, alongside the requirements
and dependency report paths. The dependency report records `cacheStatus` as
`miss`, `hit`, `bypass`, or `unavailable`. A hit is also printed explicitly.
`--rebuild` bypasses a stored producer and rebuilds it. Standard-covered projects
continue using the prebuilt standard producer without creating a project adapter.

The project-local cache holds one producer and its SHA-256-verified record.
It is disposable build output, not a dependency source or a portable build cache.
An existing directory without Wio's ownership marker is not adopted or cleared.
Corruption causes a miss; unknown options or incomplete observations cause a
normal one-shot native build rather than unsafe reuse. Cache/report destinations
cannot overwrite known native inputs.

## What authorizes reuse

The key covers native requirements, generator/runtime/product and toolchain
identity, target, ordered options, preprocessing results, native/header/library
contents, selected environment hashes, and fresh compiler/linker resolution.
The effective compiler driver plan is fingerprinted with temporary output names
normalized. Newly present `__has_include` inputs and higher-priority libraries
are reconsidered on every build, not inferred from old timestamps.

Unsupported compiler extensions, response files, external assembler inputs,
expanded date/time macros and host-dependent CPU flags conservatively bypass
reuse. Fresh probes still cost time. This is not a hermetic filesystem snapshot and does not defend against
arbitrary concurrent A→B→A changes by another process. Unclassified driver or
dependency formats never silently authorize a cache entry.

GNU ld dependency output has its own reader because its raw filename-per-line
format differs from compiler-generated Make dependencies. On Windows, its ANSI
path fallback is accepted only for already observed inputs; unknown encodings
disable reuse instead of crashing or guessing a new dependency.
Windows linker directory/file arguments use cwd-relative spellings where
possible, avoiding loss of the Unicode project prefix in ANSI-based GNU linkers.
This does not add support for every nonrepresentable filename in external
third-party tools; a relative spelling cannot remove Unicode in the filename itself.

## Per-build publication

Native builds targeting the same public output/cache use OS-backed locks.
Each successful compiler request provides a private producer/bytecode cohort
with a final receipt. The project CLI packages from that receipt, not from a
cache file or public producer another build can replace. Its temporary cohort
is released after packaging or failure. Independent compiler cohorts remain
owned by the direct caller until that caller removes them.

Advanced direct bridge builds can opt in with `--native-adapter-cache DIR`,
request a fresh directory with `--native-cohort-output DIR`, and force a miss
with `--native-adapter-rebuild`. These complement `--native-bridge-only`,
`--bytecode-sidecar`, and the two native report options. The receipt is an
internal versioned build handoff, not an SDK API.

Cache producer/record replacement detects interrupted writes through digest
validation. Private cohorts protect the packaging handoff; this does not turn
all public report, bytecode, library and executable filenames into one atomic
multi-file transaction. Consumers that independently race on a public executable
path are outside that private-handoff guarantee.

## Scope

macOS uses an explicit safe fallback: `apple-toolchain-cache-reuse-pending`.
Apple toolchain rpath and SDK re-export closure classification remains open.
Native adapters are rebuilt normally; VM execution, fresh bytecode packaging
and private-cohort isolation remain supported and tested. Cache-hit tests are
not claimed for macOS in this patch. This release boundary was accepted on
2026-11-28; the Apple cache resolver must be qualified before enabling reuse.

This patch covers project VM executables. Shared/static host-wrapper build
separation remains the next 0.20.x slice; SDK feature closure remains a separate
0.23.x gate. Native execution stays the default. Module ABI descriptor 11 and
bytecode format 1.1 are unchanged.

## Release qualification

The implementation at `dcbb36a` passed seven affected CTest gates on each of
Windows, Ubuntu and macOS in [the scoped validation run](https://github.com/tynes0/wio/actions/runs/46157358940).
macOS cache-hit tests are intentionally excluded under the accepted fallback
policy; its native execution, private cohorts and fresh project bytecode remain
covered. This is affected-area qualification, not a new full-suite run.

The Windows distribution passed five native/cache project smoke scenarios and
a pure-bytecode incremental scenario using its own bundled toolchain. Its ZIP
metadata and CRC were verified. The VS Code metadata-only companion passed 33
Node tests (nine optional integration fixtures skipped) and manifest checks.
The website's release/version alignment passed its 27 Node tests.
