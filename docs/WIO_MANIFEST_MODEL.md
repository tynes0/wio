# makewio parser and typed input model

Parser and schema contract for **0.20.32**. The parser and schema are Wio source,
not a C++ manifest implementation or an external TOML dependency. Release
qualification and publication receipts are recorded separately in
[the release checklist](WIO_0_20_32_RELEASE_CHECKLIST.md).

## Stages and ownership

1. `cli/makewio_parser.wio`: `Makewio::Parse(source, file)` produces a
   `Result<Document>`. Syntax values have distinct String/Bare/Boolean/Integer/
   StringArray tags and start/end byte offsets, line and byte-column positions.
   Section locations are retained. This layer performs no filesystem/build work.
2. `cli/project_schema.wio`: `Makewio::ParseProject` validates supported fields
   and produces `Result<ProjectManifest>`. Named typed section components expose
   fields such as `manifest.wio.entry: Setting<string>`, `manifest.host.enabled:
   Setting<bool>` and `manifest.vm.instructionLimit: Setting<u64>`. Dependencies
   are typed `DependencyManifest[]` records. `Setting<T>` preserves absent versus
   explicitly empty values; `Makewio::Or(setting, fallback)` requires a matching
   fallback type. Private typed stores belong only to schema binding. Project
   resolution no longer looks up string keys or reparses string/array/bool values.
   Original syntax/locations remain available for diagnostics.
3. `cli/project_manifest.wio`: reads the selected file with Result-based I/O,
   obtains the validated model, then resolves package metadata, filesystem paths,
   defaults and command-line overrides into the existing typed `ProjectInfo`.
   Missing fields may use defaults; invalid present fields do not use defaults.

The schema's field list is intentionally explicit. Adding a new project feature
requires a schema entry and its semantic resolver/test, not ad-hoc string parsing
at every call site. Graph resolution lives separately in `project_package_graph.wio`;
native input/requirement binding lives in `project_native_inputs.wio`. Typed
`NativeSettings` arrays cover platform, architecture, compiler family, exact
target triple, configuration and backend constraints. Path/graph/toolchain work
belongs to resolution, never to the syntax parser or schema binder.

## Syntax contract

makewio is a deliberately bounded configuration grammar, **not full TOML**.

- UTF-8 with optional leading BOM; LF, CRLF and CR are recognized. Offsets refer
  to the original bytes, including a BOM/CRLF; diagnostic columns count bytes.
- Bare dotted keys/sections accept ASCII letters, digits, `_` and `-`, with
  optional horizontal whitespace around dots. Empty segments are rejected.
- Double-quoted strings decode `\"`, `\\`, `\n`, `\r`, `\t`, `\b`, `\f`,
  four-digit `\u` and eight-digit `\U` Unicode scalar escapes. Invalid escapes,
  unpaired surrogates, out-of-range scalars and unterminated strings fail.
- Single-quoted strings are literal, useful for Windows paths. Quoted punctuation
  including `,`, `=`, `#`, `//` and brackets remains part of the value.
- Arrays contain quoted strings. Empty arrays, empty elements, multiple lines,
  comments and one trailing comma are supported. A missing comma/closing bracket,
  nested arrays or non-string element is an explicit error, never a partial parse.
- `#` and `//` introduce comments outside strings. `//` is retained for makewio
  compatibility, rather than being advertised as TOML syntax.
- Legacy unquoted simple string tokens and boolean spellings `1/0`, `yes/no`,
  `on/off` remain supported. Unknown boolean words no longer become false.
- Integer fields accept checked unsigned decimal values, including the full
  `u64` range. Quoted decimal instruction limits remain compatible. Unsupported
  `schemaVersion`, overflow, sign, exponent and other non-decimal forms fail.
- Unknown fields/sections, duplicate keys/explicit sections, value/table path
  collisions and dependency sections missing `path` fail with source locations.
- The parser is non-recursive, with an 8 MiB source limit and 65,536 key/array
  element limits. It returns an error; it does not panic or start a build.

Quoted keys, multiline string literals, inline tables, arrays of tables, general
numeric/date/time types, interpolation and environment expansion are not part of
this grammar. Unsupported syntax must not be silently treated as supported TOML.

## Verification surface

`tests/cli_makewio_parser_run.wio` is the parser/model contract written in Wio,
used by both VM and native. `tests/cli/manifest_parser.py` only orchestrates those
programs and CLI/file fixtures: multiline argument forwarding, invalid manifests
stopping before build outputs, and existing repository manifests. Failed fixtures
are preserved. The test registrations are impact-labelled `manifest;cli;packages`.

Dependency records also carry optional `Setting<string> version` requirements.
Only path keys create dependency records, so an added version does not duplicate
the edge. Missing paths fail for dotted keys as well as explicit sections.
The Wio graph layer checks exact SemVer requirements and canonical graph identity;
it does not infer registry ranges. See [source packages](en/source-packages.md).
