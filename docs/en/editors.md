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
