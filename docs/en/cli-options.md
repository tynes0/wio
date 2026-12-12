# Command options and compiler switches

These tables list the installed CLI option surface. Read [CLI workflows](cli.md) and [project settings](projects.md) for defaults, conflicts and manifest resolution. A spelling accepted by a parser does not waive a command-specific validation rule.

Direct compiler switches belong after a source filename. File commands forward supported compiler arguments; project commands use their own tables and manifest. In particular, --single-file ignores user imports and is not a replacement for checking a library in its project context.

## wio project new

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--help, -h` | Show this help menu. | — |
| `--force` | Generate into an existing directory. | — |
| `--template <value>` | Project template. | — |
| `--output-dir <value>` | Generated project parent directory. | — |
| `--verbose` | Show Wio tool invocation details on stderr. | — |
| `--color <value>` | Diagnostic color policy: auto, always, or never. | — |
| `--quiet, -q` | Suppress Wio progress; retain diagnostics and program output. | — |

## wio project describe

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--verbose` | Show Wio tool invocation details on stderr. | — |
| `--color <value>` | Diagnostic color policy: auto, always, or never. | — |
| `--quiet, -q` | Suppress Wio progress; retain diagnostics and program output. | — |
| `--cpp-backend <value>` | Select C++ generation input: wir (default) or legacy compatibility. | — |
| `--build-dir <value>` | Optional project build directory override. | — |
| `--help, -h` | Show this help menu. | — |
| `--vm-runner <value>` | Override the VM runner used for executable packaging. | — |
| `--backend-arg <value>` | Append one native C++ compiler argument (repeatable). | Yes |
| `--config <value>` | Optional project build configuration override. | — |
| `--project <value>` | Project directory or makewio manifest path. | — |

## wio project check

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--backend <value>` | Select project execution backend: native or vm. | — |
| `--verbose` | Show Wio tool invocation details on stderr. | — |
| `--color <value>` | Diagnostic color policy: auto, always, or never. | — |
| `--quiet, -q` | Suppress Wio progress; retain diagnostics and program output. | — |
| `--cpp-backend <value>` | Select C++ generation input: wir (default) or legacy compatibility. | — |
| `--build-dir <value>` | Optional project build directory override. | — |
| `--help, -h` | Show this help menu. | — |
| `--vm-runner <value>` | Override the VM runner used for executable packaging. | — |
| `--backend-arg <value>` | Append one native C++ compiler argument (repeatable). | Yes |
| `--no-builtin, -B` | Do not merge built-in Wio modules during analysis. | — |
| `--config <value>` | Optional project build configuration override. | — |
| `--project <value>` | Project directory or makewio manifest path. | — |

## wio project build

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--bytecode-output <value>` | Override the emitted .wiob output path. | — |
| `--ir-output <value>` | Override the emitted WIR output path. | — |
| `--emit-bytecode` | Emit a verified portable .wiob module. | — |
| `--vm-instruction-limit <value>` | VM executable instruction budget per invocation; 0 = unlimited (default). | — |
| `--no-builtin, -B` | Do not merge built-in Wio modules into the inspected program. | — |
| `--backend-arg <value>` | Append one native C++ compiler argument (repeatable). | Yes |
| `--vm-runner <value>` | Override the VM runner used for executable packaging. | — |
| `--cpp-backend <value>` | Select C++ generation input: wir (default) or legacy compatibility. | — |
| `--project <value>` | Project directory or makewio manifest path. | — |
| `--rebuild, --configure` | Force recompilation. | — |
| `--quiet, -q` | Suppress Wio progress; retain diagnostics and program output. | — |
| `--emit-typed-wir` | Emit analyzed Typed WIR and stop before lowering. | — |
| `--color <value>` | Diagnostic color policy: auto, always, or never. | — |
| `--emit-lowered-wir` | Emit canonical Lowered WIR and stop before backend code generation. | — |
| `--emit-cpp` | Keep generated C++ and stop before backend compilation. | — |
| `--verbose` | Show Wio tool invocation details on stderr. | — |
| `--config <value>` | Optional project build configuration override. | — |
| `--help, -h` | Show this help menu. | — |
| `--build-dir <value>` | Optional project build directory override. | — |
| `--backend <value>` | Select project execution backend: native or vm. | — |

