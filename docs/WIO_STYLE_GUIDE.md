# Wio coding style

Required for new and migrated standard-library code. Recommended for official
packages and the default WioIDE profile, configurable in application projects.
These are review and formatting rules, not language restrictions. The target
API rules below do not silently change an existing contract.

## Layout

- UTF-8 without BOM, LF, one terminating newline, four spaces per level.
  No tabs, trailing whitespace or consecutive empty lines. **140 columns**
  including indentation. Never split a token, a quoted literal or a native name.
- Allman braces on their own lines, including empty bodies. Keep a required
  semicolon attached to the closing brace. No single-line functions or methods.
  Collection literals are expressions, not block statements.
- One blank line between declarations (including bodyless native functions)
  and after a block before an independent statement. No blank after an opening
  brace, before a closing brace, between adjacent closing braces, before
  `else`/`else if`, or between documentation, attributes and their declaration.
  Related fields form one group; separate different responsibilities by one
  blank line. Keep enum cases together.
- Write `if (condition)`, `match (value)`, `while (condition)`, `for (...)`,
  but `Call(value)`. Do not add parentheses to a bare for-in just for style.
  Brace every body except a single, fitting, standalone early return:
  `if (finished) return;` or `if (count == 0) return false;`. Never apply
  this exception to an else chain, loop, break, continue or assignment.
- Keep complete signatures and calls on one line when they fit. Otherwise
  put one parameter/argument per indented line; align the closing parenthesis
  with the declaration/call and put the return type after it. Keep a nested
  generic, attribute, callback or literal intact. Break long conditions inside
  parentheses, with `and` or `or` at the end of the preceding line.
- Use spaces around binary operators and after commas and type colons.
  No padding inside delimiters or around member access, `::`, generic angles
  or the `?()` and `!()` call suffixes. Prefer guards over unnecessary nesting;
  reserve ternaries for simple choices. One declaration or statement per line.

## Names and data

| Construct | Convention | Examples |
| --- | --- | --- |
| Files, realms, objects, components, interfaces, extensions, systems | PascalCase | FileSystem.wio, Std, Readable, Vector3Methods, WindowSystem |
| Enum/flag/flagset types and members, aliases, attributes, constants | PascalCase | InvalidPath, ShareRead, UnitResult, Native, MaxCapacity |
| Functions, methods, generic type/value parameters | PascalCase | ReadText, T, TKey, TValue, Size |
| Fields (including private), locals, parameters, mutable globals | camelCase | bufferSize, activeWindow |

Use `self.value`, not Hungarian notation or private underscores. No interface
`I` prefix. Spell abbreviations like words: Io, Json, Xml, Html, Http, Https,
Tcp, Udp, Utf8, Uuid, Api, Sdk. Prefer `Width()` over `GetWidth()` for a
property-like query and `IsEmpty()`, `HasValue()`, `CanRead()`, `Contains()`
for predicates. This does not mandate renaming built-in or foreign symbols.

Prefer `let`; use `mut` for actual mutation. Infer obvious types, but specify
numeric width where material. Name meaningful limits and defaults; avoid
unnecessary temporaries and trivial constants.

## Organization

One responsibility per file. Sort independent imports alphabetically inside
Std, external package and local groups, separated by a blank line. Keep
aliases when they affect resolution. Never reorder initialization for style.

File order: module documentation, imports, realm, scoped headers, aliases,
constants, flags, enums, flagsets, interfaces, components, objects, extensions,
public functions, internal helpers and native bindings. Keep related overloads
together, simplest first. Prefer `Std::Vector2` for a type, `Std::Math::Clamp`
for a function group and `position.Length()` for a receiver-specific operation.
Avoid redundant realms or alias layers.

Objects default to private. Explicitly mark each member public or private;
do not set a public object default. Make component data fields explicitly
public unless intentionally hidden. Write lifecycle functions with `fn`.
Use explicit access wherever supported, not on free declarations that do not
accept it. Preserve existing access, field layout, native ABI and overload order
during formatting. Order new objects by constants, static fields, private fields,
public fields, constructors, destructor, public static and instance methods,
operators, then private helpers.

## Attributes, native code and errors

Use PascalCase built-ins and bracket lists on their own lines. Group when
they fit, stack logical groups otherwise. Never sort processor applications.
Keep user attribute case and foreign names. Share a scoped header only when
its scope is intended. Expose a binding directly when its contract already
fits; wrap it for validation, ownership or error translation, not just forwarding.

```wio
using cpp::header("native_math.h");

[Native, CppName(native_math::Multiply)]
fn Multiply(lhs: i32, rhs: i32) -> i32;
```

Use one fallible API returning `Std::Result<T>` or `Std::UnitResult`, not
parallel Try/Result/Raw spellings. Return infallible values directly. Reserve
Option for explicit optional data. Propagate with `?()`; force with `!()` only
for a documented invariant. Use stable error identities with contextual
English messages, not messages that callers must parse.

## Documentation and review

Run `python tools/style/check_std.py` from the repository root for read-only
source checks, or `python tests/tools/test_std_style.py` for checks plus fixtures.
CTest registers the latter as `wio_std_style` when Python is available. The
checker reads the width and indent from [the Std profile](../std/.editorconfig).
It checks whitespace, block layout, common control-flow forms, declaration
separation, attributes and member access. It is not a parser or an API reviewer.

Document public APIs in English with `///`: first state the behavior, then
parameters, result, possible errors and relevant complexity, ownership and
allocation details. The WioDoc conventions `@param`, `@returns`, `@error` and
`@complexity` are comment text, not executable attributes. Explain why, not
what a plainly readable line does.

```wio
object Counter
{
    private value: usize;

    /// Returns the current count without allocating.
    ///
    /// @returns The number of items.
    /// @complexity O(1)
    public fn Count() -> usize
    {
        return self.value;
    }
}
```

Review names, API shape, ordering, logical grouping and documentation for
meaning. A whitespace check cannot prove them. Never rename public symbols,
remove aliases, change error behavior or alter ABI as a formatter side effect.
Migrate those with consumers, tests and EN/TR references according to the
[release plan](WIO_V1_RELEASE_PLAN.md). Future `wio fmt`, `wio lint`, `wio doc`
and WioIDE should share the compiler frontend and this profile. These are
tooling goals, not commands supplied by this guide.
