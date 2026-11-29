# Strings and Unicode text

Choose `string` for the language's byte-oriented textual APIs and `text` for
Unicode scalar-oriented operations. A UTF-8 byte offset, a Unicode code point,
a grapheme cluster and a terminal display column are different units.

```wio
use std::console as console;

fn Entry() -> i32 {
    let name = "Ada";
    let message = $"Hello, ${name}; result = ${2 + 3}";
    let greeting: text = u"Merhaba 🌍";
    console::PrintLine!(message);
    return 0;
}
```

## Literals and interpolation

`u$"Hello ${name}"` produces interpolated Unicode text; `$"Hello ${name}"`
produces string. Text converts safely to UTF-8 string; arbitrary string bytes
need fallible Unicode validation before becoming text. Text is not wchar_t.

Unicode literals use `u"..."`. Ordinary/interpolated strings keep their own
literal form. `${...}` embeds a balanced expression and can contain nested calls
and quoted strings. The quote inside a call does not close the outer string:

```wio
fn Label(value: string) -> string {
    return $"label: ${value}";
}

fn Entry() -> i32 {
    let nested = $"outer ${Label("inner")}";
    return nested == "outer label: inner" ? 0 : 1;
}
```

## Indexing and conversion

A `char` value is not a complete emoji/grapheme abstraction. `string` byte
indexing cannot be used to split arbitrary UTF-8 safely. Use the actual Unicode
APIs for decoding, normalization, case folding, grapheme slicing or display width.
Converting external bytes to Unicode requires validation; retain the error
rather than silently substituting a byte count for a code-point count.

String numeric conversion methods such as `ToI32` and the `std::convert` family
have declared failure contracts. See the current built-in/std signature before
choosing an ordinary, `!` or `?` call. The Result-first normalization is `*`.

## Construction and performance

Repeated immutable concatenation can copy growing contents. A builder is useful
when its append/reserve path reuses storage; its name alone does not guarantee
lower cost. For binary output use byte arrays/buffers and binary I/O, not Unicode
formatting of each byte. Measure allocation and runtime for the actual workload.
See [performance](performance.md) and the current `builders`, `buffer`, `unicode`
and `strings` module references.
