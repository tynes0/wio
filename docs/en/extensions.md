# Extensions

An extension supplies member-like operations without adding methods or object
identity to a component's layout. The compiler resolves `value.Method()` to the
selected external callable with an explicit receiver.

```wio
component Counter {
    public value: i32;
}

extension CounterOps for Counter {
    public view fn Read() -> i32 {
        return self.value;
    }

    public ref fn Add(amount: i32) -> i32 {
        self.value += amount;
        return self.value;
    }
}

fn Entry() -> i32 {
    mut counter = Counter(7);
    counter.Add(5);
    return counter.Read() == 12 ? 0 : 1;
}
```

## Receiver contract

`view` exposes read-only access. `ref` requires writable receiver storage and
can modify the caller's component. Returning a borrowed field cannot extend
the receiver's lifetime. A value-returning operation produces a value, not a
hidden writable alias. Overload and generic specialization selection happens
before backend lowering, including native extension calls.

## Lookup and naming

The extension's declaration name identifies its declaration, not an instance
that users must construct. The current syntax retains that name. The proposed
unnamed `extension for Type` convenience is a design note, not part of the
frozen public syntax. Import visibility and ambiguity must be respected; the
compiler must not choose whichever extension a backend happens to emit first.

## Native extension

A native free function taking a C++ POD reference can be surfaced as a compatible
component extension. The binding records the native symbol and receiver ABI;
it does not pretend the free function became a C++ member. Read-only versus
writable reference, pointer/nullability and lifetime rules still apply.

Std span/vector methods use this model where their declarations specify it.
The std browser gives the concrete owner and receiver modifiers; inspect those
rather than assuming every convenience operation mutates in place.
