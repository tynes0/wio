# Wio VM Runtime

Status: runtime milestone implemented; native/artifact closure in progress.

## Architecture

`wio_vm` is a separately linkable runtime over the versioned `.wiob` module
model. It does not re-run parsing, semantic analysis, or WIR lowering. A
machine borrows one immutable bytecode module, verifies it once during load,
and builds reusable per-function register counts and block lookup tables.

The runtime-only model, codec, verifier and disassembler now live in the
`wio_bytecode_core` static target. WIR-to-bytecode compilation and semantic enum
encoding remain in `wio_compiler`; neither the VM nor its standalone runner
links that target. CMake rejects a transitive compiler dependency in the runner.
The source/header paths remain under `compiler/` for now, but the installed
runtime headers are independent of AST/WIR headers.

`wio-vm` executes `.wiob` files without the compiler or self-hosted CLI. It can
also package its own runtime and a verified module into an executable. See
[VM executable artifacts](WIO_VM_ARTIFACTS.md) for commands, deployment and the
remaining shared/static module work. These are VM-interpreted executables, not
JIT or ahead-of-time compilation of Wio bodies to machine code.

Execution uses typed SSA value registers and an explicit call-frame stack.
Branch arguments are copied to the target block parameters before control is
transferred. This preserves canonical Lowered WIR phi semantics without a
second language-specific control-flow model.

## Standard native support

Since 0.20.2 the toolchain also builds a reusable `wio-std-native` producer and
companion `.wiob` ABI catalog. Executable project builds can reuse these instead
of compiling a project bridge. Native ABI/header/layout preflight runs without
invoking application entry/global code or native thunks. Unknown specializations
and project-specific native code retain their adapter path. The runner/runtime
link graph remains independent of the compiler; producing the std adapter from
Wio sources is a toolchain build step. See
[bytecode-first build selection](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_2_RELEASE_NOTES.md).

## Instruction execution policy

Since 0.20.1, normal raw-bytecode runners and packaged VM applications default
to unlimited instructions. Direct C++ `MachineOptions` embedding retains a
10,000,000-instruction default. Zero disables the instruction budget; positive
values bound one execution state, including synchronous calls and coroutine
suspension/resumption, not the entire process or one application frame.
Separate invocations, child execution states and native callback entries receive
their own budgets. This is not a wall-clock timeout or a sandbox for native code.

Behavioral processor and Proceed sub-invocations share the enclosing instruction
and frame budget; Around cannot reset that budget by entering another interpreter
state. Error-path Finally hooks receive bounded emergency instruction fuel, as
destructor cleanup does, while retaining inherited depth limits. Synchronous
attribute nesting also has a 64-entry / 256 KiB active host-stack-distance
safety ceiling (WVM1005). Stack distance is rebased when a suspended invocation
resumes without another active host entry, including on a different thread.
Async Around remains unsupported; async Pre/Post/Finally state lives in the
suspended frame and is finalized/cleaned once on completion or cancellation.

Use `wio-vm module.wiob --instruction-limit N`, project build/run/package
`--backend vm --vm-instruction-limit N`, or `[vm] instructionLimit = N`.
Executable packages preserve this setting through deployment, and `--no-build`
checks that the requested policy matches the image. WVM1008 includes the limit;
owned values unwind on exhaustion. Cancellation, debugger abort and other VM
resource guards are independent of the instruction limit. See
[execution policy examples](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_1_RELEASE_NOTES.md).

## Module initialization and native declaration entries

From 0.19, module globals run their verified zero-argument initializers once,
in declaration order, before the first public entry executes. Constructing a
`Machine` alone does not run user code: register native producers first. The
initialization result belongs to each machine, not to the immutable module.
Unrelated concurrent entries wait; synchronous initializer callbacks can
re-enter without restarting the initializer sequence. A failure cleans up the
already-constructed globals and is cached for subsequent entries. A fresh
machine is required to retry after fixing a missing native dependency.

The bytecode verifier rejects invalid initializer IDs, parameters/captures,
async/template initializers and mismatched return types as `WBC1008`. Unexpected
host exceptions in the initializer driver use `WVM1242`; ordinary Wio/native
failures preserve their original error and cleanup-failure details.

Native declarations used as callable values or host callback targets delegate
through a lazily built private entry to canonical `NativeInvoke`. Missing
registration, native wire validation, reference copy-back and cleanup retain
the direct-call rules. An external declaration without a native binding is
still not executable. These private entries are per-machine execution plans,
not a second serialized bytecode format or a separate FFI implementation.

## Implemented in Sprint 19.1-19.8.5

- compact tagged values for null, bool, signed/unsigned integer, float, and
  UTF-8 string values;
