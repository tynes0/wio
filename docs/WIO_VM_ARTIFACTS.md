# Wio VM Executable Artifacts

Since 0.20.2, standard-covered VM executable projects emit bytecode and reuse the
toolchain's precompiled standard-native producer, without project C++ generation
or compilation. The producer is copied into the self-contained bundle; its ABI
catalog is only a build-time input. Native-backed executable projects gained
bounded adapter caching in 0.20.5 and source-cache fixes in 0.20.6. See
[build selection and limitations](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_2_RELEASE_NOTES.md) and
[warm build status](WIO_VM_WARM_BUILD_STATUS.md).

Since 0.20.1, executable applications default to unlimited instructions. Pass
`--instruction-limit N` to the raw packager, or set a VM project's
`--vm-instruction-limit N` / `[vm] instructionLimit = N`, to embed a finite
budget. Zero means unlimited. `--deploy` preserves the policy and
`--verify APP --expect-instruction-limit N` checks it. Application arguments
are never interpreted as runtime policy overrides. Finite policies use envelope
version 3; its dependency layout remains version 1 or 2. Bytecode and module ABI
are unchanged. See [execution policy](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_1_RELEASE_NOTES.md) for host
defaults, counter scope, compatibility and limitations.

Status: executable/project-command slices and bounded VM-backed shared/static
**Wio module** adapters are implemented. Functional artifact/platform closure
is qualified on Windows Debug, Linux Release and macOS Release; see
[the matrix](WIO_BACKEND_CLOSURE_QUALIFICATION.md). Complete SDK kit parity and
the three heavy optimization passes remain open. Historical Windows-only slice
results below remain historical, not whole-corpus qualification claims.

## Runtime-only runner

`wio-vm` depends on `wio_vm`, `wio_bytecode_core`, the SDK wire headers and host
argument/process primitives. It does not link the compiler, analyzer, parser,
WIR lowering, C++ backend or self-hosted CLI. CMake checks that dependency closure.
The bytecode core owns decoding, verification, wire metadata and disassembly;
the compiler keeps WIR conversion and semantic enum encoders.

Build the runner without building the compiler target:

```powershell
cmake --build build --target wio_vm_runner --config Release
```

Run an existing module, forwarding application arguments after `--`:

```powershell
build/app/Release/wio-vm.exe program.wiob -- hello "two words"
```

Native registry producers can be supplied with repeated `--native-library`:

```powershell
build/app/Release/wio-vm.exe program.wiob --native-library bridge.dll -- hello
```

Decoding and Machine load verify the bytecode before execution. `Entry`, `main`
and recorded application entry points use the existing VM runner rules. In raw
runner mode `args[0]` is the module path; in an embedded application it is the
actual executable path. Integer Wio entry results become process exit codes.

## Embedded executable

For a pure Wio program:

```powershell
wio program.wio --emit-bytecode --bytecode-output program.wiob
wio-vm --package program.wiob --output dist/program.exe
dist/program.exe hello
```

Use the built runner path above if `wio-vm` is not on PATH. On Linux/macOS omit
the `.exe` suffix and use the platform's runner. Packages use the runner's OS,
architecture, VM implementation and host runtime; this is not cross-compilation.

The executable contains the runner, bytecode and deployment metadata. A pure
package needs no external `.wiob`, Wio source, std sources, compiler executable,
CLI companion or `WIO_ROOT` at runtime. Platform runtime dependencies still
follow how the runner was built; this is not a universal dependency-free binary.
Packaging preserves executable permissions.

Every argument to the embedded application is a Wio argument, including
`--help`, `--package`, `--` and option-shaped values. Embedded programs do not
fall through to the runner's tool commands. Windows arguments and executable
paths use UTF-8 rather than the local ANSI code page.

## Native code deployment

Build a qualified native registry producer and bytecode sidecar:

```powershell
wio program.wio --target shared --output build/bridge.dll `
    --native-bridge-only --bytecode-sidecar build/program.wiob
wio-vm --package build/program.wiob --output dist/program.exe `
    --native-library build/bridge.dll
```

`dist/` contains `program.exe` and `bridge.dll`. The bytecode is embedded; the
producer stays a real native library. Library basenames are recorded in UTF-8
and resolved relative to the executable, **not the current working directory**.
Spaces and Unicode filenames/arguments are covered by the Windows gate.

Explicit private dependencies can also be copied without registering them:

```powershell
wio-vm --package build/program.wiob --output dist/program.exe `
    --native-library build/bridge.dll --runtime-library build/helper.dll
