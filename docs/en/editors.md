# Editors and debugging

An editor client should reuse Wio's project and frontend contracts rather than
implement another language. File highlighting, analysis, build/run commands and
debugging are distinct capabilities; a matching extension version does not mean
all four are complete.

## VS Code

Install the VSIX supplied with the release and select the intended Wio executable.
Project analysis must discover the manifest and use `wio project check`; it must
not run a full native build on every save. Standalone library checking must not
invent an executable Entry requirement. An explicit build/run command still
uses the manifest's native includes, sources, libraries and host configuration.

## Rider, CLion and Visual Studio *

The v1 editor plan prioritizes Rider readability and project commands, verifies
the shared JetBrains core in CLion, then supplies Visual Studio integration.
Lexical highlighting, brace matching, folding, indentation and commands can ship
before semantic completion. Do not advertise unshipped clients as downloadable;
the tool installation page identifies actual packages.

## Reusable frontend foundation

The compiler and source-based C++ tools can share `wio::frontend::AnalysisSession`
from `wio/frontend/session.h`, linked through `wio::frontend`. Source, diagnostics,
lexer, semantic model, AST, parser and semantic passes have distinct CMake targets.
`WIO_FRONTEND_ONLY=ON` builds these without the driver, WIR, bytecode, VM or native
runtime; it does not need a generated-code backend toolchain.

Use a fresh session for each analysis. A result retains the AST, analyzer symbols
and type storage together. `result.activate()` temporarily restores its context
for later compiler stages. Independent sessions have isolated diagnostic policy
and thread-local activation; one session/AST is not a concurrently mutable workspace.

```cpp
#include <wio/frontend/session.h>

int main()
{
    auto result = wio::frontend::analyzeSource(
        "fn Entry() -> i32 { return 42; }", "example.wio");
    return result.succeeded() ? 0 : 1;
}
```

`analyzeSource` is a standalone-source convenience API, not project discovery:
the caller supplies an already resolved/merged import closure to `analyze` for
multi-file/std projects. The CLI keeps its manifest/import handling and uses the
same semantic API. Native declarations are analyzed, but this API does not
compile or validate C++ header bodies. This source-tree C++ API is not an installed
frontend SDK or an LSP server.

## Shared language service *

The production service shares lexer/parser/name/type analysis with the compiler.
It supplies diagnostics, completion, signature help, hover, navigation, references,
rename, semantic tokens and code actions without C++ compilation on save.
Persistent/incremental workspace analysis and client protocol negotiation are
separate work from the existing one-shot `check` command.

## Debugging *

Native Debug builds can use native debugger infrastructure, but pleasant Wio
breakpoints, stepping, locals, source mapping and mixed native frames require
integration. VM debugging needs its own runtime hooks, stack/source locations
and variable views. Debug information and backend selection are independent;
there is no promise that selecting Debug silently changes the backend.

## Formatter and diagnostics *

The formatter follows the agreed language/std style rather than changing meaning.
Diagnostics need stable codes, source spans, notes and useful fixes. The full
uniform diagnostic catalog/logger migration is not implied by the currently
available [code reference](diagnostics.md).

## Diagnose an editor versus terminal mismatch

First run `wio --version` and `wio project check --project PATH` in a terminal.
Point the client at that same executable; the VS Code setting is wio.executable.
Open the folder containing the manifest rather than only a detached source file.
Use Wio: Check Current File, Build Project, Run Project, Show Backend Information
and Show Output to distinguish analysis, native build and launch failures.

If terminal succeeds but the editor fails, compare executable version, project
path, CWD, imported files, native include settings and arguments. Do not duplicate
manifest include paths in every file to work around wrong project discovery.
A diagnostics-on-save check should not compile native code; explicitly building
still can. Keep a library file in its library/project target context rather than
adding a fake Entry merely to silence an editor's wrong invocation.

Rider/CLion/Visual Studio clients and full Wio-aware debugging remain `*` until
actually shipped. Native Debug/Release is independent of native/VM backend;
build Debug explicitly when inspecting native frames. Generated C++ is useful
for backend diagnosis, but it is not a replacement for source-level Wio stepping.
