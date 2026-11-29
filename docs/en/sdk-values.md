# SDK values, ownership and sessions

This chapter describes the current canonical C++ wrapper in
`sdk/include/wio_native_sdk.h`. The older `wio::sdk::Module` surface is separate;
do not mix examples from the two wrappers. A C++ library and a Wio-exported
module also have different descriptors. Begin with [SDK embedding](sdk.md).

## NativeValue is an owner, not a plain wire copy

`NativeValue` is move-only. Its destructor/reset releases the wire's owned
resources and code pin. `clone()` explicitly retains supported owning state;
copying the raw `WioNativeAbiValue` bits is not an equivalent owning copy.

| Factory/accessor | Boundary representation |
| --- | --- |
| integer / asInteger | Signed i64 ABI tag, not an arbitrary C++ int layout |
| unsignedInteger | Unsigned u64 ABI tag |
| boolean / asBoolean | Boolean tag |
| string / asString | Byte slice with explicit length; embedded NUL is data |
| text / asText | Unicode scalar sequence in UTF-32 wire storage |
| borrow(mutableAccess) | Borrow of an existing live NativeValue cell |
| raw | Inspection of a wire; no ownership transfer by itself |

Accessors validate their tags. asInteger is not a universal conversion from an
unsigned, float or object wire. text validates scalar values, rejecting surrogate
code points and values beyond U+10FFFF. The wire's byte count is not its grapheme
count; UTF-32 representation here does not redefine Wio text's public semantics.

```cpp
#include <wio_native_sdk.h>
#include <utility>

void valueExample()
{
    auto original = wio::sdk::NativeValue::string(std::string("A\0B", 3));
    auto retained = original.clone();
    auto moved = std::move(original);
    moved.reset();
    if (retained.asString().size() != 3)
        throw std::runtime_error("byte slice lost its length");
}
```

The retained value remains valid after moved is reset. This example only tests
host-owned byte storage; it does not prove every module-returned complex value.

## Borrowed arguments and copy-back

borrow() is lvalue-only: the source cell must remain alive at the same address
through the invocation. Do not move it, resize a container holding it, unload
its owner, or use a borrow of a temporary as an escaping async argument.
Mutable borrows permit the supported native copy-back; read-only borrows do not.
Aliased arguments must keep their alias relationship. A failed native call is
not a database transaction that undoes all earlier mutation.

Keep owning returned values alive until their consumers finish. Release them
before reusing low-level output slots. NativeValue's RAII wrapper helps with
release; it cannot make an arbitrary foreign pointer valid or infer a missing
callback lifetime contract.

## Opening, starting and closing

`NativeModule::open(path)` validates a shared module's canonical descriptor and
available sidecars. It prefers a supported session API when present. Static
hosts attach a negotiated contract/session API with an explicit owner; they do
not load a `.lib` by filename as though it were a DLL.

For a session module: open, start, invoke/update, stop, release views, and collect
deferred sessions on their owning thread. Repeated start is idempotent. Copies
of the same module wrapper share its state; two independent opens can create
separate sessions. Stopping one shared session makes its aliases unusable for
further invocation. `close()` releases that wrapper's state reference; it is not
the same operation as forcibly stopping every alias.

The current stop/update/save/restore operations require a session-capable
module. Do not advertise them for an arbitrary legacy descriptor. Start/stop
enforce owner-thread affinity; deferred collection must run on the owner.
Returned owning values may keep producing code alive after a session closes.
This is a safety pin, not permission to call stopped session methods.

## Tasks and reflection

Use taskReady, cancelTask, readTask, pumpMain and supported completion callbacks
only when the module negotiates the relevant task APIs. Pending does not carry
a placeholder result. readTask does not convert a foreign module's task into
this module's task. Host-driven main continuations need regular pumping without
blocking the very thread that must run them.

types()/attributes() expose available reflection sidecars. type, construct,
getField, setField and callMethod work through checked descriptors/thunks, not
guessed offsets into a C++ object. The convenience constructor/method selection
can be ambiguous when more than one descriptor matches the name/arity; select
a descriptor explicitly rather than assuming runtime C++ overload resolution.
An absent reflection sidecar is not a claim that a type has no source members.

## State transfer and reload *

saveState/restoreState use explicit module hooks and a compatible schema. Save
before stopping the old instance; keep snapshot owners valid; validate the new
generation before restoring and publishing it. Never retain a raw descriptor,
thunk or callback into unloaded code. Failed replacement should leave a valid
old generation available rather than a half-published pair of artifacts.

Full v1 SDK feature parity and a complete host tutorial for every shape remain
in progress. These documented current operations do not promise that all native,
VM, generic, callback and hot-reload combinations are qualified. The
[native ABI](../WIO_NATIVE_ABI.md) and shipped headers remain the detailed boundary
reference until those guides are complete.