```

This selects a v2 content-addressed cohort under `dist/wio-native/<id>/`, keeping
the original producer/helper filenames required by the native loader. Every
dependency is size/hash-checked before execution, verification or deployment.
Producer-only packages retain the v1 layout described above. Dependencies,
assets, platform runtimes, signing and installers are not discovered automatically.
Declare non-system transitive libraries explicitly and follow the platform
loader's origin-relative linkage rules. See the complete
[native distribution policy](WIO_NATIVE_DISTRIBUTION_POLICY.md).
A missing library fails before Wio entry execution. Native code is privileged;
packaging does not sandbox it or relax the native ABI qualification boundaries.

## Publication and corruption guards

- By default the output must not exist. There is no arbitrary `--force`.
  `--replace` only replaces an existing decoded/verified VM executable artifact,
  never an ordinary executable, unknown file or corrupt recognized artifact.
- Existing adjacent libraries are reused only if byte-identical. Conflicting
  libraries, duplicate basenames and executable/library name collisions reject.
- Cooperating packagers serialize publication/rollback through a deployment
  directory lock. An active or interrupted invocation fails explicitly instead
  of removing a library another package may use. After a crash, inspect the
  directory and remove the empty `.wio-vm-package.lock` only when no packager is
  running. That name is reserved for the lock, not executable/library output.
- Library metadata permits only bounded, portable, valid UTF-8 basenames. V2
  wraps them in a strictly checked cohort path, never arbitrary traversal.
  There are at most 64 dependencies, each basename at most 1,024 UTF-8 bytes.
- The module must decode and pass the bytecode verifier before publication.
  Executable packaging requires a concrete runnable entry with zero parameters
  or one `string[]` parameter; library-only modules are not executable packages.
- A complete temporary executable is published without replacement: an exclusive
  Windows move or a POSIX hard link. POSIX output filesystems must support hard
  links. These operations never expose a partially copied executable target.
- Publication failure makes a best-effort cleanup of the known temporary file
  and libraries created by this invocation. Existing files are not removed.
- A recognized but malformed footer fails; it cannot fall back to tooling.
  Payload size/version/reserved bits, metadata lengths, bytecode length and
  checksum are checked before execution. Bytecode verification follows decoding.

The version-1 footer is 32 bytes: `WIOVMPKG` magic, little-endian u64 payload
length, u64 FNV-1a checksum, u32 version and u32 reserved zero. The payload stores
u64 bytecode length, u32 library count, length-prefixed UTF-8 library basenames,
then raw `.wiob` bytes. Payloads are bounded to 512 MiB + 64 KiB; the bytecode
decoder independently enforces its 512 MiB file limit.

FNV-1a detects accidental corruption; it is **not** a cryptographic signature,
authentication or protection against a malicious producer. A modified bytecode
program with a recalculated checksum is still untrusted executable input.

## Safe rebuilds and project commands

```powershell
wio project build --backend vm
wio project run --backend vm --arg "two words" -- --help
wio project package --backend vm --output-dir dist
```

Build/run/package keep manifest resolution in the Wio CLI. The default deployed
executable is `<outputDirectory>/vm/<wioName>.exe` (no suffix on Unix); override
it with `vm.executableOutput`. The C++ backend's normal executable is untouched.
See [project configuration](en/projects.md) for details.

The CLI packages with `--replace --version-libraries`. The latter inserts a
content identity before each native library extension, for example
`bridge.wio-0123456789abcdef.dll`. Changed libraries therefore cannot overwrite
a previous image's dependencies. Existing versioned files are reused only after
byte comparison. File changes during copy reject publication. Old generations
remain on disk to protect running/retained artifacts; they are not automatically
garbage-collected. The content identity is FNV-1a, not a cryptographic trust claim.
Missing deployed libraries fail `--no-build` verification. A normal build/run
can repair them from current producer inputs without altering an existing
library's bytes; corrupt or non-VM images still reject replacement.
When `vm.runtimeLibraries` is nonempty, v2 cohorts replace individual filename
versioning so native import references continue to work. Both producer and
private-library changes invalidate the package; private files never become
registry producers. Old cohorts remain deliberately retained, not automatically
garbage-collected. Fresh deployment copies only the selected cohort.

`--replace` publishes the new image atomically under the deployment lock. On
Windows a running/locked executable can prevent replacement; failure preserves
the old image. The caller must stop it and retry, not delete it as a workaround.
Cooperating packagers are serialized; arbitrary external filesystem writers are
not an authenticated transaction boundary.

`wio-vm --verify APP` checks the embedded module and required library files.
It does not execute the program or establish native-library ABI/authenticity;
registry/adapter validation still happens when the VM loads each library.

`wio-vm --deploy APP --output NEW_APP` reads verified embedded bytecode and copies
only its recorded libraries, using the current runner template. No source or
external `.wiob` is required. The destination must be fresh; replacement flags
and arbitrary additional libraries are not accepted by this deployment command.
Project package uses it so old generation files do not leak into the distribution.
Native transitive dependency discovery/signing remains outside its scope.

## Installed embedding surface and remaining work

Installation includes `wio-vm`, the `wio_vm` and `wio_bytecode_core` archives,
and their runtime-only headers. C++ embedders must use a matching compiler,
architecture, configuration and C++ runtime. Direct Machine users keep the
immutable decoded module alive; ModuleAdapter owns its module and machine.

The `WioVmRuntime` install component installs the runner, archives, runtime
headers, SDK headers and a relocatable CMake package without the compiler:

```powershell
cmake --install build --config Release --component WioVmRuntime --prefix vm-runtime
```

Use `find_package(WioVmRuntime CONFIG REQUIRED)` with the installation prefix
in `CMAKE_PREFIX_PATH`. Imported targets `Wio::wio_vm`,
`Wio::wio_bytecode_core` and `Wio::wio_sdk` carry the required include and
thread/dynamic-loader dependencies. MSVC consumers must match the archive's
static/dynamic CRT and Debug/Release configuration; an MSVC runtime archive
cannot be linked into a MinGW wrapper merely because both use a C-shaped ABI.

For GNU/Ninja consumers whose SDK or project path contains whitespace, the
package defaults `CMAKE_LINK_DEPENDS_USE_LINKER` to `FALSE`. GNU ld's optional
make-style link depfiles can otherwise split archive paths and cause an
unchanged image to relink on every build. CMake's declared target and file
dependencies remain active, including real native-generation changes. An
explicit consumer setting is respected; users with a fixed linker can opt in.

## VM-backed SDK shared and static modules

The initial module adapter publishes the existing stable SDK contract and
canonical native value ABI v2, without linking the Wio compiler or changing
bytecode/SDK descriptor versions. Emit **library** bytecode first:

```powershell
wio script.wio --target shared --emit-bytecode --bytecode-output script.wiob
```

Package it with the installed runtime's matching C++ toolchain:

```cmake
find_package(WioVmRuntime CONFIG REQUIRED)
wio_add_vm_module(game SHARED BYTECODE "${CMAKE_CURRENT_SOURCE_DIR}/script.wiob")
wio_add_vm_module(game_static STATIC BYTECODE "${CMAKE_CURRENT_SOURCE_DIR}/script.wiob"
    GETTER WioGetStaticGameContract)
