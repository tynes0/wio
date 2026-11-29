# Nullable flow and safe access

Nullability is part of a type, not a universal empty value. `Box?` is a nullable
object handle. `string`, `text`, numeric values and ordinary components do not
become nullable just because they can be empty or default-initialized. See
[types](types.md) for the supported nullable targets and [variables](variables.md)
for defaults.

## Establish a non-null path

```wio
object Score {
    public points: i32;

    OnConstruct(points: i32) {
        self.points = points;
    }

    public fn Value() -> i32 {
        return self.points;
    }
}

fn Read(value: Score?) -> i32 {
    if (value == null) {
        return -1;
    }

    return value.Value();
}

fn Double(value: i32) -> i32 {
    return value * 2;
}

fn Entry() -> i32 {
    let missing: Score? = null;
    let scores: Score?[] = [Score(21), null];
    let first = scores[0];
    let transform: (fn(i32) -> i32)? = Double;
    if (first != null) {
        if (transform != null and transform(first.Value()) == 42) {
            return Read(missing) == -1 ? 0 : 1;
        }
    }

    return 2;
}
```

The program exits 0. The early return removes the null path inside Read. The
right-hand side of `and` runs only if the left-hand condition succeeds, so the
callable is checked immediately before the call. Calling transform before
that proof or calling missing.Value() directly must be rejected.

Current restriction `*`: a separate compound guard checking an object and a
nullable callable does not reliably make a subsequent callable invocation in
its body acceptable. The reduced KI-025 reproducer is recorded in the
[issue register](../WIO_KNOWN_ISSUES.md). Use the qualified short-circuit form
above; do not assume the entire nullable flow matrix is complete.
Direct field access after a nullable guard also currently fails WIR verification
in the reduced KI-028 case; the example uses a normal object method instead.

## Parentheses change what is nullable

`(view i32)?` means an optional read-only borrow. `(fn(i32) -> i32)?` means an
optional callable, not a function returning nullable i32. `Score?[]` is an array
whose elements may be null, not a nullable array handle. A dynamic-array handle
itself does not acquire nullability through `i32[]?`.

A nullable borrow still needs a live referent when present. A non-null opaque
value is not proof that a native resource has not already been closed. These
are lifetime/liveness obligations in addition to the null check.

## Narrow a stable local value

Extract an array element into a local before narrowing it. Do not assume that a
check on `scores[index]` proves every later indexed read safe: the index,
container or aliases may change. Likewise, repeated function calls are not the
same stable value. Save the result once, check it and use that binding.

Assignment can change a nullable variable after a check. Keep the proof close
to the use and do not carry it across uncontrolled mutation or concurrency.
The reference does not promise whole-program alias analysis or that a guard
retains an independently destroyed native peer.

## Null, None and an error are different

With the current `Dict<string, Score?>`, a successful lookup can contain null.
`Get(key)` returning None means the key is absent; Some(null) means the key
exists with a null value. There are two independent decisions. An empty string
is another ordinary value, not either of those states.

V1's [Result-first migration](errors.md) changes standard failure APIs, not this
distinction between a value that happens to be null and an unsuccessful lookup.
Option remains an explicit user-level optional-value container. `!`/`?` checked
calls are not universal nullable dereference operators.

## Invalid and boundary cases

Reject dereferencing a nullable local without proof, assigning null to a
non-null object, adding repeated `??` type suffixes, or treating a component as
a nullable object. A valid null guard does not waive visibility, receiver
mutability or borrow lifetime checks. The remaining cross-feature lifetime and
backend qualification work is marked `*` in [status](status.md); unsupported
cases must not silently receive different native and VM meanings.
