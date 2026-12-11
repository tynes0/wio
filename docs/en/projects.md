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

## Manifest grammar and validation

makewio uses a bounded TOML-like grammar, not full TOML. Strings, boolean fields,
unsigned decimal integer fields and string arrays are typed and validated before
project resolution or build. Unknown fields/sections, duplicate keys/sections,
wrong types, integer overflow and missing dependency paths are errors with
`file:line:column` locations; a misspelled boolean no longer becomes false.

Both quote styles are supported. Double quotes decode `\"`, `\\`, `\n`, `\r`,
`\t`, `\b`, `\f`, `\uXXXX` and `\UXXXXXXXX`; single quotes preserve literal
Windows paths. `#` and legacy `//` comments work outside quotes, including after
values. Quoted commas, equals signs and comment markers are ordinary string data.

```toml
[run]
args = [
    "one, two", # one argument, not two
    'C:\Users\wio',
    "\u00E7\U0001F680",
    "", # empty arguments are retained
]
```

Arrays may span lines and have a trailing comma, but contain quoted strings only.
Legacy simple bare string tokens and boolean `1/0`, `yes/no`, `on/off` remain
accepted. Prefer quoted strings and `true`/`false` in new manifests. A leading
UTF-8 BOM and LF/CRLF/CR line endings are accepted; diagnostic columns count bytes.
Limits are 8 MiB of source, 65,536 keys and 65,536 elements per array.
Quoted keys, multiline strings, inline tables, nested arrays, array tables,
date/time literals and implicit environment expansion are not supported.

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

With no selector, discovery walks from the current directory to the nearest
ancestor containing `wio.makewio` or `makewio`. An explicitly selected directory
is strict: it never borrows a parent's manifest. If multiple recognized
manifests exist in one directory, select the exact file with `--project FILE`.
Legacy `wio.project.json` is detected but rejected with a conversion hint; it
is not parsed or silently skipped. Do not supply both PROJECT and `--project`.

Set `wio.entry` explicitly (the compatibility default is `wio/module.wio`).
Only that entry and its import closure are compiled, not every source in a
folder. Configuration precedence is command-line `--config`, `build.config`,
`toolchain.config`, then `Debug`. Project selectors are relative to the caller's
CWD; project-owned paths, including `--build-dir` and `--cwd`, are relative to
the selected project root.

`file check FILE` inherits frontend paths only when FILE is the owning manifest's
entry or lies under its declared source roots. Other files are checked as
standalone libraries by default; `--target exe` explicitly requires Entry.
With FILE omitted, file commands prefer the discovered manifest entry; outside
a project they try conventional entry paths in the current directory only.
They never silently fall back to the compiler repository's playground.

`cmake/WioProject.cmake` uses an existing CLI (`WIO_EXECUTABLE` can select it).
Configure/describe and the generated `_check`, `_build`, `_run` targets do not
bootstrap Wio or require PowerShell. `_run` builds once then uses `--no-build`.
`project describe` exposes resolved runtime/static-library and SDK include paths.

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
