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

## Legacy typed wrapper and migration

Existing hosts may use `wio::sdk::Module` from wio_sdk.h. It is move-only;
open loads without starting, load opens and starts, and start/update/unload/close
drive its legacy lifecycle. inspect/has_capability describe its actual API.
load_export<Signature>, load_command and load_event_hook select typed functions;
load_object/load_component return exported type wrappers. Their create, field/
get/set and method operations validate signatures, access and stale generations.

WioArray/WioStaticArray/WioDict/WioTree/WioFunction, WioEnum/WioFlagset and
WioDynamicValue are legacy typed/dynamic adapters, not aliases for NativeValue
wire tags. Use explicit ABI integer markers when the C++ alias alone cannot
express the intended Wio type. Do not memcpy these C++ wrapper layouts across
the canonical boundary. An exported component is a value wrapper; an object
retains identity. A field being listed does not make it writable.

HotReloadModule manages legacy generation-aware bindings; stale objects, methods
and field accessors must not be used after their generation is replaced. Legacy
save_state/restore_state's typed contract is not NativeModule's owning snapshot
wire. Migrate a complete host boundary at a time: module descriptor, values,
functions, tasks, reflection and reload ownership must agree. For new canonical
examples use [SDK values](sdk-values.md) and [shared/static hosting](sdk-hosting.md).
