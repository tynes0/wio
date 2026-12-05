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

## Compiler stage boundaries

Source-tree C++ consumers can link `wio::pipeline`, `wio::typed_wir`,
`wio::lowered_wir`, `wio::cpp_backend` or `wio::bytecode_compiler` independently
of the CLI facade. `WIO_PIPELINE_ONLY=ON` configures these without the native
driver, VM execution engine, native runtime or generated-code toolchain.
The value-only model/verifier, lowering and backend dependency graph excludes
frontend/semantic targets; only the AST-to-Typed builder needs them.

`CompilerPipeline::run` consumes a successful frontend analysis and stops after
analysis, verified Typed WIR, canonical Lowered WIR, C++ text or verified bytecode.
Its trace records actual attempted stages, not guessed work. Failed input does
not start later stages; frontend diagnostics remain on `AnalysisResult`.
IR owns type/symbol descriptors, source paths and metadata by value: it can
outlive the source AST, analyzer/type context and producing thread. The frontend
owner must remain alive only while building Typed WIR. C++/bytecode generation
does not retain that owner's storage.

The CLI uses these same APIs. A separate `NativeCompilerDriver` receives explicit
toolchain/input/cache/publication state for compile/archive/link operations; it
does not parse Wio or inspect global CLI flags. Native header discovery/validation
required by a check remains frontend preparation, not native compilation.
Bytecode emission alone does not generate C++; a VM project's foreign bindings
or embedding wrapper may still require their own native build/cache steps.

These are source-tree compiler APIs, not the installed embedding SDK or a new
language service. Project/import discovery and CLI argument handling still use
their existing owner; the whole CLI is not advertised as reentrant.

## Backend selection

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
