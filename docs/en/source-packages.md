# Local source packages

Direct and transitive editable local packages are supported. A package has a
manifest identity, version, source root and facade. A source module is a file
inside it; a realm names declarations. Loading a package does not create a realm
or initialize a window, renderer or audio runtime.

## Package manifest

```toml
name = "Geometry"

[package]
name = "Geometry"
version = "0.1.0"
sourceRoot = "wio"
entry = "Geometry.wio"
```

`name` inside `[package]` is an ASCII identifier, not a display title. `std`,
`Std`, `cpp` and `Cpp` are reserved. `version` is required SemVer; prerelease
and build suffixes are allowed. `sourceRoot` defaults to `wio` and is relative
to this manifest. `entry` is required and relative to `sourceRoot`.

The facade must be an existing `.wio` file inside the canonical source root.
Path traversal and symlink escapes are rejected. Duplicate keys, incomplete
source identities and dependency declarations without a path are errors.
The existing `[package] assets/files` deployment settings remain valid without
source identity; an empty legacy packaging section does not opt into packages.
Identity and deployment settings can coexist. Dependency deployment settings
are not automatically inherited or copied into a consumer.
For the package's own project, its facade becomes the default `wio.entry`;
an explicit `wio.entry` must belong to the same source root. Existing target
settings remain independent of package identity.

## Consumer manifest

```toml
name = "DrawingApp"

[wio]
entry = "wio/main.wio"
target = "exe"

[dependencies.Geometry]
path = "../geometry"
# Optional exact requirement; the local path still selects the source.
version = "0.1.0"
```

The dependency key must match its `package.name` in this patch. The path may
name the exact manifest or a directory with one `wio.makewio` or `makewio`.
It is relative to the consumer manifest, not the shell's working directory.
Missing or ambiguous dependency manifests are not guessed from parent projects.
The optional dependency `version` is an exact SemVer string, including prerelease
and build suffixes. It must equal the selected package's version. Ranges such as
`^0.1.0`, wildcards and registry selection are not supported or silently guessed.

```wio-project
use Geometry;

fn Entry() -> i32
{
    return Geometry::Answer() - 42;
}
```

`use Geometry;` loads the declared facade. It does not look for a nested
`Geometry/Geometry.wio` folder or wrap declarations in an automatic realm.
The example assumes the library explicitly declares `realm Geometry`.

## Author-side imports

Inside the package, keep `use Core;` or `use Internal::Math;`. Resolution first
tries the importing file's directory, then that package's source root. It never
falls through to a consumer's `Core.wio`, another dependency or global
`--module-dir` roots. Nested imports keep the same package context. A package's
own name can qualify its local imports too.

`project check`, build/run/test and emit commands share the context. File
commands inherit it when the source belongs to a discovered project. Check is
analysis-only and does not create a build/restore cache. `project describe`
includes `sourcePackages` metadata. Editable dependency sources and manifests
participate in native/VM invalidation, including content-based package checks
when modification times were preserved.

## Public submodules and internal symbols

The facade is public. Other source files are internal unless the package lists
their source-root-relative module names explicitly:

```toml
[package]
name = "Geometry"
version = "0.1.0"
sourceRoot = "wio"
entry = "Geometry.wio"
exports = ["Input", "Math::Vector"]
```

Consumers may use `use Geometry::Input;` and `use Geometry::Math::Vector as vectors;`.
Exported names must identify existing `.wio` files inside the package root;
there is no implicit recursive export or wildcard. The owner may still import
all its internal files by short names. `exports` does not declare realms: authors
choose their own realm names, particularly where unrelated libraries' names collide.

Loading an internal file through the facade does not re-export its declarations.
A public facade can call private helpers, but consumers cannot call those helpers,
name internal types/constants or capture internal functions merely because they
are already loaded. Declare the API in the facade or an exported source module.
Existing object member public/private rules remain in effect. Binary `[Export]`
and manifest source-module `exports` are separate contracts.

Short, self-qualified and alias imports select one canonical file. Aliases are
views of its declarations, not duplicate definitions or initialization. This also
works for repeated aliases of a realm-less module. Packages do not automatically
isolate conflicting unqualified global declaration names; use explicit realms.
Typed and Lowered WIR carry a source-module table with package ownership, a
root-relative canonical identity, physical provenance and public/internal status.
Import aliases and checkout paths do not change the canonical module identity.
This is frontend/IR metadata, not a new runtime SDK/package ABI.

## Transitive graphs

Each package may declare its own `[dependencies.NAME]` entries. Every path is
relative to the manifest declaring it, including deep dependencies. A graph may
be relocated as a whole without rewriting relative paths, independently of the
shell's launch directory.

For example, an application may depend on `Left` and `Right`, both of which
declare the same local `Shared` package. The canonical manifest is parsed once;
`Shared` contributes one declaration and initialization, not a copy per branch.
`project describe` lists the deterministic closure with each package's `direct`
flag and named `dependencies` edges. Typed/Lowered WIR likewise retain one
canonical source-module identity for a shared source file.

Dependency access is **direct per owner**, not global to the closure. `Left`
may import `Shared` because Left declares it. The application must declare its
own dependency on Shared to import or directly name Shared's symbols, including
members owned by that package; loading it through Left does not re-export them.
Public wrappers declared in Left remain usable normally. Public submodules and
internal-symbol rules continue to apply at each edge. An unrelated transitive
package cannot steal an author's identically named local short import.

