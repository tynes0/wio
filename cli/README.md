# Wio Self-Hosted CLI

This directory is the staged replacement for the native C++ command-line
frontend.

- `main.wio` owns commands that have moved to Wio.
- `vendor/argonaut.wio` is the bootstrap-compatible Argonaut-Wio surface.
- the native `wio` executable remains the stage-0 source compiler and companion
  launcher.
- `--compiler-version` is a private bootstrap entry point, not a public command.

Migration is command-by-command. A command is routed through this frontend
only after parity tests cover its public argument surface. Its native business
logic may then be replaced independently.

Current ownership:

- the complete `project new/describe/build/run/test/package` family and the
  `wio run` shorthand are fully Wio-owned;
- `file run/check/tokens/ast`, repository `build/test`, `dev build/test`, and
  `perf smoke` are fully Wio-owned;
- global help/version routing, nested help rewriting, and typo suggestions are
  fully Wio-owned;
- the complete `env print/setup/status/remove/doctor` family is Wio-owned,
  backed by reusable `std::environment` process/user/PATH APIs;
- `bind new/import`, including JSON-manifest generation and C/C++ header
  importing, is fully Wio-owned;
- release `package`, including distribution staging, portable backend copying,
  metadata, archives, and installer orchestration, is fully Wio-owned;
- raw Wio compilation is deliberately delegated to the native stage-0
  compiler.

## Daily command contracts

Discovery is nearest-ancestor only when PROJECT/`--project` is omitted. Explicit
directories are strict and ambiguous manifests require an exact file. JSON
manifests are detected but require conversion. Configuration precedence is
CLI, `build.config`, `toolchain.config`, then Debug.

Library file checks do not require Entry and inherit a manifest's frontend
paths only for owned sources. CMake and the PowerShell compatibility wrapper
call the existing CLI; neither bootstraps the compiler implicitly.

Wio diagnostics/progress use stderr; help, JSON, dumps and application payload
use stdout. Usage errors exit 2, operational failures 1, successful commands 0;
launched applications retain their exit status. Leading `--quiet`, `--verbose`,
`--color auto|always|never` and `--no-color` configure CLI presentation. Project
commands also accept quiet/verbose/color among their options. Quiet does not
discard warnings, unknown external-tool output or application output. Raw
compiler/file-run modes inherit child streams rather than capturing/recoloring
application output; presentation policy does not rewrite their payload.