```

The helper embeds bytecode, producing a real `.dll/.so` (or platform shared
library suffix) or `.lib/.a`. It defaults to SHARED; static modules require
unique C getter names so multiple Wio libraries can coexist in one host. Each
SDK session owns an independent VM instance, even when two opens load the same
DLL. It does not depend on a separate
`.wiob`, WIO_ROOT, sources or the compiler at runtime. CMake bytecode inputs
can also be generated by a dependency/custom command.

Load shared modules with the canonical SDK, **not** the legacy `sdk::Module`:

```cpp
#include <wio_native_sdk.h>
#include <array>

auto game = wio::sdk::NativeModule::open("game.dll");
std::array args{wio::sdk::NativeValue::integer(17),
                wio::sdk::NativeValue::integer(25)};
auto sum = game.invoke("Add", args).asInteger();
```

Static getters return the same contract. `NativeModule::attach(contract,
owner)` requires an explicit lifetime owner; for statically linked generated
wrappers, a host-owned process-lifetime token is sufficient because the
descriptor and code have static storage. Embedders needing scoped instances
can instead attach an owning adapter:

```cpp
#include <wio/vm/module_adapter.h>

auto adapter = std::make_shared<wio::vm::ModuleAdapter>(std::move(decoded.module));
auto game = wio::sdk::NativeModule::attach(adapter->contract(), adapter);
// adapter->loadNativeLibrary(path, &error) registers a qualified producer
// before invocation when embedding native calls manually.
```

The qualified export surface is synchronous concrete functions, concrete
generic function specializations, void, bool, numeric/byte/char values,
enum/flagset underlying scalars, byte-exact string and Unicode text. Signature,
range, stable IDs and call slots are checked. The contract also carries basic
reflection identities; full native reflection/attribute/accessor sidecars are
not published by this adapter yet. No legacy raw C++ function addresses or
`WioModuleGetApi` compatibility table are emitted by these wrappers.

Calls/registration belong to the session's opening thread (or the constructing
thread for a direct ModuleAdapter). Foreign calls return WRONG_THREAD;
reentrant mutations reject. Owner-thread completion callbacks may query/read a
task result. VM execution failure returns PANIC, conversion errors
return TYPE_MISMATCH, and exceptions are contained at the wire boundary.
Direct embedders can inspect `ModuleAdapter::lastError()` on the owning thread.
Raw result slots must be empty; arguments are copied, never consumed. String
and text results own their storage. Session SDK values pin producer code, not
the closed VM instance, through close and cloning. Raw ABI callers must retain producer **code** until
the final owner release, even when result storage outlives the adapter.

This is deliberately a bounded module-hosting surface. Ref/view, nullable,
callback, object/component and container/Any/Box exports reject during
adapter initialization. Async exports use the bounded task surface below;
application hosting and complex/nested task payloads remain unqualified. Workers
are joined during explicit session close, never under a Windows DLL loader
lock. Generated wrappers deploy explicitly declared native dependencies as
described below; transitive discovery remains outside their scope.
A malformed/unsupported embedded module returns
a null contract getter and is rejected by NativeModule::open; embedding alone
is not a build-time module acceptance check or a sandbox.

Windows Debug qualification on 2026-10-14 covers runtime-only embedding,
installed-prefix relocation, shared and multiple static modules, stable generic
IDs, Unicode/NUL-bearing results, panic recovery, wrong-thread calls, result
ownership after close and invalid embedded bytecode. Linux/macOS and the full
existing SDK/runtime corpus are not freshly qualified by these focused gates.

## Instance sessions and lifecycle

Generated modules now expose additive `WioGetSdkModuleSessionApi` v1 alongside
the canonical getter, without changing contract v1, value ABI v2 or bytecode.
`NativeModule::open` prefers this sidecar and opens a fresh VM with separate
globals/call contexts on each call. A present but invalid session sidecar is an
error, not a reason to silently fall back. Opening does not execute user Load.

```cpp
auto first = wio::sdk::NativeModule::open("game.dll");
auto second = wio::sdk::NativeModule::open("game.dll");
first.start();              // Load once; repeated start is idempotent
second.start();             // independent VM/global state
first.update(1.0 / 60.0);   // finite, nonnegative f32-range delta
auto state = first.saveState();
second.restoreState(state); // copies the concrete state payload
first.stop();               // explicit close, reports unload failure
first.close();              // releases this SDK view, noexcept
```

Lifecycle-bearing exports require start; lifecycle function bodies cannot be
invoked through the ordinary export table to bypass these state transitions.
API version can be queried before start and is a module-supplied u32, not the
session descriptor or product version. Missing callbacks reject their respective
operations. Supported signatures are `api_version: () -> u32`,
`load: () -> i32`, `update: (f32) -> void`, `unload: () -> void`, and paired
`save_state: () -> T`, `restore_state: (T) -> i32`. T must be a qualified
non-void scalar/enum/flagset/string/text value; restore uses the exact saved
type declaration. The host remains responsible for comparing state schema
versions across different module revisions before restoring them.

Load/restore return zero for success. A failed Load closes the instance and
attempts Unload once to roll back partial initialization; retry does not rerun
Load. Unload failure still destroys the session, with no destructor retry.
Closing an unopened/unstarted instance does not run Unload. Closing the last
SDK view shuts down its session, even if owning results/snapshots still pin the
DLL. Copied views share an instance; stop invalidates their common contract.
Active host calls pin the session until they return, so closing a view from a
reentrant host callback cannot delete the currently executing VM.

Static wrappers also publish `${GETTER}SessionApi` by default; the optional
`SESSION_GETTER` CMake argument chooses a distinct C identifier. Use
`NativeModule::attachSession(api, owner)` for these or for a scoped
`vm::ModuleSessionFactory`, passing a factory/code lifetime owner. A static
process-lifetime token is suitable only for genuinely statically linked code.
Lifecycle-bearing, async and native-dependent modules reject the legacy default contract getter; pure
legacy canonical getter/attach remains available with its older shared-instance
and caller-managed affinity semantics. Do not mix that compatibility instance
with session-based resource/affinity guarantees.

```cpp
auto factory = std::make_shared<wio::vm::ModuleSessionFactory>(std::move(decoded.module));
auto game = wio::sdk::NativeModule::attachSession(factory->api(), factory);
game.start();
// End affine sessions before their owner thread exits.
game.stop();
```

Wrong-thread raw close preserves the live token. If the final SDK view is
destroyed off-thread, SDK retirement pins the instance and producer code until
`NativeModule::collectSessions()` runs on its opening thread. This safe point
does not steal ownership or run user unload on another thread; pending instances
are deliberately not destroyed during static/DLL teardown. Hosts must close or
collect before the owner thread exits, otherwise the retired instance/code stay
pinned until process termination. Session/value view mutation is not a promise
of concurrent access to the same C++ SDK object. Separate VM instances can
belong to separate owner threads.

Raw sessions are affine noncopyable ownership tokens by convention. Do not
retain contract/context pointers after close, copy raw ownership claims, or
unload producer code while an owning wire still has release callbacks. Use SDK
owners unless implementing these lifetime rules explicitly.

Two new Windows Debug gates on 2026-10-14 qualify lifecycle signature checks,
exactly-once start/unload, rollback/unload failure, independent shared/static
globals, state copying, owner-thread retirement, reentrant view closure and
escaped snapshots/results. This is synchronous lifecycle/session closure within
the qualified value surface, not application/async/complex SDK parity.

## Async session tasks

VM sessions publish a separate `WioGetSdkModuleTaskApi` v1 sidecar. Session v1,
native value ABI v2, task-source wire and bytecode versions do not change.
`NativeModule::open` validates the optional sidecar against the exact session
descriptor; a present invalid sidecar never silently falls back. Static modules
default to `${GETTER}TaskApi`; `TASK_GETTER` selects a unique C identifier.
In-process/static attachment passes `&factory->taskApi()` as the third argument
to `NativeModule::attachSession(factory->api(), factory, ...)`.

Concrete async functions and generic specializations may return owning tasks
with void, scalar, enum/flagset, string or text payloads. Arguments still use the
qualified ordinary value surface. Ordinary functions returning a qualified
`coroutine<T>` (for example a timer) use the same task sidecar. Owning task
arguments use the same-session capability described below. Async ref/view and
complex or nested task payloads are not enabled. Invocation returns the task without waiting
for its completion. A task can be pending, ready, faulted or cancelled; there is
no temporary/default payload. Read before completion returns NOT_READY; reading
a fault/cancellation throws through the C++ wrapper (raw APIs return statuses).
Fault text is preserved in the wrapper's exception.

```cpp
auto module = wio::sdk::NativeModule::open("jobs.dll");
module.start(); // required only when the library declares a lifecycle
std::array args{wio::sdk::NativeValue::integer(41)};
auto task = module.invoke("Work", args); // no implicit wait
if (module.waitTaskReady(task, std::chrono::milliseconds{10}))
{
    auto result = module.readTask(task);
    std::cout << result.asInteger();
}
else
{
    module.cancelTask(task); // timeout itself does not cancel
}
module.stop();
```

`taskReady`, `cancelTask`, `readTask`, `onTaskComplete` and `pumpMain` are scoped
to the task's original session/generation and opening thread. Cloning/moving a
task preserves provenance; a different session rejects it, even for the same
DLL. `pumpMain` drives owner-thread continuations. `waitTaskReady(timeout)` and
`waitTask()` are explicit blocking convenience operations that pump main work;
the latter has no timeout. Timeout is a progress-check budget, not preemption of
a running body/native call. A host can instead poll/pump in its application loop.

Completion subscriptions own their task wire until exactly-once delivery and
contain C++ callback exceptions. Delivery may be inline or on the completing
worker/timer thread. Owner-thread callbacks may query/read the settled task;
worker callbacks must marshal SDK operations back to the owner. Mutating reentry
(invoke/cancel/stop/pump/subscribe) remains rejected. A callback may release its
SDK view/task; active calls and subscriptions hold the necessary leases.

Without a registered native producer, **exact** `wio::runtime::AsyncSleep(u64)`
and `wio::runtime::RunAsync(fn() -> T)` bindings with canonical ABI plans use the
VM's timer/worker services. A registered producer retains precedence. The worker
fallback currently qualifies non-async Wio callables with scalar/string/text
captures, an explicit retained/any-thread callback ABI and the payload surface
above; other native helpers/captures still
require their producer. A foreign function merely named Sleep/Spawn, or a
signature mismatch, does not acquire builtin behavior.

Close marks the session closed, quiesces async activity and cancels pending work
before synchronous Unload. Worker/timer queues are joined, then VM storage is
released. Arbitrary blocking native work cannot be forcibly preempted. Raw task
sources become STALE_HANDLE after close; decoded results still own their storage
and pin producer code. Escaped task wires retain immutable metadata, not a live
VM, and their last release may occur off-thread without joining worker threads.
Raw ABI callers still must pin producer code through their final wire release.

Focused Windows Debug gates `wio_vm_task_source_shutdown` and
`wio_vm_sdk_async_artifacts` cover 80 worker/main/timer shutdown repetitions and
installed, relocated shared/static hosts, pending/timeout/cancel/fault/void,
generic specialization, Unicode/NUL values, provenance/affinity, callback read
and reentrant task release. A controlled native-worker barrier also proves that
task publication/query/simple read/subscription do not wait behind unrelated
serialized VM execution. The two gates passed 2/2 in 36.67 seconds on 2026-10-14.
This is not full SDK/async parity or a fresh full
existing-corpus/platform qualification.

### Owning task parameters and relay

A synchronous or async export may accept `coroutine<T>` by value when T is in
the qualified void/scalar/enum/flagset/string/text surface. This copies a handle
to the **same task state**, not its payload, and never implicitly waits or
consumes the caller's value. Concrete generic exports use the same canonical
ABI rule as ordinary exports; legacy C ABI restrictions remain unchanged.
Structural task/payload identities are emitted even for parameter-only types.

```wio
[export]
async fn Number(value: i32) -> i32
{
    await main;
    return value;
}

