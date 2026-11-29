# C and C++ integration

Native declarations describe an existing foreign API; they do not implement a
Wio body. Header activation supplies compilation context, CppName identifies
the foreign declaration, and the Wio signature describes the checked boundary.

```wio
using cpp::header("metrics.h");

[Native, CppName("metrics::Add")]
fn Add(left: i32, right: i32) -> i32;
```

The project must supply that header and the implementation/library that defines
the symbol. A successful Wio analysis does not prove a C++ template instantiates
or a linker can find the symbol. Those errors belong to explicit build.

## Values and native POD

Bind a supported POD-style struct with `[Native, CppName(...)] component` and
matching fields. Size, alignment, field offsets and concrete generic template
arguments must agree. A small C++ class with hidden invariants, nontrivial
ownership or virtual dispatch is not automatically a POD component.
Use opaque handles and explicit acquisition/release contracts for foreign
resources whose internals should not be copied by value.

## References and extensions

Map writable C++ references to compatible Wio ref contracts and const references
to read-only views where supported. The binding must retain the actual alias
relationship and lifetime. A free C++ function taking a POD reference may be
exposed as an extension; it does not need to be a C++ member method.

## Callbacks and exceptions

A callback can require a thunk, userdata, retained callable ownership and thread
entry rules. Declare whether the callee retains it beyond the call and which
thread may invoke it. Never allow an exception to cross an incompatible C ABI
boundary. A resource or callback must be released exactly once even if conversion,
registration or execution fails.

## VM bridge

The VM executes Wio bodies as bytecode but calls native code through registered
adapters. It does not reinterpret arbitrary C++ function addresses using guessed
signatures. Template instantiations and layout metadata still need compilation
when their native contract changes. Cached bridge reuse must verify native
dependencies, runtime/generator identity, target/toolchain and flags.

## V1 closure *

Full cross-platform/SDK shape compatibility, all supported callback/resource
boundaries and real-project acceptance remain qualification work. The bridge
must diagnose unsupported shapes explicitly; a fallback must not silently change
ownership or implement a different language in VM mode.
