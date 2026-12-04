# Build a C++ library and Wio SDK host

This complete project calls C++ from Wio, then calls the exported Wio function
from a C++ host. It uses a native POD component, read/write extensions, a shared
module and canonical SDK values. It has no third-party library dependency.

The copyable project is [Interop Lab](../reference/projects/interop-lab/wio.makewio).
Copy its whole directory, not only module.wio. The directory contains:

```text
interop-lab/
  wio.makewio
  native/include/lab.h
  native/src/lab.cpp
  wio/module.wio
  host/main.cpp
```

## Define the foreign layout

```cpp
#pragma once
#include <cstdint>

namespace lab
{
    struct Reading
    {
        std::int32_t value;
    };

    void Add(Reading& reading, std::int32_t amount);
    std::int32_t Read(const Reading& reading);
}
```

lab.cpp adds to value and returns it respectively. The Wio declaration must
match this concrete native layout. A similarly shaped ordinary component is
not automatically lab::Reading. Do not replace it with a nontrivial C++ class
without reviewing the [native boundary](native.md).

## Bind the component and free functions

The following is the project's module, not a standalone executable. Its native
header/source settings come from wio.makewio; it intentionally has no Entry.

```wio
using cpp::header("lab.h");

[Native, CppName(lab::Reading)]
component Reading {
    public value: i32;
}

extension ReadingOperations for Reading {
    [Native, CppName(lab::Add)]
    public ref fn Add(amount: i32);

    [Native, CppName(lab::Read)]
    public view fn Read() -> i32;
}

[Export]
fn Compute(input: i32) -> i32 {
    mut reading = Reading(input);
    reading.Add(2);
    return reading.Read();
}

[Export]
fn Greeting() -> string {
    return "C++ -> Wio -> SDK -> C++";
}
```

The ref receiver maps to Reading& and can mutate the same reading. The view
receiver maps to const Reading&. No object identity or virtual table is added.
Export publishes the Wio function through the module contract; it does not
turn the C++ function into a Wio SDK export by itself.

## Configure the two compiler boundaries

The manifest sets `wio.target = "shared"`, `wio.includeDirs = ["native/include"]`
and `wio.nativeSources = ["native/src/lab.cpp"]`. It enables a host with
`host.sources = ["host/main.cpp"]`. `run.passLibraryPath = true` supplies the
built module path as the host's first argument. The project command supplies
the SDK include directory; the host uses C++20.

An include directory locates declarations; nativeSources compiles definitions;
linkLibraries names already-built libraries. Setting only an include directory
does not satisfy unresolved linker symbols. Host compiler settings and Wio
native settings are distinct. Use a compiler compatible with the installed Wio
toolchain; Windows MSVC .lib and MinGW .a are not interchangeable by renaming.

## Invoke from the host

```cpp
auto module = wio::sdk::NativeModule::open(modulePath);
module.start();
std::array arguments{wio::sdk::NativeValue::integer(40)};
auto answer = module.invoke("Compute", arguments);
auto greeting = module.invoke("Greeting");
```

The complete host includes wio_native_sdk.h, array and iostream and catches
std::exception. It checks the integer result and exits nonzero on failure.
NativeValue owns its returned wire; keep it alive while inspecting its data.
Do not memcpy a managed Wio string into std::string or call a guessed mangled
C++ symbol. Read [SDK ownership](sdk-values.md) for borrows and code pins.

## Check, build and run

From the copied directory:

```sh
wio project describe
wio project check
wio project run --backend native
```

Expected application output is `C++ -> Wio -> SDK -> C++`, then `42`, and exit 0.
Build progress messages are not part of the application's output contract.
Check validates Wio declarations/context; it does not compile the C++ header body
or link the host. Run performs those steps. The manifest is the same source of
truth for terminal and editor use.

## VM and deployment boundaries

The VM executes Wio as bytecode and still needs a compiled producer for these
foreign calls. A Wio-only edit should reuse compatible native adapters; changing
lab.h/lab.cpp, native layout or flags invalidates that reuse. Shared/static VM
hosting also needs compatible installed WioVmRuntime CMake support. Native
success alone is not a VM-host qualification result.

Keep exact producers/runtime dependencies with the packaged module, and load
by the supplied path rather than CWD assumptions. For ordinary native resource
wrappers, pair acquire/release and callback registration/unregistration explicitly.
Do not start threads and wait for them from foreign C++ Windows DLL loader-time
globals. Wio globals in full shared producers use the updated SDK's post-load
lease instead. See [SDK hosting](sdk-hosting.md) for initialization, teardown,
session/static/task and reload contracts.
