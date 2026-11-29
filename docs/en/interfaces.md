# Interfaces and dispatch

An interface describes callable behavior. An object declares the relationship
with `[From(...)]`; matching method names alone do not create a nominal interface
implementation. Calls through the interface dispatch to the object's implementation.

```wio
interface Reader {
    fn Read() -> i32;
}

[From(Reader)]
object FixedReader {
    public fn Read() -> i32 {
        return 42;
    }
}

fn Entry() -> i32 {
    let concrete = FixedReader();
    let reader: Reader = concrete fit Reader;
    return reader.Read() == 42 ? 0 : 1;
}
```

## Signature agreement

Parameter, return, generic and async contracts must match the declared behavior.
A similarly named overload with another signature is not a substitute. Generic
interfaces are specialized with concrete arguments before dispatch identities
are emitted. An async method returns work whose completion follows the same
ownership and error rules as a free async function.

## Identity and lifetime

An interface handle refers to the same managed object. It is not a sliced copy
of only the interface's methods or fields. Converting back to a concrete object
requires an allowed dynamic conversion; invalid conversions must not create a
new unrelated instance. Borrowed interface views remain subject to lifetime and
read-only restrictions.

## Native boundary

A Wio interface is not a C++ vtable ABI merely because C++ is the native backend.
The native bridge or SDK supplies an explicit representation and adapter.
Unsupported interface export/callback shapes must be rejected. Complete kit
coverage is `*`; consult the concrete supported-shape inventory before exposing
interfaces in a public DLL API.