[export]
async fn Add(task: coroutine<i32>, value: i32) -> i32
{
    return await task + value;
}

[export, instantiate(i32)]
fn Relay<T>(task: coroutine<T>) -> coroutine<T>
{
    return task;
}
```

```cpp
std::array input{wio::sdk::NativeValue::integer(41)};
auto source = module.invoke("Number", input);
std::array arguments{source.clone(), wio::sdk::NativeValue::integer(1)};
auto chained = module.invoke("Add", arguments);
source.reset();
arguments[0].reset(); // the suspended Wio frame owns its task handle
auto answer = module.waitTask(chained); // 42; explicit wait pumps main
```

`Relay<T>` returns an owning source for the same underlying task. Cancelling
that alias cancels the original state. Cancelling a parent awaiting a shared
input does not implicitly cancel the input; use explicit cancellation or the
language's structured-scope rules when group cancellation is intended. A source
fault/cancellation still propagates through Wio's existing await semantics.

Both SDK convenience calls and raw call-table entry enforce provenance. The
input must be an original owning TASK_SOURCE wire from the same live session,
with the exact declared task identity. Another session, even of the same DLL,
does not qualify. Borrowed/ref/view, consumed, copied/forged source descriptors,
producer-private runtime handles and wrong payload identities reject before the
function body. All arguments are decoded before execution; a later invalid
scalar does not execute a partially validated task call. Raw failure leaves an
empty output slot; no task claim is consumed. Host-provided/foreign-session task
creation and complex/nested payloads remain separate work, not enabled by this
capability. Sessions without the task sidecar cannot use task convenience calls.

New focused gates `wio_vm_task_source_import` and
`wio_vm_sdk_task_inputs_artifacts` cover 100 import/identity/foreign-release
repetitions plus installed shared/static chaining, generic relay, cancellation
direction, fault propagation, void and Unicode/NUL payloads, wrong-thread/raw
ABI rejection, parameter-only reflection, legacy ABI rejection and unsupported
complex-payload initialization. Both passed on Windows Debug on 2026-10-14:
2/2 in 23.17 seconds. Older gates and other platforms were not rerun.

## Declared native dependencies for shared/static modules

The installed CMake helper can bundle qualified wire-v2 **registry producers**
and explicitly listed private runtime libraries. `NATIVE_LIBRARIES` accepts
shared/module library targets or existing file paths. `RUNTIME_LIBRARIES` uses
the same input forms but copies files without registering them with the VM.
Raw third-party C/C++ libraries need a qualified Wio native bridge; listing an
ordinary DLL as a producer does not invent its call adapters.

```cmake
find_package(WioVmRuntime CONFIG REQUIRED)