- constants and scalar default values;
- unary, binary, numeric conversion, and range-containment operations;
- direct Wio-to-Wio calls, returns, jumps, conditional jumps, and block
  arguments;
- stable local and persistent module-global places with init/load/store,
  replace, borrow, move, copy, and value/place drop operations;
- strict UTF-8 decoding and UTF-32-backed runtime `text` values, keeping byte
  `string` and Unicode-semantic `text` distinct inside the VM;
- Unicode scalar `Count`, UTF-8 `ByteCount`, scalar-safe indexing/slicing,
  UTF-8 conversion, concatenation, comparison, and interpolated `text`;
- intrusive aggregate storage plus array construction, length, indexed reads,
  copy/return survival, and deterministic bounds diagnostics;
- complete array intrinsic execution for capacity/search/endpoints, safe
  fallback access, clone/slice/take/skip/concat/reverse/sort/join queries, and
  place-checked push/pop/insert/remove/extend/reserve/fill/clear mutations;
- complete byte-string intrinsic execution for byte indexing/search/slicing,
  trim/case/replace/repeat/split/lines/padding transformations, checked numeric
  and boolean parsing, and place-checked in-place mutations;
- complete Unicode `text` intrinsic execution for scalar slicing and search,
  UTF-8 conversion, code-point projection, grapheme segmentation/slicing,
  display width, case folding, and grapheme arrays;
- owned ordered and unordered dictionaries with strict lookup and mutable
  places, deterministic duplicate-key construction, deep copy, merge/extend,
  key/value projection, query/mutation intrinsics, and ordered endpoint and
  floor/ceiling operations;
- result-less bytecode calls and intrinsics, allowing verified `void` container
  mutations such as `Set`, `Extend`, and `Clear` without synthetic values;
- stack-value components with explicit deep `CopyValue`, heap objects with
  intrusive strong references, and borrowed constructor/destructor receivers;
- recursive default field construction, field-initializer/constructor chaining,
  nested component field places, mutable array-element places, and direct,
  extension, and non-virtual method calls;
- concrete-type virtual and interface dispatch through verified
  `(contract type, method slot) -> implementation` tables, including inherited
  overrides whose implementation slot differs from the interface slot;
- object/interface upcasts, checked casts, runtime type tests, and allocation
  identity equality over owned handles, borrowed handles, and places;
- object receivers can be borrowed inside compiler-produced method bodies,
  keeping real Wio source behavior aligned with hand-authored bytecode;
- bytecode-load validation for nominal cast tables, dispatch contracts, method
  slots, dynamic-call declarations, and object cast/test instruction shapes;
- `Retain`, `Release`, and `ReleasePlace` object ownership operations with the
  Wio destructor scheduled exactly once before the final strong reference is
  cleared;
- named function values, closure creation, and indirect calls with verified
  callable signatures;
- deterministic dense function/global identity remapping at the bytecode
  boundary, so optimizer-pruned WIR modules remain loadable and dispatch every
  metadata and instruction reference to the intended target;
- intrusive closure environments whose value captures are snapshots, reference
  captures preserve their borrow, and retained `self` captures keep an object
  alive after its creator frame or original handle is gone;
- intrusive async-task handles with explicit pending, running, ready,
  cancelled, and faulted states;
- native-compatible eager async start, synchronous `Machine::wait(...)`, and
  stable cancellation/fault observation through shared task handles;
- canonical coroutine `CancellationCheck`, `CoroutineSuspend`,
  `CoroutineResume`, and `CoroutineComplete` execution, including awaited
  result transfer into the resume block;
- executor-switch suspension as a cooperative continuation boundary. The
  executor identity is preserved by bytecode, while this slice resumes on the
  calling VM thread until worker queues are introduced;
- bytecode verification for async result types, dense coroutine frames and
  states, resume payloads, suspension operands, cancellation checks, and
  completion values;
- enum and flagset constants plus `Name`, `Value`, `IsValid`, `Has`, `HasAny`,
  `With`, `Without`, `Toggle`, and `Clear` intrinsic execution over their
  pinned underlying bit patterns;
- type-preserving `any` boxes with checked casts and runtime type tests,
  including concrete object/interface compatibility through VM cast tables;
- zero-overhead nullable representation (`null` for absent, the payload value
  for present) with deterministic checked-unwrapping failures;
- Option/Result variant tests and payload projections over the canonical
  nominal field layout, checked Result unwrap, and early Result error
  propagation across differing success payload types;
- stateful range, array, and dictionary iterators with typed positive/negative
  range steps, overflow-safe termination, array index/value projection,
  component destructuring, dictionary key/value projection, and live
  `ref`/`view` element places rather than snapshots;
- executable-bytecode rejection of unresolved const-generic values; generic
  specialization must turn every `GenericConstant` into a concrete constant
  before `.wiob` emission;
