# Numeric types, promotion and conversion

Numeric spelling, an expression's common type and conversion into a destination
are three different decisions. A value fitting in a destination today does not
mean every runtime value of its type can be assigned there implicitly.
See [literals](literals.md) for suffixes and bases.

## Width and representation

Signed integer types are i8/i16/i32/i64; unsigned types are u8/u16/u32/u64.
Their widths are part of the type, not the C++ compiler's choice of `int`.
isize/usize follow target pointer width; do not serialize them as a portable
fixed-width file format. f32 and f64 are distinct floating types. More integer
bits do not make an integer a floating value with exact fractional arithmetic.

For a signed n-bit integer the range is -2^(n-1) through 2^(n-1)-1; for an
unsigned n-bit integer it is 0 through 2^n-1. `byte` is the byte-oriented unsigned
surface and `char` is byte-oriented character data. Unicode scalar values use
`uchar`/`text`; a char's integer representation is not an emoji code point.

## Context is not a runtime cast

```wio
fn TakeSmall(value: i8) -> i8 {
    return value;
}

fn Entry() -> i32 {
    let small: i8 = 12;
    let contextual = TakeSmall(12);
    let large: i64 = 500;
    let saturated: i8 = large fit i8;
    let negative: i32 = -5;
    let nonnegative: u32 = negative fit u32;
    let fraction: f64 = 3.75;
    let whole: i32 = fraction fit i32;
    return small == contextual and saturated == 127
        and nonnegative == 0u32 and whole == 3 ? 0 : 1;
}
```

The program exits 0 on the current native backend. VM restriction `*` (KI-026):
the same test returns 1 because integer fit currently wraps instead of matching
native saturation. The reduced check observes 500 fit i8 as -12 and -5 fit u32
as 4294967291 in VM, versus 127 and 0 natively. See the
[issue register](../WIO_KNOWN_ISSUES.md); this is a defect, not a second language
contract. The suffix-free 12 is checked in an i8 context. Assigning
the general `large` binding directly to i8 is not the same operation. `fit`
explicitly clamps 500 to 127 rather than wrapping it to a low byte. A finite
fraction converted to an integer loses its fractional part toward zero.

## Common arithmetic type

The current common-type selection is symmetric; exchanging left and right
operands does not change the selected type:

| Operands | Common type and reason |
| --- | --- |
| Same numeric type | That type; no blanket C-style promotion to i32 |
| Two integer types with the same signedness | Wider operand type |
| Signed and unsigned integers | Signed only if its width is strictly larger; otherwise unsigned |
| f32 and an integer | f32 |
| Either operand f64 | f64 |

Thus i32+i64 yields i64, u32+i64 yields i64, and i32+u32 yields u32.
The selected type does not guarantee exact mathematical representation: f32
cannot represent every i64 exactly. Explicitly choose f64 or another algorithm
when precision matters. Pointer-sized types resolve for the compilation target.

Do not infer assignment rules from this table: choosing a common expression
type is separate from accepting a conversion to an annotated variable or call.
Mixed signed/unsigned values deserve an explicit intended domain, especially
when negatives or boundary values can occur.

## fit and the separate cast contract *

Current finite numeric `fit` behavior clamps integral destinations to their
range. Negative signed values fitted to unsigned become zero. Integer-to-float
conversion may round; it cannot preserve every large integer exactly. Float
width reduction may also round. Parenthesize the source expression when needed:
`(left + right) fit i32` converts the sum, not only its final operand.

V1's separate `cast` operator and complete NaN/infinity, overflow and exceptional
conversion matrix are not frozen here. Do not invent a bit reinterpretation
using fit, assume C++ undefined behavior is a Wio feature, or treat an enum
conversion as numeric saturation. Use [enum/type rules](types.md) for those
distinct operations. Division by zero and invalid conversion are not ordinary
sentinel results that a caller may silently ignore.

## Testing numeric code

Test both operand orders, signed minima/maxima, unsigned boundaries, zero,
fractional values and the intended float precision. Compare native and VM with
the same inputs and a stated floating tolerance where appropriate. A benchmark
whose types differ between implementations measures different work. Parsing
numbers from text is an API operation, not a numeric cast; its current failure
contract is listed in the [built-in reference](builtins.md).