Cycles, missing/ambiguous manifests and name mismatches produce errors with the
dependency chain before any build output is changed. One canonical source and
one version per package name are required. Different checkouts of the same
name/version are a source identity conflict, not an implicit winner chosen by
search order. Different versions are a version conflict. Every incoming exact
requirement is checked, even on an already resolved diamond node.

Resolution is iterative and bounded to 1,024 nodes including the project and
65,536 edges. Check/describe do not write a restore cache. All closure manifests
and source trees participate in native/VM content invalidation, including the
non-package consumer's manifest and edits whose timestamps were preserved.

## Package-owned native inputs

Source packages may declare their native inputs explicitly. Paths belong to the
declaring manifest, never to the application's current directory:

```toml
[wio]
includeDirs = ["native/include"]
nativeSources = ["native/bridge.cpp"]
linkDirs = ["native/lib"]
linkLibraries = ["example", "native/lib/support.a"]
backendArgs = ["-DEXAMPLE_FEATURE=1"]

[native]
platforms = ["windows"]
architectures = ["x64"]
toolchains = ["gcc"]
targets = ["x86_64-w64-mingw32"]
configurations = ["Debug", "Release"]
backends = ["native", "vm"]
```

These arrays are requirements, not platform selectors or cross-compilation
instructions. Omitted/empty requirement arrays impose no restriction. Values
are exact and case-sensitive. Platforms are `windows`, `linux`, `macos`;
architectures include `x86`, `x64`, `arm32`, `arm64`; toolchain families are `gcc`
and `clang`. `targets` matches the actual compiler's `-dumpmachine` triple.
The read-only `wio --native-toolchain-info` query reports the selected compiler,
target, platform, architecture and family as schema-versioned JSON. It does not
parse Wio or create outputs. Unknown targets cannot satisfy a specific constraint.

All packages share **one selected native producer**. This is not one DLL per
source package. A diamond contributes its native sources once. Static libraries
are ordered after their users, using dependency edges rather than package-name
order. Symbolic libraries use the composed search paths; explicit library files
are canonical manifest-relative paths. Include/source/library paths are checked
before output creation. The consumer retains its own entry, target, configuration,
host and run settings. Dependency source roots do not become global import paths.

Package `backendArgs` are self-contained global requirements of that producer:
`-D`, `-U`, `-O`, `-g`, `-W` (not linker fragments), path-free `-f` switches,
`-std=` and `-pthread`. Use the dedicated fields for paths/sources/libraries;
relative `-I...`, response files, shell fragments and output/target overrides are
rejected. Conflicting macro definitions/undefinitions are rejected rather than
silently picking a package by traversal order. Conflicting C++ standards,
optimization levels and positive/negative feature requirements are also errors.
The supported `-f` set is PIC/pic, PIE/pie, exceptions/no-exceptions, rtti/no-rtti,
omit-frame-pointer/no-omit-frame-pointer, fast-math/no-fast-math, wrapv,
strict-aliasing/no-strict-aliasing, function-sections and data-sections. This is
not permission to pass arbitrary profile/plugin/path-taking `-f` options.
Per-source compiler options and
mixed-ABI producers are not introduced. Target-changing consumer arguments such
as `-m32`, `--target`, `-arch` and sysroot overrides are unsupported with packages.
For a native static-library project, dependency link requirements also reach its
enabled C++ host, after the generated archive/runtime in link order.

`vm.nativeLibraries` and `vm.runtimeLibraries` are also owner-relative. They
retain their existing registered-producer/runtime-library meanings, are composed
only for the VM backend, and must exist when that backend is selected. They do
not magically convert an arbitrary C++ DLL into a Wio VM import provider.

`project describe` exposes effective `nativeInputs` and the selected backend.
Check/describe remain non-mutating; native target constraints may make read-only
compiler identity probes, but do not run a C++ compilation or linker. Build/emit
keep their explicit stopping points. Output paths may not replace package native
inputs or write into their include/library directories.

Native invalidation includes package headers (including non-`.h` includes),
sources, library-directory contents and explicit library files, including edits
with preserved mtimes. VM adapter reuse still validates actual binding surface,
toolchain, flags and native dependencies: a Wio-only body edit can reuse unchanged
native C++/binary code. Native changes must miss the cache. macOS retains its
documented safe adapter-cache bypass; this is not cache parity. Failed native
builds do not replace the previous working executable/cohort. Importing a package
never initializes a window/graphics/audio runtime.

## Supported boundary

The [complete consumer manifest](../reference/projects/source-packages/app/wio.makewio)
and its sibling Geometry package are included with the reference sources.
Run `wio project run --project docs/reference/projects/source-packages/app --backend vm`
from a Wio source checkout; it prints `package-reference:42`.

The optional WioWindow/WioGraphics repositories are real source-package consumers.
Their native target restrictions remain their own contracts; the supplied Window
GLFW archive is Windows x64 MinGW, not a portable Linux/macOS or MSVC binary.
Third-party dependency setup remains explicit; package resolution downloads nothing.

Git/registry restore, lock/distribution policies and full binary/SDK package
contracts remain `*` for the later integration family. No automatic fetch occurs.
Ordinary non-package projects retain their existing `usePaths` behavior.

See [imports and realms](modules.md), [projects](projects.md) and
[native integration](native.md) for the surrounding contracts.