- instruction-specific bytecode validation for the enum, any, nullable,
  variant, iterator, and Result operation families before machine load;
- thread-safe externally completed task handles with exactly-once ready,
  fault, or cancellation publication and blocking `Machine::wait(...)`
  wake-up. This is the runtime completion gate the Sprint 20 native bridge
  will use without exposing VM internals to foreign threads;
- lazy per-machine timer scheduling through one deadline-ordered queue and one
  timer worker rather than one detached thread per timer. Equal deadlines keep
  insertion order, cancellation removes distant work immediately, and machine
  shutdown cancels all pending timers without waiting for their deadlines;
- source-aware VM stack traces on every in-machine execution failure. Frames
  are reported leaf-to-root and parent frames identify the actual call site;
- complete async fault transport: a task now preserves the original diagnostic,
  source span, and stack trace until `Machine::wait(...)` observes it;
- an optional synchronous instruction observer carrying function, block,
  instruction, opcode, source span, and call depth. It can continue or abort
  execution deterministically; observer exceptions are caught at the runtime
  boundary instead of escaping through the VM;
- debugger-controlled pause/resume at stable instruction boundaries. A paused
  segment publishes its exact debug event, can be awaited with a timeout, and
  can be resumed or aborted safely from another thread without discarding its
  frames, registers, cleanup state, source location, or executor identity;
- preserved coroutine execution frames across real executor boundaries. An
  eager task runs on its caller until the first switch, then resumes the same
  registers, local places, call stack, instruction budget, and task identity;
- lazy main, worker, blocking, and I/O executor queues. Worker counts are
  configurable, pending work is cancelled during machine shutdown, and no
  executor threads are created before a function actually switches to them;
- explicit main-executor binding and draining, with `Machine::wait(...)`
  automatically pumping main continuations when called on the bound thread;
- executor identity in debug events, allowing hosts and tests to verify thread
  affinity without exposing scheduler implementation details;
- non-blocking coroutine await through exactly-once terminal waiter
  registration. Pending Wio, timer, and externally completed tasks release the
  current executor thread and enqueue the preserved continuation only when the
  awaited task becomes ready, faulted, or cancelled;
- cancellation-safe suspended-frame ownership: the machine continuation
  registry owns each live frame, task termination releases that ownership, and
  stale waiter callbacks carry only weak references. Machine shutdown cancels
  every still-suspended parent task before releasing the registry;
- executor-affine await wake-up and cross-task diagnostic chaining. Successful
  awaits resume on the inherited executor, while child failures retain their
  original stack and append the parent await frames;
- deterministic exceptional frame unwind for synchronous and suspended
  coroutine failures. Live registers, local storage, retained closure
  captures, aggregate children, and continuation payloads are released in
  reverse order through the same lifecycle path used by explicit cleanup;
- terminal async tasks drain captured arguments after completion, failure,
  cancellation, scheduler rejection, and machine shutdown, so keeping a task
  handle alive cannot accidentally keep its completed coroutine resources
  alive as well;
- machine shutdown destroys initialized module globals in reverse declaration
  order after suspended continuations are cancelled and unwound;
- component and object destructors now run exactly once on both normal
  `DropValue`/`DropPlace`/`Release` and exceptional cleanup paths. A failing
  destructor cannot mask the primary execution error or stop older values
  from being cleaned; its diagnostic and stack are attached as a cleanup
  failure instead;
- deterministic wrapping integer arithmetic without host signed-overflow UB;
- checked integer division and shifts;
- instruction, call-depth, and per-frame register budgets;
- explicit rejection of unsupported operations and external/native calls;
- stable `WVM` diagnostics carrying function, block, instruction, and source
  span context.

The VM consumes a module that must remain alive and immutable for the
machine's lifetime. `.wiob` decoding owns its module, so embedders normally
keep the decode result beside the machine.

## Sprint 19 closure

Execution segments remain intentionally serialized while VM globals are
mutable; safe parallel global access requires an explicit synchronization
model rather than accidental data races. The observer and debugger-control
surface now provide the instruction-boundary, pause/resume/abort, stack,
source, and executor hooks required by the VM runtime milestone.

Sprint 20.1-20.4 now consume the shared wire-v2 native registry and execute
registered scalar, UTF-8 string, Unicode text, nullable, ref/view,
POD/opaque/object/runtime-handle, callback, and async-task thunks with checked
mutable copy-back and translated failures. Native task completions may enter
from foreign threads, but coroutine resumption is scheduled through the VM's
recorded executor. Library discovery, CLI/project integration, and full native
differential qualification remain in the following bridge slices. See
[`WIO_VM_NATIVE_BRIDGE.md`](./WIO_VM_NATIVE_BRIDGE.md).
