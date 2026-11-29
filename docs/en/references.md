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

## Legal and illegal borrowing patterns

| Pattern | Contract |
| --- | --- |
| Pass ref local to a synchronous call | Referent stays alive through the call; callee must not retain it |
| Return a reference into a caller-owned argument | Valid only while the caller's backing storage stays valid |
| Return ref to a local component/array | Rejected: returning does not transfer that local's storage |
| Store a view into a resized array | Not a stable-address guarantee; do not use the invalidated borrow |
| Pass view where ref is required | Rejected: read-only access cannot be upgraded |
| Detach work capturing stack ref | Cannot outlive the referent; detachment does not retain stack storage |
| Borrow an object handle cell | Distinct from retaining the object that the cell currently contains |

Current value contexts can auto-read readable references. That does not make an
inferred local a guaranteed alias. Use an explicit ref/view annotation when an
alias is intended and explicit deref when documenting a read. The target-v1
depth decision above must be applied consistently to assignment, indexing,
member calls and returns; it is not already implemented by changing the docs.

Before retaining a native borrow, answer who owns its storage, which operation
invalidates it, whether the owner can move, and how the last use is bounded.
A non-null address answers none of those questions. For asynchronous/native
boundaries use the supported owning or pinned transport rather than smuggling
a stack address through opaque. See [SDK values](sdk-values.md).
