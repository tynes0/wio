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

Custom-native shared/static adapter cache/cohort extension, some platform cache
classification and full product acceptance remain work. On affected GNU Windows
wrapper builds use ASCII build/runtime/output paths until Unicode toolchain
handling is corrected. For deep staging cleanup failures use a fresh package
output directory instead of deleting source/dependency directories.