# bridge exports the Wio native registry; helper is its private dependency.
wio_add_vm_module(plugin SHARED
    BYTECODE "${CMAKE_CURRENT_SOURCE_DIR}/script.wiob"
    NATIVE_LIBRARIES bridge
    RUNTIME_LIBRARIES helper)

wio_add_vm_module(script STATIC
    BYTECODE "${CMAKE_CURRENT_SOURCE_DIR}/script.wiob"
    GETTER WioGetScriptContract
    NATIVE_LIBRARIES bridge
    RUNTIME_LIBRARIES helper)
target_link_libraries(host PRIVATE script Wio::wio_sdk)
wio_deploy_vm_module(script HOST host)
```

Shared targets deploy beside their own DLL/SO automatically after linking.
Static targets need `wio_deploy_vm_module(... HOST ...)` on the final executable
or shared image containing the wrapper, **not** beside the intermediate `.lib/.a`.
The wrapper resolves producer paths relative to that containing image, never
relative to the current working directory. Resolve an entire distribution before
opening it; relocating a live, already initialized factory is not supported.

Each target/configuration stages a SHA-256 content-addressed bundle. The final
layout is `<target>.vm-native/<digest>/<library-name>`, with a
`wio-native-manifest.json` recording names, roles and content hashes. Native
changes produce a new directory; older generations are retained. Staging and
deployment reject portable-name collisions, traversal, escaping symlink parents,
changed staged bytes and mismatched existing destination files. They do not
overwrite conflicting library bytes. The generated wrapper embeds relative
producer paths, not build-machine absolute paths or the original bytecode file.

Session open registers all producers in its private VM before publishing an
ownership token. Failed registration destroys the partial instance without
running user Load/Unload. Successful open still does not run Load: use `start()`
when the module declares a lifecycle. Producer shutdown waits for the final
active machine sharing that producer within the module's runtime instance.
Separately linked runtime copies are not a global cross-image coordinator.
Native-dependent wrappers reject the legacy default contract getter so teardown
does not run native cleanup under static/DLL loader destruction.

Manual embedders can pass absolute producer paths to the additive constructor:

```cpp
auto factory = std::make_shared<wio::vm::ModuleSessionFactory>(
    std::move(decoded.module), wio::vm::MachineOptions{},
    std::vector<std::filesystem::path>{absoluteBridgePath});
