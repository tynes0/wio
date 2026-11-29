# Lexical rules and literals

Source spelling determines tokens before type inference begins. This chapter
separates literal representation, contextual typing and runtime conversion so
that a familiar C/C++ spelling is not mistaken for a Wio guarantee.

## Names, whitespace and statements

Use letters or `_` at the start of a name, followed by letters, digits or `_`.
Portable public APIs use ASCII identifiers. Unicode text content is supported;
that does not promise arbitrary Unicode identifier normalization. Keywords and
user names are case-sensitive. Compiler-known attribute aliases are explicitly
documented exceptions, not general case-insensitive name lookup.

Whitespace separates tokens. A newline does not replace a semicolon after a
variable, assignment, expression or return statement. Braces delimit bodies.
Spacing may change tokenization: `+ +` is not `++`, and a generic closer is
distinguished from an expression shift by parsing context.

## Comments

`#` and `//` consume the remainder of a line. `#*` starts a block ending at the
first `*#`; these blocks do not nest. Unterminated blocks are lexical errors.
`/* ... */` is not a Wio comment and must not be copied from a C++ tutorial.
Comment delimiters inside a quoted literal are ordinary literal contents.

```wio
fn Entry() -> i32 {
    # Decimal, hexadecimal, binary and octal denote the same value.
    let decimal: u32 = 42;
    let hex: u32 = 0x2A;
    let binary: u32 = 0b101010;
    let octal: u32 = 0o52;
    #* This is a block comment. *#
    let letter: char = 'A';
    let code: i32 = letter;
    let nul: char = '\0';
    let message = $"${"Wio"}: ${hex}";
    return decimal == hex and hex == binary and binary == octal
        and code == 65 and nul == 0 and message == "Wio: 42" ? 0 : 1;
}
```

This program exits 0. NUL is a character value, not an empty literal or string
terminator imposed on every Wio string. A native C API may impose its own
NUL-terminated boundary contract.

## Numeric tokens and suffixes

Integers use decimal, `0x` hexadecimal, `0b` binary or `0o` octal notation.
Floating literals use a decimal point or exponent, such as `1.5`, `1e3` and
`4.2E-1`. An integer-looking token with `f32` is also a floating literal.
Digits must be valid for their base. A floating literal with an integer suffix
is an error; unknown suffixes do not create user-defined literal types.

| Suffix | Selected type |
| --- | --- |
| `i8`, `i16`, `i32`, `i64` | Corresponding signed width |
| `u8`, `u16`, `u32`, `u64` | Corresponding unsigned width |
| `isize`, `isz` | Pointer-sized signed integer |
| `usize`, `usz` | Pointer-sized unsigned integer |
| `i`, `u` | i32, u32 respectively |
| `f`, `f32`, `f64` | f32, f32, f64 respectively |

Suffixes are optional. An unconstrained integer selects i32, then i64, then u64
according to range; an unconstrained floating literal selects f64. Expected
types constrain suffix-free literals in typed initializers, calls, returns and
container elements. This is not permission for a runtime i64 value to narrow
implicitly. Direct negative literals support signed minima such as `-128i8`;
negation is still an operator. See [numeric rules](numbers.md).

## Strings, characters and escapes

`"..."` produces byte-oriented string; `'A'` produces one byte-oriented char.
A char literal must contain exactly one character after escape processing, not
an arbitrary emoji or multi-byte Unicode grapheme. Unicode content uses text.

Supported escapes are `\\`, `\"`, `\'`, `\0`, `\n`, `\r`, `\a`, `\b`,
`\f`, `\t` and `\v`. An unknown escape is an error. Do not assume C/C++ hex or
Unicode escape syntax is accepted. Ordinary strings cannot cross an unescaped
source newline. Write a newline escape when that is the intended content.

## Interpolated and Unicode literals

`$"... ${expression} ..."` evaluates balanced embedded expressions. Calls,
quoted strings, nested interpolation and nested braces do not prematurely end
the outer literal. Evaluation has normal type, side-effect and failure rules;
interpolation is not a textual macro. Multiline interpolation is accepted by
the current lexer; the portable explicit form uses `\n` when a line break is
part of the required output.

`u"..."` produces validated Unicode text; `u$"..."` interpolates text. These
are not platform-wide strings. Invalid UTF-8 literal fragments are rejected.
Text length, byte length and grapheme length differ; [Unicode text](text.md)
explains the boundaries. Boolean literals are `true`/`false`; `null` follows
[explicit nullable types](types.md), not universal compatibility.

## Duration spelling and the v1 contract *

The current lexer recognizes `ns`, `us`, `ms`, `s`, `m`, `h` numeric suffixes.
The existing lowering treats them as f32 seconds, for example 500ms as 0.5.
V1 gives duration a distinct type with explicitly specified contextual numeric
conversion. That migration is unfinished. Do not pass `500ms` to today's
unsigned-millisecond Sleep API and assume it means 500: use the actual API's
declared unit until the duration contract lands. There is no finalized dedicated
byte-literal syntax; use a typed byte/u8 numeric literal.

## Keywords and contextual names

| Group | Spellings |
| --- | --- |
| Declarations | fn, let, mut, const, type, component, object, interface, extension, enum, flag, flagset, attribute |
| Primitive types | i8/i16/i32/i64, u8/u16/u32/u64, isize/usize, f32/f64, byte, bit, bool, char, uchar, string, text, any, opaque, void |
| Values and borrowing | true, false, null, ref, view, deref, fit, is, self, super |
| Control flow | if, else, match, for, foreach, in, step, while, break, continue, return, when, where, assumed |
| Logic | and, or, not |
| Modules/access | use, using, with, as, realm, public, private, protected |
| Async/application | async, await, spawn, detach, coroutine, system, application |
| Reserved/compatibility surface | every, after, during, wait, yield, thread, loop, program |

Lexically recognizing a word does not implement every grammar associated with
it. Use the documented current loop/application/async forms, not guesses based
on reserved tokens. Entry, OnConstruct and OnDestruct are contextual special
names. Native/CppName are attribute identities, not a rule making all identifiers
case-insensitive. Dict, Tree, Result, Option and Task are type/library surfaces,
not interchangeable primitive keywords.
