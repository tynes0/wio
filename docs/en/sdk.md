# Embedding with the SDK

The SDK lets a C/C++ host load or link Wio modules, invoke exported behavior,
manage sessions/tasks and inspect negotiated metadata. Importing a C++ library
into Wio is the other direction; see [native bindings](native.md).

## Module contract

Build a shared or static Wio target with declared exports. Match the module's
ABI/capabilities and canonical value representation to the host API you use.
Product version, ABI descriptor and optional sidecar capabilities are separate.
Do not assume an old installed SDK header supports every feature because the
compiler executable was updated.

The canonical host wrapper is exposed by `wio_native_sdk.h`:

```cpp
#include <wio_native_sdk.h>
#include <array>

auto module = wio::sdk::NativeModule::open("game.dll");
module.start();
std::array args{wio::sdk::NativeValue::integer(20),
                wio::sdk::NativeValue::integer(22)};
auto answer = module.invoke("Add", args).asInteger();
```

This assumes a compatible module exporting Add. Keep returned owning wires and
their code owner alive according to the SDK contract. An old `Module` surface
and `NativeModule` are not interchangeable APIs.

## Sessions, tasks and reload

Sessions isolate module state and lifecycle. Owner-thread affinity still applies
to stop/collection. Task polling distinguishes pending from a completed value;
timeout need not cancel. Native callbacks and returned wires can pin code even
after a session stops. Reload must not invalidate live references or reuse a
descriptor from an unloaded generation. Save/restore is an explicit data contract,
not a raw copy of arbitrary process memory.

## Values and supported shapes *

V1 requires aligned support for the language's public value, generic, reference,
callable, async, application and reflection contracts, or explicit compile-time
rejection of excluded shapes. Full kit parity is still in progress. Existing
backend ABI support does not imply every ergonomic kit adapter exists. Check
the shipped header and negotiated capability before using a complex export.

## Deploying a host

VM libraries need compatible VM runtime/native producers as well as bytecode
wrappers. Resolve dependencies relative to the deployed image, not accidental
current-working-directory state. Use the supplied CMake integration and deploy
the exact native generation. Windows `.lib` and GNU `.a` artifacts/toolchains
are not blindly interchangeable.