auto module = wio::sdk::NativeModule::attachSession(
    factory->api(), factory, &factory->taskApi());
```

`moduleNativeLibraries(anchor, relativePaths)` provides the image-relative
resolution used by generated wrappers. Nonempty lists require an anchor inside
the final image; paths must name regular files within that image's directory,
without absolute roots, `.`/`..`, NUL or symlink escape. The original two-argument
factory constructor remains available for pure modules.

On Windows, SDK and VM loading use absolute, native-form UTF-16 paths with the
loaded library's directory available for private DLL dependencies. Failed loads
return through the SDK/VM boundary without an operating-system error dialog.
On Unix, producers still need their platform loader configuration, for example
origin-relative RPATH; copying a helper does not modify the producer's link flags.

This is explicit dependency deployment, not import-table discovery or atomic
replacement of a whole distribution. `POST_BUILD` runs when the host links;
explicit repair targets and CMake install rules are described below. Installed/final
distributions must retain their matching bundle directories. Project CLI
shared/static VM targets are now integrated as described below. Old generations
are retained deliberately under the distribution policy, without automatic
garbage collection. Hashes detect content mismatch during
staging/deployment; the runtime does not reauthenticate a replaced native library.
Signing and sandboxing are not provided, and native code remains privileged.

Three new Windows Debug gates passed 3/3 in 30.64 seconds:
`wio_vm_module_native_paths`, `wio_vm_sdk_native_dependencies` and
`wio_vm_native_bundle_policy`. They cover installed-only shared/static hosts
relocated to a Unicode path, a separate final static-host directory, changed CWD,
private DLLs, missing/invalid producers, partial registration rollback, independent
sessions, exactly-once producer shutdown and escaped NUL-bearing results.
The bundle policy gate additionally checks nonexistent-child symlink parents and
CMake list-separator filename rejection. Linux/macOS branches are implemented but not locally
qualified; older gates and the full corpus were not rerun.

## Installing and repairing module distributions

The installed runtime package also provides an opt-in final-image installer:

```cmake
# Shared: install the module and its exact native generation.
wio_install_vm_module(plugin DESTINATION bin COMPONENT GameRuntime)

# Static: install the executable/shared HOST containing the wrapper, not .lib/.a.
wio_install_vm_module(script HOST host DESTINATION bin COMPONENT GameRuntime)