## wio project run

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--arg <value>` | Append one application argument. | Yes |
| `--no-manifest-args` | Do not prepend manifest arguments. | — |
| `--cwd, --working-directory <value>` | Override the run working directory. | — |
| `--no-build` | Run existing project outputs. | — |
| `--vm-instruction-limit <value>` | VM executable instruction budget per invocation; 0 = unlimited (default). | — |
| `--backend-arg <value>` | Append one native C++ compiler argument (repeatable). | Yes |
| `--vm-runner <value>` | Override the VM runner used for executable packaging. | — |
| `--print-command` | Print the resolved invocation. | — |
| `--cpp-backend <value>` | Select C++ generation input: wir (default) or legacy compatibility. | — |
| `--project <value>` | Project directory or makewio manifest path. | — |
| `--rebuild, --configure` | Force recompilation. | — |
| `--quiet, -q` | Suppress Wio progress; retain diagnostics and program output. | — |
| `--color <value>` | Diagnostic color policy: auto, always, or never. | — |
| `--verbose` | Show Wio tool invocation details on stderr. | — |
| `--config <value>` | Optional project build configuration override. | — |
| `--help, -h` | Show this help menu. | — |
| `--build-dir <value>` | Optional project build directory override. | — |
| `--backend <value>` | Select project execution backend: native or vm. | — |

## wio project test

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--no-build` | Run existing test executables. | — |
| `--vm-runner <value>` | Override the VM runner used for executable packaging. | — |
| `--config <value>` | Optional project build configuration override. | — |
| `--help, -h` | Show this help menu. | — |
| `--build-dir <value>` | Optional project build directory override. | — |
| `--cpp-backend <value>` | Select C++ generation input: wir (default) or legacy compatibility. | — |
| `--project <value>` | Project directory or makewio manifest path. | — |
| `--rebuild, --configure` | Force recompilation. | — |
| `--quiet, -q` | Suppress Wio progress; retain diagnostics and program output. | — |
| `--color <value>` | Diagnostic color policy: auto, always, or never. | — |
| `--list` | List matching tests without running them. | — |
| `--verbose` | Show Wio tool invocation details on stderr. | — |
| `--backend-arg <value>` | Append one native C++ compiler argument (repeatable). | Yes |
| `--filter <value>` | Regex matched against project-relative test paths. | — |

## wio project package

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--no-build` | Package existing project outputs. | — |
| `--clean` | Replace an existing package directory. | — |
| `--vm-instruction-limit <value>` | VM executable instruction budget per invocation; 0 = unlimited (default). | — |
| `--backend-arg <value>` | Append one native C++ compiler argument (repeatable). | Yes |
| `--vm-runner <value>` | Override the VM runner used for executable packaging. | — |
| `--cpp-backend <value>` | Select C++ generation input: wir (default) or legacy compatibility. | — |
| `--project <value>` | Project directory or makewio manifest path. | — |
| `--rebuild, --configure` | Force recompilation. | — |
| `--quiet, -q` | Suppress Wio progress; retain diagnostics and program output. | — |
| `--color <value>` | Diagnostic color policy: auto, always, or never. | — |
| `--verbose` | Show Wio tool invocation details on stderr. | — |
| `--output-dir <value>` | Package parent directory. | — |
| `--config <value>` | Optional project build configuration override. | — |
| `--help, -h` | Show this help menu. | — |
| `--build-dir <value>` | Optional project build directory override. | — |
| `--backend <value>` | Select project execution backend: native or vm. | — |

## wio build

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--version` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--test` | Run ctest after a successful build. | — |
| `--configure` | Run CMake configure first. | — |
| `--config <value>` | Build or test configuration. | — |
| `-v` | Show the Wio version. | — |
| `--build-dir <value>` | CMake build directory for the Wio repository. | — |

## wio test

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--version` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--list` | List matching tests without executing them. | — |
| `--filter <value>` | Regex filter passed to ctest -R. | — |
| `--configure` | Run CMake configure first. | — |
| `--config <value>` | Build or test configuration. | — |
| `-v` | Show the Wio version. | — |
| `--build-dir <value>` | CMake build directory for the Wio repository. | — |

## wio bind new

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--version` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--output <value>` | Optional output .wio file override. | — |
| `-v` | Show the Wio version. | — |
| `--manifest <value>` | Path to the JSON binding manifest. | — |

## wio bind import

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `-v` | Show the Wio version. | — |
| `--version` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--prefer-flagset` | Treat imported enums as flagsets when possible. | — |
| `--header-include <value>` | Header path string to place inside using cpp::header(...). Defaults to the header file name. | — |
| `--output <value>` | Optional output .wio file override. | — |
| `--realm <value>` | Target Wio realm name for the generated bindings. | — |
| `--header <value>` | Path to the C/C++ header to import. | — |

