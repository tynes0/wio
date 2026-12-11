# Local source packages

Implementation baseline: **0.20.31**. This is the first bounded source-package
slice, not a registry, binary-module SDK or complete package manager.

## Declare a package

Use the existing `wio.makewio` manifest format. Package fields are separate from
the executable/library build target:

```toml
name = "Geometry"

[package]
name = "Geometry"
version = "0.1.0"
sourceRoot = "wio"
entry = "Geometry.wio"
```

`package.name` is an ASCII identifier; `std`, `Std`, `cpp` and `Cpp` are reserved.
`package.version` is required SemVer, including optional prerelease/build suffixes.
`sourceRoot` defaults to `wio` and is relative to the package manifest directory.
`entry` is required and relative to that source root, not the caller's directory.
The facade must be an existing `.wio` file inside the canonical source root.
Escaping through `..` or a symlink is rejected. Duplicate manifest keys are errors.
Existing `[package] assets/files` deployment settings do not activate source
identity; an empty legacy packaging section also remains valid. Identity and
deployment fields can coexist. Dependency deployment settings are not inherited.

For a project's own `[package]`, the facade is also the default `wio.entry` if
none was supplied. An explicit `wio.entry` must belong to the package source root.
Existing `wio.target` rules are unchanged; a package does not force one DLL per
dependency. Use `wio project check` to analyze a library without an executable entry.

## Consume a direct editable dependency

```toml
name = "DrawingApp"

[wio]
entry = "wio/main.wio"
target = "exe"

[dependencies.Geometry]
path = "../geometry"
```

`path` may select the exact manifest file or a directory containing exactly one
`wio.makewio` or `makewio` manifest. It is resolved relative to the consuming
manifest, never the process working directory. Missing/ambiguous manifests are
errors; discovery does not fall back to the dependency's parent directories.
The dependency key must equal its `package.name` in this patch. A local source
checkout stays editable; it is neither copied nor fetched into a cache.

```wio
use Geometry;

fn Entry() -> i32
{
    return Geometry::Answer() - 42;
}
```

The prefix selects the dependency's manifest facade. It is not a folder nested
under the facade filename, and it does not invent a realm around declarations.
The library may explicitly declare `realm Geometry` or choose another realm;
normal Wio symbol/import rules still apply.

Inside `Geometry.wio`, an author can keep:

```wio
use Core;

realm Geometry
{
    fn Answer() -> i32
    {
        return Geometry::CoreAnswer();
    }
}
```

`Core` is searched beside the importing file, then at its owning package source
root. It never falls through to the caller, another dependency or global
`--module-dir` directories. Nested local imports retain that same ownership.
The self-package prefix is available for local imports too. Declared package
prefixes select packages; do not reuse those prefixes for unrelated local files.

## Commands and incremental builds

Project check/build/run/test and emit paths share the same source-package
context. Manifest-aware `file check`, bytecode/IR emission and file execution
inherit it too. Analysis-only checks do not create package/build caches.
`wio project describe` exposes a `sourcePackages` array with names, versions,
canonical manifests/source roots/facades and the owning-project marker.

Dependency manifests and Wio source files participate in native and VM input
tracking. Editing a dependency body or switching its facade invalidates the
consumer's previous output; the CLI does not treat the local checkout as immutable.
Package output destinations must not overlap registered package source trees.

The frontend's `wio::frontend::SourcePackages` is a value-owned C++ import API,
with no CLI/parser/backend/runtime dependency. The Wio CLI owns manifest parsing
and passes explicit `--package-source NAME=ROOT`, `--package-facade NAME=FILE`
and optional `--package-project NAME` bindings to the compiler. These low-level
flags are not an alternative manifest/restore format.

## Deliberate boundaries

- **0.20.32:** exported external submodules (`use Geometry::Math;`), public/
  internal symbol boundaries, canonical alias identity and IR ownership metadata.
  In 0.20.31 external consumers may import only the facade. This is **not** a
  claim that already-loaded internal declarations have complete package privacy.
- **0.20.33:** transitive graph, cycles/conflicts and diamond resolution. A direct
  dependency that itself declares dependencies is rejected now, not partially
  loaded. A package cannot borrow its caller's other dependencies implicitly.
- **0.20.34:** package-owned native source/include/link/configuration composition.
  Nonempty dependency native-input declarations are explicitly rejected rather
  than silently inherited. A consumer's own native build settings still work.
- **0.23.x:** Git/registry fetch/restore, integrity/lock/distribution policies and
  broader binary/SDK compatibility. No automatic downloads happen in this patch.

Window and Graphics include native inputs, so their complete package migration
and real desktop acceptance belongs to 0.20.34, not a claim of this first slice.
The existing manual `usePaths` workflow remains for non-package projects.