# Explicit repair targets run even when the images are already up to date.
wio_deploy_vm_module(plugin HOST plugin DEPLOY_TARGET repair_plugin)
wio_deploy_vm_module(script HOST host DEPLOY_TARGET repair_script)
```

```powershell
cmake --build build --config Release --target host
cmake --build build --config Release --target repair_script
cmake --install build --config Release --component GameRuntime --prefix dist
```

`DESTINATION` is a portable directory relative to the install prefix; absolute
paths, traversal, list separators and reserved/nonportable components reject
during configuration. `HOST` is required only for a static VM module and must be
a built, non-bundle executable/shared image. macOS app bundles/frameworks and
imported images reject rather than installing dependencies in the wrong directory.
The default component is `WioVmModules`. Runtime images and native data use the
chosen component; Windows import archives are isolated in its optional
`<component>Development` component, excluded from a default full installation.
This does not export a reusable static SDK archive package.

The install prefix is evaluated by `cmake --install --prefix`, not baked into
the module. Normal CMake `DESTDIR` staging is forwarded on platforms supporting
it; that prefix is not embedded in runtime metadata. Native bundles are validated
and copied before installing their containing image. A conflicting bundle fails
without replacing that image. Files are recorded in the component's ordinary
CMake install manifest. Reinstall restores missing native files from the validated
build stage; differing existing bytes remain an error, not an overwrite request.
The runtime SDK/build stage must still exist while installing or repairing.

An explicit `DEPLOY_TARGET` depends on its host, then checks/copies the current
generation beside that image. It repairs deleted files/directories without
relinking an otherwise up-to-date host. Repeated helper calls do not duplicate the
same module/host `POST_BUILD` hook. Ordinary up-to-date host builds do not poll or
repair files automatically; build the declared repair target or reinstall.
Failed/partial filesystem copies are retryable, not an atomic distribution swap.
No old generation, unrelated file or retained application is removed.

A new Windows Debug gate, `wio_vm_sdk_native_install`, passed 1/1 in 52.14 seconds
on 2026-10-15. It covers seven invalid API
configurations, shared/static repair without changing image bytes/timestamps,
component installation into a Unicode prefix, install-manifest completeness,
missing-file reinstall, collision rejection before image replacement, and a real
private-library rebuild. Old and updated images execute in separate relocated
processes with their own retained native generations after the build-time
producer directory and bytecode have been taken offline. This qualifies retained
distributions, not concurrent cross-generation native loading in one process.
Linux/macOS, `DESTDIR`, bundles/frameworks and a fresh full corpus are not locally
qualified by this Windows gate.

## Project CLI shared/static modules and hosts

`wio project build/run/package --backend vm` also accepts `wio.target = "shared"`
or `"static"`. The CLI emits bytecode and selects a qualified native registry, then
drives the installed runtime's CMake project; it does not duplicate the VM ABI
or fall back to compiling Wio function bodies as C++.

Since 0.20.7, standard-covered shared/static projects
emit library bytecode directly and reuse the precompiled std producer. They do
not emit or compile a project native adapter. The CMake embedding wrapper and
an enabled C++ host still need a compatible compiler and installed VM runtime.
An unchanged build preserves the published bytecode timestamp, allowing CMake
to reuse the compiled wrapper; changed bytecode rebuilds the wrapper. A static
host can also need relinking when its module archive changes.

Explicit native sources, link libraries, backend arguments, extra producers or
a native contract outside the std producer keep the project-specific adapter
path. Library builds also retain that path when the standalone runner or std
producer/catalog is absent. The std preflight validates requirements without
executing Wio application code; errors other than an unsupported contract do
not silently select another path.

Custom-native shared/static builds now use the same content-validated native
adapter cache and private cohort protocol as executable projects. Each normal
custom-native library build requires the matching installed WioVmRuntime
0.20.9-or-newer private-input helper; an older runtime prefix rejects with an
actionable diagnostic instead of retaining dangling cohort paths. Each
request still validates native dependencies and emits bytecode. A matching
contract and dependency closure can reuse the adapter with zero adapter C++
generation, object compilation or linking; a changed native header/source must
invalidate that reuse. macOS retains its classified safe bypass.

The installed CMake project verifies the request receipt, then freezes the
matched producer and bytecode under `vm-module-project/build/inputs-v1` using
separate SHA-256-addressed blobs. Wio-only edits do not duplicate the same native
image for each new bytecode generation. A retained plan references those stable
inputs, not the subsequently removed `.vnc` request directory. Unchanged inputs
preserve their mtimes and wrapper object; changed bytecode still compiles the
embedding wrapper and may relink a static host. A freshly emitted public sidecar
can have a new timestamp without causing that wrapper rebuild.

Retained input hashes are checked on reconfiguration; corrupt blobs, mismatched
receipts and paths escaping through symlinks reject rather than silently using
another generation. These hashes are integrity checks, not authentication.
Snapshots are reproducible build artifacts retained with the CMake build tree;
they are not installed or packaged as extra source inputs. Old generations are
not automatically garbage-collected. This does not add concurrent builds of a
single CMake binary directory, full SDK kit parity or a no-C++ library artifact.

The focused Windows Release gate `wio_vm_library_bytecode_first` passed all six
scenarios in 102.86 seconds on 2026-11-29. It covers real std native calls,
shared/static hosts and bare libraries, custom-header fallback, missing-runner
fallback, failed-build preservation and relocated packages. Actual compiler
launcher counts for each wrapper were 1/0/1 on cold/unchanged/Wio-edited builds;
link operations are not included in those counts. All three affected gates
passed on Windows, Ubuntu and macOS in the
[release qualification](https://github.com/tynes0/wio/blob/v0.20.8/docs/WIO_0_20_7_RELEASE_NOTES.md#release-qualification).
The existing executable `wio_vm_bytecode_first` regression gate also
passed all 19 scenarios in 71.41 seconds. The older Unicode library gate is
blocked locally by the existing
GNU Windows wrapper issue [KI-017](WIO_KNOWN_ISSUES.md#ki-017--vm-library-cmake-output-paths-with-mingw-on-windows-open),
reproduced with the published 0.20.6 toolchain as well.

The fallback uses `--bytecode-sidecar-kind library` to preserve the library
contract instead of the executable sidecar's default `program` contract.
Invalid values or use without `--bytecode-sidecar` reject before generation.

```ini
[wio]
entry = "wio/module.wio"
target = "shared"
includeDirs = ["native/include"]

[host]
enabled = true
sources = ["host/main.cpp"]

