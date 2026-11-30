# Projects and deployment

`wio.makewio` is the recommended project manifest. It gives Wio one source of
truth for entry/import paths, target, native includes/libraries, build outputs
and an optional C++ host. Paths are project-relative unless the option specifies
otherwise. Do not hardcode an installed SDK path in every source file.

## Manifest structure

```toml
schemaVersion = 1
name = "Hello"
template = "wio-app"

[wio]
entry = "wio/main.wio"
target = "exe"
sourceRoots = ["wio"]
includeDirs = []
linkDirs = []
linkLibraries = []
nativeSources = []
backendArgs = []

[build]
buildDir = ".wio-build"
config = "Release"

[outputs]
directory = ".wio-build/interop"
baseName = "hello"

[run]
args = []
workingDirectory = "."
```

Use `project new` templates for the fuller host/library/test configuration and
`project describe` to inspect resolved values. An import root and C++ include
directory serve different resolvers. Native source/link settings belong in the
manifest, not an ad-hoc terminal command that an editor cannot reproduce.

## Check, build and run

Check follows the entry's import closure and validates Wio syntax/types and
declared header discovery. It does not analyze every unrelated file or type-check
C++ header bodies. Build runs subsequent WIR/backend/native/host stages. Run
launches the application or enabled host. A bare shared/static library builds
without an executable Entry but cannot run itself without a host.

## Hybrid projects

A hybrid module builds the Wio target and configured C/C++ host. Keep host
compiler/runtime compatible with its SDK/native artifacts. A VM library still
needs the embedding wrapper/runtime. Reusing an adapter does not imply a changed
bytecode wrapper or static host never needs recompiling/relinking.

## Deployment and relocation

Package runtime, exact native producers and required dependencies beside the
final image using supported deployment helpers. Loading should not depend on
the source checkout or launch CWD. Failed builds must preserve previously valid
published outputs; a partially written producer/bytecode pair must not be reused.
Private native cohorts keep matching artifacts together.

## Remaining closure *

Some platform cache classification and full product acceptance remain work.
Custom-native shared/static builds retain matched, hash-verified inputs before
cleaning their private cohort; Wio-only edits can reuse the native adapter while
new bytecode rebuilds the necessary embedding wrapper. On affected GNU Windows
wrapper builds use ASCII build/runtime/output paths until Unicode toolchain
handling is corrected. For deep staging cleanup failures use a fresh package
output directory instead of deleting source/dependency directories.

## Discovery and explicit overrides

Manifest discovery prefers `wio.makewio`, then `makewio`; legacy JSON input is
compatibility-only. Entry discovery checks `wio/module.wio`, `wio/main.wio`,
`src/module.wio`, `src/main.wio`, then `main.wio`. A unique `.wio` under the
usual source roots can resolve a missing entry; ambiguous projects must set it.
Only the entry and its import closure are compiled, not every file in a folder.

| Setting | Default or role |
| --- | --- |
| `wio.sourceRoots` | `wio`, `src`, entry directory; `usePaths`/`moduleDirs` are compatibility aliases |
| `wio.includeDirs` | `native/include`, for C/C++ headers |
| `wio.nativeSources` | C/C++ source discovery under `native/src` |
| `wio.linkDirs` | `native/lib`; libraries still require explicit selection |
| `wio.linkLibraries` | Linker names, library paths or supported raw linker flags |
| `host.enabled` | Enable a separately compiled C/C++ host |
| `host.sources`, `host.sourceRoots` | Explicit sources or discovery under host roots |
| `host.includeDirs`, `host.linkDirs`, `host.linkLibraries`, `host.compilerArgs` | Host compiler contract, separate from Wio's native inputs |
| `outputs.wioName`, `outputs.hostName` | Override derived artifact names |
| `run.passLibraryPath` | Supply the built module path to a configured host |
| `run.args`, `run.workingDirectory` | Project-run arguments and CWD |
| `test.files`, `test.sourceRoots`, `test.workingDirectory` | Exact tests or discovery roots, and their CWD |
| `package.assets`, `package.files` | Assets under assets/; other files keep project-relative layout |

Omission and `[]` are different: an explicit empty array disables discovery for
that field. A host automatically receives the SDK include directory; it does
not automatically link every library under `native/lib`.

## VM manifest contract

```ini
[vm]
instructionLimit = 0
bytecodeOutput = ".wio-build/interop/app.wiob"
bridgeOutput = ".wio-build/interop/app.vm-native.dll"
executableOutput = ".wio-build/interop/vm/app.exe"
nativeLibraries = []
runtimeLibraries = []
```

Example suffixes above are Windows-specific. `nativeLibraries` are registry
producers exporting `WioGetNativeAbiRegistry`; `runtimeLibraries` are explicit
private dependencies, not registries. Transitive dependencies are not discovered
automatically. Selected producers/dependencies travel together in a verified,
content-addressed cohort. Sources, native and VM outputs, compiler and runner
paths must not collide.

Shared/static VM libraries additionally use `vm.moduleOutput`, `vm.hostOutput`,
`vm.getter`, `vm.runtimePrefix` and CMake options `vm.cmake`, `vm.generator`,
`vm.generatorPlatform`, `vm.cxxCompiler`. They require the compatible installed
runtime package; a bare static archive does not acquire an imaginary entrypoint.
See the retained [engineering artifact contract](https://github.com/tynes0/wio/blob/main/docs/WIO_VM_ARTIFACTS.md).

Packaging verifies the active generation before replacing a destination.
`--clean` is explicit; source/toolchain/artifact ancestors are not safe package
destinations. Standalone launchers forward their caller's arguments; unlike
`project run`, they do not implicitly prepend manifest `run.args`.
