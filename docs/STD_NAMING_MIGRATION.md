# Canonical Std names

Wio 0.21.0 starts the std-first contract cleanup. It changes source/import
spelling and public type exposure, not collection layout, ownership, Result
semantics, or native C/C++ library names.

## Import spelling

The canonical root is `Std`. Its physical installation directory remains
`std/`. Standard imports use the exact PascalCase source filename on every
platform, including case-insensitive Windows filesystems.

```wio
use Std::Console as Console;
use Std::FileSystem as Files;
use Std::Builders;

fn Entry() -> i32
{
    let builder = Std::StringBuilder("Hello");
    builder.Append(", Wio!");
    Console::PrintLine!(builder.ToString());
    return 0;
}
```

`std::console`, `Std::console`, and `Std::CONSOLE` are not compatibility
spellings. A custom alias such as `as Files` remains author-controlled.
This is not a restriction on filenames or realm identifiers in user projects.

## Types and function families

Use `Std::Vector2`, not a redundant `Std::Vector::Vector2` path. Public types
such as `Std::StringBuilder`, `Std::ByteWriter`, `Std::ByteReader`, `Std::Box<T>`,
`Std::Queue<T>`, `Std::Regex`, and `Std::JsonValue` are available at the root.
Import the corresponding module before using its declarations.

Where an implementation type already lives in a function-family realm, a type
alias exposes it at the root. The alias is transparent: no cloned type,
wrapper allocation, second generic specialization, or second ownership
identity is introduced. Reflection may retain the nominal declaration's
original realm. Existing nested PascalCase nominal paths remain usable.

Function groups retain realms. Module filenames need not match a function
realm when that would collide with a public type:

| Import | Function realm | Example public type |
| --- | --- | --- |
| `Std::Span` | `Std::Spans` | `Std::Span` |
| `Std::Result` | `Std::Results` | `Std::Result<T>` |
| `Std::Option` | `Std::Options` | `Std::Option<T>` |
| `Std::Tuple` | `Std::Tuples` | `Std::Tuple<Ts...>` |
| `Std::Buffer` | `Std::Buffers` | `Std::ByteBuffer` |
| `Std::Event` | `Std::Events` | `Std::Event` |
| `Std::Queue` | `Std::Queues` | `Std::Queue<T>` |
| `Std::Process` | `Std::Processes` | `Std::Process` |
| `Std::Random` | `Std::RandomEngines` | `Std::Random` |
| `Std::Regex` | `Std::RegularExpressions` | `Std::Regex` |

`use Std::Span as Windows;` binds `Windows` to the function family, so
`Windows::Make<i32>(ref values, start, count)` returns `Std::Span`.
Span remains the existing **non-generic range descriptor**: this release does
not silently introduce `Span<T>` or change its borrowing contract.

Vector function groups are `Std::Vector2Math`, `Std::Vector3Math`, and
`Std::Vector4Math`; they do not shadow the component names. Component extension
methods such as `vector.Length()` remain available.

## Maintained source files

Std, CLI, maintained tools, and Wio scripts now use PascalCase `.wio` filenames,
including `Main.wio`, `ProjectManifest.wio`, `ToolingSupport.wio`, and
`Native.wio`. Update manifests, CMake inputs, and explicit tool source paths.
Examples and regression fixtures are not arbitrarily renamed.

Special std filename mappings include `fs.wio` -> `FileSystem.wio`,
`bigint.wio` -> `BigInt.wio`, and `semver.wio` -> `SemVer.wio`.

## Native boundaries and later patches

C++ `std::vector`, `std::string`, header filenames, and bound symbols such as
`wio::runtime::std_process` do not change. Wio-facing exported type/symbol names
do change: rebuild dependent Wio libraries and their adapters together.

The Result-first API transition, bracket-only parser retirement, std API
consolidation, and full formatting pass remain separately scheduled 0.21.x
work. Existing Option/Try/Raw APIs have not been silently removed here.
Historical release records and benchmark evidence are not rewritten.