## wio env print

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `-v` | Show the Wio version. | — |
| `--version` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--add-path` | Include the Wio bin directory in PATH. | — |
| `--shell <value>` | Shell syntax to emit: powershell, cmd, or sh. | — |
| `--wio-root <value>` | Optional explicit Wio toolchain root. | — |

## wio env setup

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--version` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--no-prompt` | Do not ask interactive questions. | — |
| `-v` | Show the Wio version. | — |
| `--set-user` | Persist the environment change for the current user. | — |
| `--add-path` | Include the Wio bin directory in PATH. | — |
| `--wio-root <value>` | Optional explicit Wio toolchain root. | — |

## wio env status

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `-v` | Show the Wio version. | — |
| `--version` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--wio-root <value>` | Optional explicit Wio toolchain root. | — |

## wio env remove

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--version` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--remove-path` | Also remove the Wio bin directory from PATH. | — |
| `--no-prompt` | Do not ask interactive questions. | — |
| `-v` | Show the Wio version. | — |
| `--set-user` | Persist the environment change for the current user. | — |
| `--shell <value>` | Shell syntax to emit for preview mode: powershell, cmd, or sh. | — |
| `--wio-root <value>` | Optional explicit Wio toolchain root. | — |

## wio env doctor

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `-v` | Show the Wio version. | — |
| `-h` | Show this help menu. | — |
| `--help` | Show this help menu. | — |
| `--version` | Show the Wio version. | — |
| `--backend-smoke` | Compile and run a tiny Wio backend probe. | — |
| `--wio-root <value>` | Optional explicit Wio toolchain root. | — |

## wio package

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `-v` | Show the Wio version. | — |
| `--generator <value>` | Optional CMake generator override. | — |
| `--visual-installer` | Build the Windows visual installer .exe when supported. | — |
| `--clean` | Replace previous package outputs. | — |
| `--inno-compiler <value>` | Optional path to ISCC.exe used for the Windows visual installer. | — |
| `--no-visual-installer` | Skip building the Windows visual installer .exe. | — |
| `--no-zip` | Skip creating the .zip archive. | — |
| `--build-dir <value>` | Repo build directory used to configure and stage the package. | — |
| `--config <value>` | Build configuration used for the package. | — |
| `--output-dir <value>` | Directory where the versioned package folder will be written. | — |
| `--help` | Show this help menu. | — |
| `-h` | Show this help menu. | — |
| `--version-suffix <value>` | Optional suffix appended to the package name. | — |
| `--version` | Show the Wio version. | — |

## wio perf smoke

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--version, -v` | Show the Wio version. | — |
| `--help, -h` | Show this help menu. | — |
| `--keep-scratch` | Keep the scratch directory after success. | — |
| `--scratch-dir <value>` | Scratch directory for generated performance inputs. | — |
| `--iterations <value>` | How many times each scenario should be measured. | — |

## wio migrate attributes

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--check` | Report legacy syntax without modifying source. | — |
| `--write` | Rewrite supported legacy syntax in place; review the diff. | — |

