# References and views

`ref T` describes writable borrowed access when the source permits mutation;
`view T` describes read-only borrowed access. A borrow is not an owning object
handle and cannot keep arbitrary stack storage alive.

```wio
component Score {
    public value: i32;
}

fn Add(score: ref Score, amount: i32) {
    score.value += amount;
}

fn Read(score: view Score) -> i32 {
    return score.value;
}

fn Entry() -> i32 {
    mut score = Score(1);
    Add(ref score, 2);
    return Read(ref score) == 3 ? 0 : 1;
}
```

## Addressability and mutability

`ref` in expression position requires addressable storage: a variable, field or
supported indexed element. `ref (1 + 2)` cannot borrow a temporary arithmetic
result. A read-only source cannot be upgraded into writable access by a type
annotation. Use `view` in type position; do not invent `view expression` as the
reference-creation counterpart of `ref expression`.

## Copy versus alias

Reading a component as an owned value makes a snapshot. Passing its reference
intentionally aliases the source. `deref` reaches the referenced value; whether
the surrounding operation copies or writes is determined by its place/value
context. The managed handle inside an object value is not another source-level
reference layer that the user must dereference.

## Reference depth review *

Nested `ref`/`view` forms need an explicit v1 rule for reading, writing, member
access, indexing, method receivers and argument binding. The accepted review
considers one explicit `deref` per layer rather than recursive auto-deref.
The remaining conveniences and migration are not frozen; do not assume the
current compiler already rejects every formerly implicit dereference.

## Escapes and suspension

A returned borrow must not point into a destroyed local. An escaping lambda,
native callback or coroutine must not carry a borrow beyond the referent's valid
lifetime. Suspending with a borrow is not equivalent to retaining an object.
Complete cross-feature borrow qualification remains `*`; unsupported escapes
must reject rather than silently become owning copies.