[vm]
runtimePrefix = "C:/WioVmRuntime"
generator = "Visual Studio 17 2022"
moduleOutput = "deployment/script.dll"
hostOutput = "deployment/host.exe"
```

The runtime prefix must contain `lib/cmake/WioVmRuntime`. An installed toolchain
can use its own prefix by default; a source checkout should install the
`WioVmRuntime` component and set this field explicitly. `vm.cmake` defaults to
`cmake`. `vm.generator`, `vm.generatorPlatform` and `vm.cxxCompiler` select the
CMake toolchain; absent an explicit VM compiler, a configured `host.compiler`
is honored. Compiler/architecture/CRT/configuration must match the installed VM
archives. A MinGW C++ native registry DLL can still use the common wire ABI with
an MSVC-built VM wrapper; a MinGW **static host** cannot link MSVC VM archives.

`vm.moduleOutput` and `vm.hostOutput` default to separate outputs below
`<outputDirectory>/vm`; native-backend outputs are untouched. The default static
suffix is `.lib` on Windows and `.a` elsewhere. `vm.getter` defaults to
`WioGetStaticModuleContract`; static hosts use its `SessionApi`/`TaskApi` getter
names. Shared hosts use `sdk::NativeModule::open`, not the older `sdk::Module`.
Supported SDK value shapes are still those documented above, not full kit parity.

The host's sources/include directories/link directories/libraries come from the
manifest. For CMake-built VM hosts, `host.compilerArgs` are compile options and
`host.linkerArgs` are link options; both must fit the chosen toolchain. Static
hosts link the VM module/runtime directly. Shared hosts receive its path before
application arguments when `run.passLibraryPath` is true (the shared default).
The CLI preserves manifest arguments, repeated `--arg`, separator arguments,
working-directory overrides and the host exit code. A library without a host
can build/package, but `project run` rejects it before building.

`vm.nativeLibraries` lists extra registry producers; `vm.runtimeLibraries` lists
explicit private libraries copied without registry registration for all artifact
targets. Executables with private libraries select a v2 cohort; existing
producer-only packages retain v1 compatibility. No target implicitly discovers
transitive dependencies. See [distribution policy](WIO_NATIVE_DISTRIBUTION_POLICY.md).

Every normal library build reconfigures its data-only JSON plan and lets CMake
track changes, repair absent bundles and publish a verified artifact record.
`--no-build` verifies module/host hashes plus the recorded native files before
run or package, without calling the Wio compiler. Source and `.wiob` intermediates
are not needed then; the CMake build/install metadata, staged bundles and runtime
package still are. Hashes detect mismatch, not authentication of untrusted code.

Packaging installs host executables under `bin`, shared modules under `lib`, and
native bundles beside their containing image. A bare static package contains
its link archive and matching bundle under `lib`; its consumer must link a
compatible `WioVmRuntime` and deploy that bundle beside the final host image.
It is not a self-contained archive with the VM runtime merged into it. A static
host package contains the final runnable host and its bundle instead. No package
invented for a bare library has an executable entrypoint. Old native generations
are retained intentionally; automated collection is not part of the policy.
Wider platform qualification remains open.

Two new Windows Debug gates passed 2/2 in 91.65 seconds on 2026-10-15:
`wio_vm_project_library_cli` and `wio_vm_project_record_policy`. They cover shared/
static hosts and bare modules, independent consumption of the packaged static
archive, relocated packages, Unicode paths and NUL results, no-build without
source/bytecode inputs, missing-file repair, image/native mismatch rejection,
failed record publication, path escape and the existing program-sidecar default.
The full older corpus and Linux/macOS were not rerun in this slice.

Functional artifact closure is complete within the focused platform matrix:
NI-011 is fixed, and four new gates passed on clean Windows Debug, Linux Release
and macOS Release builds (12/12). See
[qualification evidence](WIO_BACKEND_CLOSURE_QUALIFICATION.md). The agreed three
heavy optimization passes and release budgets remain; broad architecture/config
portability hardening remains on the roadmap.

Declared dependency roles, executable private-library cohorts, immutable retention,
and selected-generation fresh deployment are specified by the implemented
[distribution policy](WIO_NATIVE_DISTRIBUTION_POLICY.md); automatic dependency
discovery and live-generation garbage collection are deliberately not promised.

The distribution-policy slice ran only two new Windows Debug gates on 2026-10-15:
`wio_vm_artifact_cohort` and `wio_vm_executable_cohort`, 2/2 in 13.74 seconds.
These cover dependency roles/integrity, v1 compatibility, real private DLL calls,
Unicode deployment and project paths with ASCII build output, relocation,
source-independent execution, missing-file CLI repair and fresh packaging.
The initial emoji build-output failure was subsequently fixed and qualified by
the final matrix above. This earlier two-test result alone was not Linux/macOS,
Release or full older-corpus qualification.

Full SDK complex/nested/generic value parity, host ref/view/callback APIs,
complex async payloads and foreign task creation, application hosting, detailed
reflection/accessors and reload/capability wrappers are separate **v1 SDK kit
blockers**, not backend packaging blockers. The currently bounded shared/static
SDK adapters remain available and explicitly reject unsupported shapes.
The shared low-level ABI, native bridge and declared runtime safety rules still
belong to backend closure. See the
[SDK scope decision](WIO_SDK_EVOLUTION_PLAN.md#11-sdk-kit-versus-backend-milestone-2026-10-15).

VM project builds produce `.wiob` and either reuse the standard native producer
or build a project-specific producer, then package the executable or drive the
library wrapper build. Existing C++ backend executable/shared/static targets
remain unchanged.
