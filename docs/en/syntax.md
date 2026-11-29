# Source files and syntax

A `.wio` file contains imports and declarations. Statements and field declarations
end in `;`; blocks use braces. Keywords are case-sensitive. Built-in attribute
aliases are a documented exception, not a rule that all names ignore case.

```wio
use std::console as console;

// A realm qualifies names; it does not allocate an object.
realm demo {
    fn Twice(value: i32) -> i32 {
        return value * 2;
    }
}

fn Entry() -> i32 {
    console::PrintLine!(demo::Twice(21));
    return 0;
}
```

## Names and access

`realm::Name` selects a realm/type-level name; `value.member` selects an instance
field or method. Imported module paths and declared realms need not be identical.
Do not assume `use std::vector` declares a realm named `std::vector`; inspect the
API's qualified owner. [Imports](modules.md) describe lookup and aliases.

## Literals

Integers, floating-point values, booleans, quoted strings, character literals,
arrays and dictionaries are expressions. A suffix such as `u64` selects a
numeric type when inference needs it. An expected type can constrain a literal;
a suffix is not a requirement to repeat an already known type at every use.
`'\0'` denotes the NUL character, not an empty string.

Use `//` or `#` for a line comment and `#* ... *#` for a block comment. Blocks
do not nest; C/C++ `/* ... */` is not Wio comment syntax. Escape quotes
inside quoted strings. Interpolated strings evaluate embedded expressions;
see [text](text.md) for nested expressions and representation boundaries.

## Attributes

Declaration-leading brackets are the v1 attachment syntax:

```wio
using cpp::header("metrics.h");

[Native, CppName("metrics::Count")]
fn NativeCount() -> i32;
```

Legacy attachment removal is `*`; current std sources can still contain old
spellings. New examples use brackets. Scoped `using cpp::header(...)` remains
valid; it is not a competing attribute attachment syntax.

## Grammar boundaries

Do not treat a keyword in the lexer as proof that every use is supported.
The chapters on [operators](operators.md), [iteration](control-flow.md) and
[status](status.md) identify unsettled v1 details. A complete machine-readable
normative grammar and its conformance corpus remain `*`.
