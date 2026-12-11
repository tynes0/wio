# Command line reference

Run `wio` or `wio --help` for the command overview. `wio help COMMAND SUBCOMMAND`
and `--help` on a command show its accepted options. The CLI distinguishes source
analysis, compiler development, project builds and distribution packaging.
The [complete option tables](cli-options.md) list every captured command form
and direct compiler switch with its current description.

## Files

| Command | Purpose |
| --- | --- |
| `wio file check FILE` | Analyze a source without executing it |
| `wio file run FILE -- ARGS` | Build/run a file and pass application arguments |
| `wio file tokens FILE` | Inspect lexical tokens |
| `wio file ast FILE` | Inspect parsed syntax |
| `wio file typed-wir FILE` | Emit/inspect Typed WIR |
| `wio file lowered-wir FILE` | Emit/inspect Lowered WIR |
| `wio file bytecode FILE` | Emit bytecode |
| `wio file disassemble FILE` | Inspect a bytecode artifact |

A library file need not define Entry: standalone `file check` uses a library
target by default. Owned project sources inherit manifest frontend paths;
`--target exe` explicitly requires Entry. Project entry checks retain the
manifest target. See [discovery and path rules](projects.md#discovery-and-explicit-overrides).

## Projects

<a id="project-check"></a>

| Command | Purpose |
| --- | --- |
| `wio project new NAME` | Create a selected template |
| `wio project describe` | Inspect resolved project settings and reports |
| `wio project check` | Manifest-aware frontend analysis only |
| `wio project build` | Explicit WIR/backend/native/host build as required |
| `wio project run` | Build and run the executable or configured host |
| `wio project test` | Run the project's configured tests |
| `wio project package` | Stage deployable project outputs |

Commands discover `wio.makewio` in the current directory or ancestors. Use
`--project PATH` for an explicit directory/manifest. `--backend native|vm` chooses
execution; `--config Debug|Release` chooses configuration. `--no-build` requires
existing runnable artifacts; it does not prove they match edited source inputs.
`--rebuild` bypasses relevant build reuse. Check does not accept build/run-only
options or create/alter build artifacts.

```sh
wio project check --project ./app
wio project run --project ./app --backend vm -- --verbose
wio project build --config Release --emit-cpp
```

## Toolchain and contributor commands

| Family | Purpose |
| --- | --- |
| `wio build` | Configure/build the Wio toolchain source checkout |
| `wio test` | Run/list/filter the toolchain's tests |
| `wio bind new` | Create a binding manifest/output |
| `wio bind import` | Import supported declarations from a header |
| `wio env print` | Print shell-specific environment commands |
| `wio env setup` / `remove` | Apply/remove requested environment setup |
| `wio env status` / `doctor` | Diagnose toolchain discovery and setup |
| `wio package` | Package the toolchain distribution, not an arbitrary app |
| `wio perf smoke` | Run a development performance smoke workload |
| `wio migrate attributes` | Check/write supported attribute migration |
| `wio migrate applications` | Check/write supported application migration |

Keep `wio build` (compiler repository) distinct from `wio project build` (your
application). The first `--` separates program arguments. Quotes belong to your
shell; use argument lists rather than string-concatenated shell commands when
launching Wio from an editor or build system.

## Diagnostics and exit status

Wio-owned diagnostics and progress go to stderr. Help, JSON descriptions,
source/IR dumps and application payload go to stdout. Successful commands exit
0, CLI usage errors 2, and operational failures 1. Launched application exit
codes pass through unchanged. Analysis-only success does not verify C++
templates or linker inputs. Use `project describe` and [troubleshooting](troubleshooting.md)
to distinguish frontend errors, native build failures and VM runtime failures.

Leading `--quiet`/`-q`, `--verbose`, `--color auto|always|never` apply CLI
presentation policy; project commands also accept them among project options.
Leading `--no-color` aliases `--color never`. Quiet and verbose conflict.
Auto color respects `NO_COLOR` and redirected stderr; explicit always overrides
that auto policy. Quiet suppresses known Wio progress, not diagnostics,
unclassified external-tool output or application I/O. Verbose reports tool path,
argument count and CWD without echoing potentially sensitive argument values.
Raw compiler/file-run children inherit streams: CLI color/quiet does not
capture, recolor or discard their dumps/application payload.

The CMake project adapter and `scripts/Invoke-WioProject.ps1` require a built
or installed CLI. Neither implicitly rebuilds/bootstrap the compiler.

## Run arguments and artifact inspection

`wio run` is shorthand for `wio project run`. Run arguments are assembled from
manifest `run.args`, repeated `--arg VALUE`, then arguments after `--`.
`--no-manifest-args` drops the first group; `--cwd DIR` overrides the working
directory; `--print-command` shows the resolved launch. Application exit status
is returned unchanged.

`project build --emit-cpp` preserves generated C++ and stops before C++/host
compilation. `--emit-typed-wir` and `--emit-lowered-wir` stop at their IR stage;
`--ir-output FILE` selects a path. Select only one emission mode. These are
explicit build diagnostics, not effects of analysis-only check.

`project test --list` lists tests; `--filter REGEX` selects project-relative test
paths. Every test is its own executable with manifest native/import settings.
`project package --output-dir DIR` stages a distribution; an existing package
is preserved unless `--clean` is supplied. Use a dedicated output directory.

## VM policy options

Executable projects default to unlimited instruction execution. Use
`--vm-instruction-limit N` with `--backend vm`, or `[vm] instructionLimit = N`.
N is a decimal unsigned 64-bit value; zero explicitly disables the quota.
The policy travels with the packaged image. `--no-build` rejects mismatched
policy instead of silently running an older image. Libraries leave policy to
their host. Direct embedding `MachineOptions` retains its bounded default.

```sh
wio project run --backend vm --vm-instruction-limit 50000000
wio-vm app.wiob --instruction-limit 50000000 -- --application-argument
```

The quota spans calls and coroutine resumes in one execution state. WVM1008
reports exhaustion, not a compile error or a wall-clock/native-call timeout.

## Environment and source migrations

`env print --wio-root PATH --shell powershell --add-path` previews commands;
`env setup --set-user --add-path` changes requested user settings. Status/doctor
are diagnostic. Open a new terminal after persistent environment changes.
`env remove --set-user --remove-path` removes Wio's requested registration.

`migrate attributes PATH --check` reports legacy attachments and exits 1 when
found. `--write` applies supported source-aware changes, preserving strings and
comments. Review a diff: postfix constructs and schedule/resource rewrites can
need context. `migrate applications` deliberately leaves schedules it cannot
express with equivalent semantics. A successful migration is not a build test.

For compiler profiling, direct compilation accepts `--profile-compiler FILE`.
It records opt-in phase timing in Chrome/Perfetto trace format; ordinary builds
do not create profiler files. `--show-backend-info --dry-run` inspects resolved
native toolchain inputs without executing the backend.
