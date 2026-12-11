# Imports and realms

Imports locate source; realms qualify declarations. They solve related but
different problems. A file can declare nested realms, and a module's filename
does not require every public name to live under the matching realm.

```wio
use std::console as console;
use std::result;

realm example {
    fn Answer() -> i32 {
        return 42;
    }
}

fn Entry() -> i32 {
    console::PrintLine!(example::Answer());
    return 0;
}
```

## Project resolution

Direct editable [source packages](source-packages.md) have manifest-owned
facades and import roots in 0.20.31. This is separate from realm qualification
and from later binary/SDK distribution. The package guide lists current limits.

Project imports use manifest/module-root settings. A standalone file check may
need explicit import/include roots; an imported library source is not necessarily
an executable entry. Use the manifest-aware project check for a project, rather
than inventing a temporary Entry in every library file.

Duplicate imports do not authorize duplicate global initialization or duplicate
native resource acquisition. Module initialization order is observable when
global values have side effects; moving declarations between files is not always
a purely cosmetic refactor.

## Scoped native activation

`using cpp::header("binding.h");` activates a header for declarations in its
lexical scope. It does not import every C++ declaration into Wio. Each binding
still declares its Wio type/signature and native identity. Keeping header
activation scoped avoids repeating the same annotation on every declaration.

## Export and deployment

An exported Wio API has module metadata, ABI/capability requirements and lifetime
rules. A plain native C++ symbol is not a Wio module export automatically.
Dynamic/shared and static packaging may use the same Wio semantics while needing
different wrappers and linker inputs. Complete SDK/module compatibility and
reload acceptance remain `*`; see [SDK](sdk.md) and [projects](projects.md).
