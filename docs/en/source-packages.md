# Local source packages

Direct editable local packages are supported. A package has a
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
```

The dependency key must match its `package.name` in this patch. The path may
name the exact manifest or a directory with one `wio.makewio` or `makewio`.
It is relative to the consumer manifest, not the shell's working directory.
Missing or ambiguous dependency manifests are not guessed from parent projects.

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

## Supported boundary

The [complete consumer manifest](../reference/projects/source-packages/app/wio.makewio)
and its sibling Geometry package are included with the reference sources.
Run `wio project run --project docs/reference/projects/source-packages/app --backend vm`
from a Wio source checkout; it prints `package-reference:42`.

Transitive dependencies, cycles/conflicts and diamond graphs remain `*` for
0.20.33; dependency packages declaring dependencies are rejected explicitly now.
Package-owned native input/cache composition remains `*` for 0.20.34; nonempty
dependency native-input declarations are rejected, not silently inherited.

Git/registry restore, lock/distribution policies and full binary/SDK package
contracts remain `*` for the later integration family. No automatic fetch occurs.
Ordinary non-package projects retain their existing `usePaths` behavior.

See [imports and realms](modules.md), [projects](projects.md) and
[native integration](native.md) for the surrounding contracts.
