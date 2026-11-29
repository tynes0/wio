# Wio 0.20.7 VM library build improvements

Standard-covered VM shared/static projects now emit library bytecode directly
and reuse the toolchain's precompiled standard-native producer. They no longer
generate or compile a project-specific C++ native adapter merely to build a
Wio library.

## Changes

- Select library bytecode for shared/static targets without requiring an
  executable entry point.
- Validate native requirements against the standard producer before selecting
  reuse, without executing Wio application code.
- Preserve the published bytecode timestamp when its contents are unchanged,
  allowing CMake to reuse the compiled embedding wrapper and host objects.
- Keep project-specific adapter builds for custom headers, explicit native
  sources/libraries/options, extra producers and unsupported std contracts.
- Preserve the existing library build path when standalone std tools are
  unavailable in an otherwise valid SDK/runtime installation.

## Use

For a project whose manifest selects `wio.target = "shared"` or `"static"`:

```sh
wio project build --backend vm
wio project run --backend vm
wio project package --backend vm --no-build
```

`run` requires an enabled C++ host. A bare library can build and package but
does not acquire an executable entry point. See
[project library setup](WIO_VM_ARTIFACTS.md#project-cli-sharedstatic-modules-and-hosts).

## Necessary native work and remaining limits

Shared/static modules still need a C++ embedding wrapper and the installed
`WioVmRuntime` package. C++ hosts also need a compatible compiler/runtime.
Changed bytecode recompiles the wrapper; a static host can need relinking.
This patch removes unnecessary project-adapter work, not every C++ build step.

Custom-native library adapter caching and private per-request native cohorts
remain open. Executable cache behavior from 0.20.6 is preserved, including the
documented macOS safe native-cache bypass. Full SDK kit parity and the heavy
native/VM/compiler optimization passes are separate work.

On affected GNU Windows toolchains, CMake wrapper/host output paths containing
non-ASCII characters can fail before deployment. Keep MinGW build,
runtime-prefix and output paths ASCII, or use MSVC with a matching VM runtime.
The failure reproduces with the published 0.20.6 toolchain as well; see
[KI-017](WIO_KNOWN_ISSUES.md#ki-017--vm-library-cmake-output-paths-with-mingw-on-windows-open).
The existing deep Windows package-cleanup limitation
[KI-016](WIO_KNOWN_ISSUES.md#ki-016--deep-windows-package-staging-cleanup-stall-open)
also remains open; use a fresh package output directory.

Module ABI descriptor **11** and bytecode **1.1** are unchanged. Native C++
execution remains the default backend; use `--backend vm` explicitly. SDK,
compiler, runtime, std, CLI, VS Code metadata and web documentation align to
**0.20.7**, without changing editor behavior or adding SDK value shapes.

## Release qualification

The implementation at `651a27d` passed all three affected CTest gates on
Windows Release, Ubuntu Release and macOS Release: **9/9 gate executions** in
the [focused CI run](https://github.com/tynes0/wio/actions/runs/46203614224).
The gates are `wio_vm_library_bytecode_first`, `wio_vm_project_library_cli`
and `wio_vm_bytecode_first`. This is impact-based validation, not a full suite.

The new library gate covers six scenarios: shared/static hosts, shared/static
bare libraries, custom-header fallback and missing-runner fallback. It exercises
real std native calls, cold/unchanged/Wio-edited builds, failed-build preservation,
SDK export calls with NUL-containing strings, result ownership after module
close, no-build commands and relocated packages. Wrapper compiler-launcher
counts are **1 / 0 / 1** for cold / unchanged / edited builds; these counts do
not include linker work.

Local Windows GNU Release validation passed the new six scenarios in 102.86 s
and the existing nineteen executable scenarios in 71.41 s. The older Unicode
library gate fails locally under GNU Windows at the existing KI-017 boundary;
its focused CI counterpart passes with the Windows MSVC wrapper toolchain.
Version-only release metadata and packaged binaries receive separate version
and artifact checks; the unchanged behavioral CI evidence is retained.
