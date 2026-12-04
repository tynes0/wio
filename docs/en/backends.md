# Native and VM backends

Wio analyzes a program once into typed meaning, builds Typed WIR and Lowered WIR,
then selects a backend. Native C++ generation and bytecode emission are separate
consumers of that lowered contract. The VM is an interpreter, not a JIT.

| Question | Native | VM |
| --- | --- | --- |
| Wio body execution | Generated C++ compiled to machine code | Wio bytecode interpreted by the runtime |
| Typical build tradeoff | Backend C++ compile/link cost | Bytecode emission plus required native preparation |
| C/C++ integration | Native bindings and runtime | Registry/adapter bridge to native code |
| Executable | Native executable | Packaged runner plus bytecode/native support |
| Shared/static library | Compiled module | Bytecode embedding wrapper and compatible VM runtime |
| Language behavior | Same Wio contract | Same Wio contract |

## Selection

```sh
wio project run --backend native
wio project run --backend vm
wio project build --backend vm
```

Native is the default. Debug/Release configuration is independent of backend
selection. Selecting VM does not automatically select Debug or mean C++ libraries
are unavailable. Selecting native does not require release-only execution.

## Why a VM build can still invoke C++

A standard-covered executable can reuse the precompiled standard producer and
emit bytecode without project C++. A custom native binding can require an
adapter on the first build or when its native contract changes. A compatible
warm adapter should survive Wio-only body edits. Fresh preprocessing/toolchain
queries validate dependencies; they are not object compilation or linking.

Shared/static VM artifacts still need an embedding wrapper, and a C++ host still
needs its normal compiler/linker. Standard-covered library paths avoid a separate
project adapter. Custom-native shared/static builds also use the adapter cache
and a matched private bytecode/provider cohort. Their retained, content-addressed
inputs let unchanged wrappers stay incremental after the temporary cohort is removed.
Native header/source changes still invalidate the adapter. macOS keeps
a safe native-cache bypass until its toolchain dependencies are fully classified.

## Execution policy

Normal application execution is not capped by a small fixed cumulative
instruction budget. Explicit bounded runners/hosts retain limits and WVM1008
when exhausted. A function number identifies the exhaustion location, not
proof the function itself is wrong. Cancellation, call-depth and other safety
limits are separate from instruction policy.

Behavioral attribute hooks and Proceed share their invocation's VM instruction
and call-depth budget. Error-path cleanup has a bounded fuel allowance; nested
synchronous attribute host entries also have a 64-entry / 256 KiB active
stack-distance safety ceiling.

## Performance and parity

There is no promised native/VM speed ratio. Native is intended for optimized
machine execution; VM favors iteration and controlled runtime execution.
Heavy optimization and complete conformance are `*`. A slower frame rate cannot
justify zero delta, a different numeric width or aliased component copies.