## wio migrate applications

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--check` | Report legacy syntax without modifying source. | — |
| `--write` | Rewrite supported legacy syntax in place; review the diff. | — |

## wio file run

Uses the [file-command syntax](cli.md) and supported compiler arguments below.

## wio file check

Uses the [file-command syntax](cli.md) and supported compiler arguments below.

## wio file tokens

Uses the [file-command syntax](cli.md) and supported compiler arguments below.

## wio file ast

Uses the [file-command syntax](cli.md) and supported compiler arguments below.

## wio file typed-wir

Uses the [file-command syntax](cli.md) and supported compiler arguments below.

## wio file lowered-wir

Uses the [file-command syntax](cli.md) and supported compiler arguments below.

## wio file bytecode

Uses the [file-command syntax](cli.md) and supported compiler arguments below.

## wio file disassemble

Uses the [file-command syntax](cli.md) and supported compiler arguments below.

## Direct compiler options

| Option | Meaning | Repeatable |
| --- | --- | --- |
| `--backend-arg <value>` | Passes an extra raw argument to the backend C++ compiler. | Yes |
| `--bytecode-output <value>` | Overrides the .wiob output path used by --emit-bytecode. | — |
| `--bytecode-sidecar <value>` | Emits a verified .wiob module beside a native thunk library from the same Lowered WIR. | — |
| `--bytecode-sidecar-kind <value>` | Selects the paired bytecode contract: program (default) or library. | — |
| `--cpp-backend <value>` | Selects C++ generation input: wir (default) or legacy (compatibility). | — |
| `--disassemble-bytecode` | Validates and prints a portable .wiob module instead of compiling source. | — |
| `-d, --dry-run` | Builds the AST but does not execute the program. | — |
| `--emit-bytecode` | Generates a verified portable .wiob module and stops before native compilation. | — |
| `--emit-cpp` | Generates <file>.wio.cpp, keeps it on disk, and stops before native backend compilation. | — |
| `--emit-lowered-wir` | Generates canonical Lowered WIR and stops before backend code generation. | — |
| `--emit-typed-wir` | Generates analyzed Typed WIR and stops before backend lowering. | — |
| `--help, -h` | Show this help menu. | — |
| `--include-dir <value>` | Adds an extra include directory for the backend C++ compiler. | Yes |
| `--intermediate-dir <value>` | Overrides the directory used for non-emitted generated backend intermediates. | — |
| `--ir-output <value>` | Overrides the output path used by --emit-typed-wir or --emit-lowered-wir. | — |
| `--link-dir <value>` | Adds an extra library search directory for the backend C++ compiler. | Yes |
| `--link-lib <value>` | Adds an extra library or library file for the backend C++ linker. | Yes |
| `--module-dir <value>` | Adds an extra Wio module search directory for user imports. | Yes |
| `--native-adapter-cache <value>` | Enables validated project-local native adapter reuse with a private build cohort. | — |
| `--native-adapter-rebuild` | Bypasses native adapter lookup and refreshes a valid cache entry after rebuilding. | — |
| `--native-bridge-only` | Emits only native bridge dependencies; requires --bytecode-sidecar. | — |
| `--native-cohort-output <value>` | Fresh private directory for the paired producer/bytecode and request receipt. | — |
| `--native-dependencies-output <value>` | Records native bridge file/toolchain dependencies without enabling cache reuse. | — |
| `--native-requirements-output <value>` | Writes a native bridge requirements identity report; this does not enable cache reuse. | — |
| `-B, --no-builtin` | Wio built-in library imports are ignored. | — |
| `-o <value>, --output <value>` | Overrides the backend output path. | — |
| `--package-dependency <value>` | Declares OWNER=DEPENDENCY in the source graph; OWNER '.' denotes the root consumer. | Yes |
| `--package-export <value>` | Exports NAME=SUBMODULE from its package source root (slash-separated). | Yes |
| `--package-facade <value>` | Binds NAME=FACADE_FILE for a source package; normally supplied by the project CLI. | Yes |
| `--package-project <value>` | Identifies the registered source package owning the current project. | — |
| `--package-source <value>` | Binds NAME=SOURCE_ROOT in an explicit source-package import context. | Yes |
| `--profile-compiler <value>` | Writes a Chrome/Perfetto compiler phase trace to the selected JSON file. | — |
| `-r, --run` | Compiles and then runs the output executable. | — |
| `--run-arg <value>` | Adds a runtime argument when --run launches the output executable. | Yes |
| `-a, --show-ast` | Shows AST. | — |
| `--show-backend-info` | Prints the resolved backend toolchain, paths, and normalized inputs. | — |
| `-t, --show-tokens` | Shows tokens. | — |
| `-S, --single-file` | Imports are ignored (Built-in imports are not). It is treated as a single file. | — |
| `--target <value>` | Selects backend output kind: exe, static, or shared. | — |
| `--version, -v` | Show version. | — |
| `-w, --warn-as-error` | Treat all warnings as errors. | — |

## Defaults and validation

The project manifest supplies configuration, entry, output and native dependencies. Explicit overrides take precedence only where the command accepts them. Select one emission mode; --run requires an executable. --native-bridge-only requires a paired bytecode sidecar and shared target. Repeated backend/include/link arguments are individual argv items, not shell command strings. --dry-run is an inspection/build mode; use file check/project check for the analysis-only contract. Native adapter internals are advanced build controls, not a promise that an arbitrary stale DLL can be reused.
