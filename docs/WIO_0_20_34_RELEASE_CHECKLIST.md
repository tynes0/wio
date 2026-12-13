# Wio 0.20.34 — package-owned native composition

Implementation/qualification record, not a full-suite or publication claim.
The owner authorized PR/main merge and release after scoped qualification.

## Implementation boundary

- Wio `project_native_inputs.wio` owns canonical manifest-relative include,
  source, library and VM provider/runtime inputs. Declaration/schema binding
  stays in `project_schema.wio`; no C++ manifest parser was added.
- Typed `NativeSettings` constrains platform, architecture, compiler family,
  exact target triple, configuration and selected backend. A read-only driver
  query uses the same compiler selected by the native build path; it does not
  compile C++, parse Wio or create outputs. Target-changing package/consumer
  switches are outside this host-toolchain composition contract.
- Source-package diamonds contribute sources once. Libraries follow dependent
  users before dependencies in a deterministic topological order. Package entry,
  build config, host and run settings do not leak into a consumer.
- Package backend arguments are bounded self-contained producer requirements,
  not consumer-relative path fragments. Macro, C++ standard, optimization and
  supported positive/negative feature conflicts are explicit diagnostics.
- The effective native closure is content-hashed once, including owner project
  auto-discovered inputs, headers with arbitrary include extensions, sources,
  explicit archives and library-directory contents. Actual native adapter cache
  dependencies/flags/toolchain/binding-surface validation remains authoritative.
  Wio-only body edits can reuse both generated adapter C++ and binary.
- VM providers/runtime libraries retain existing meanings and are resolved in
  their owner's context. Only selected VM inputs must exist and are composed.
  Native-only builds do not require unused VM libraries. No arbitrary DLL-to-VM
  ABI conversion, registry fetch or mixed-ABI producer is introduced.
- Native inputs/output overlap is rejected before mutation. Native static
  dependencies reach an enabled C++ host in link order. Native host linking now
  stages a unique executable and atomically replaces it only after success;
  cleanup removes the request-owned staging file on failure.
- Describe exposes selected backend and effective `nativeInputs`; check remains
  non-mutating and IR emission must not start native compilation/linking.
- Window/Graphics sibling manifests migrate to real package dependencies rather
  than copied source/include/link lists. Their independent versions are retained;
  their existing native implementations and third-party sources are preserved.
  Graphics gains an in-root facade without deleting its legacy source shim.
- SDK product metadata aligns to 0.20.34; ABI 2/descriptor 11 remain unchanged.

## Development receipts

- [x] Wio CLI analysis passes with the new typed input/requirement helpers.
- [x] Initial corrected native-package baseline: 12/12 VM-first scenarios pass
  in 118.564s, including content edits, flags, direct ownership, relocation,
  output protection and adapter reuse. This is not final production qualification.
- [x] Real Window desktop and Graphics Triangle manifests pass package-aware
  check using the development VM CLI. The GLFW setup script verifies its pinned
  3.4 archive/member hashes. Both actual Windows desktop/OpenGL VM smoke runs
  succeed (`WioWindow smoke: OK`, `WioGraphics: OK`). This is not cross-platform
  desktop/GPU qualification.
- [x] Additional development cases: matching read-only target constraints,
  dependency-ordered prebuilt archives with preserved-mtime edits and unused
  VM-only libraries pass. IR fixture correction is qualified separately below.
- [x] Expanded VM-development run: 17 discovered, 16 passed and the one
  native-only static SDK-host case explicitly skipped, in 141.764s. Corrected
  Typed/Lowered WIR and bytecode emission stops before native compilation.
- [x] Native static SDK-host final scenario through the development CLI passes
  in 10.445s, including failed-host preservation and request-owned staging
  cleanup. This is not yet a receipt for the rebuilt shipped CLI.
- [x] Two further cases pass in 18.905s: conflicting non-macro producer
  requirements and preserved-mtime edits to owner auto-discovered native sources.
- Earlier failures remain in ignored artifacts/reproducers: a path-separator
  assertion and missing ToString import in the first synthetic fixture; a
  concurrent SDK version bump correctly rejected by the native dependency
  stability guard; a Windows linker permission denial when the development CLI
  still had the producer executable running; and an IR test using --ir-output
  instead of the required --bytecode-output for bytecode emission. No dependency
  check was weakened to hide these failed invocations.

## Final gates (fill with actual receipts, never infer passes)

The first 20-gate local run passed 18; it failed the test-owned Windows fixture
rename and the timestamp-only native host freshness check. The original CI at
`87b543f4` passes all 20 gates on Ubuntu and Intel macOS. Windows fails its native
host gate because GNU ld cannot open the Unicode/long output path. These failed
runs are preserved, not counted as green. A small native C++ probe confirms that
the failed local source/executable, written 557ms apart, have identical MinGW
`last_write_time` counts. Host freshness now checks content/argv/artifact receipts;
the existing short ASCII aliases cover compiler/source/include/library/staging
paths. The strengthened host regression preserves source mtime, checks warm reuse
and deliberately fails at link time (not merely at C++ parsing), preserving the
old executable. It passes VM-development orchestration in 13.197s. Final native
gates below still require the rebuilt CLI. Unaffected evidence retains source
and platform identity; this correction does not require another full suite.

- [x] Rebuilt production CLI correction gates: 2/2 in 721.31s, with the 19-case
  VM group (18 pass, one explicit native-only host skip) and all six native
  archive/SDK-host final cases passing. Combined with the 18 unaffected passes
  at the baseline, the reviewed 20-gate closure is qualified; this is not a full
  suite and the failed first run is not described as a 20/20 pass.
- [x] Source `6c67b83252ecf3cece74b931b8492fa7b81a2b0c` passes all six scoped
  native correction CTests on Windows/Ubuntu/Intel macOS in 341s/217s/368s:
  [correction run](https://github.com/tynes0/wio/actions/runs/49051357453).
  Unaffected baseline gates/standalone consumers retain their original source
  and platform identity from the full 20-gate matrix. macOS keeps safe bypass.
- [x] Fresh isolated installed toolchain: 19-case VM input suite, 18 passed and
  one explicitly reserved native-only case skipped, 408.137s. Six installed
  native final cases and real native desktop acceptance are recorded next.
- [x] Isolated installed native input acceptance: all 6 cases pass in 313.240s,
  including archive edits, failed native compilation, SDK static host warm reuse,
  preserved-mtime failed host linking and cleanup. Both Window and Graphics pass
  real Windows native and VM smoke runs using that installed toolchain.
- [x] Installed Graphics VM project packaging succeeds. Its deployed folder is
  moved to a different Unicode/spaced directory and runs from an unrelated CWD,
  with WIO_ROOT deliberately pointing to a nonexistent toolchain; `WioGraphics: OK`.
- [x] EN/TR guides and CLI snapshot: 28 forms/111 reviewed descriptions. Version
  tool checks 76 files with zero drift; local web 52 tests pass and VSIX package
  33 pass/9 opt-in skips, with Windows/Ubuntu extension CI green. Immutable web
  documentation pin is 6c67b832. No new IDE features or SDK ABI changes.
- [ ] Final ZIP/staged/installed hashes, protected distribution scans and assets.
- [ ] PR → main, tag, public release, companion deploy/download checks.
- [ ] Core branch retention: main plus 0.20.30–0.20.34, only after unique-work
  and active-worktree audit. Preserve historical worktrees and saved stashes.

No full suite, heavy optimization benchmark, universal graphics/platform support
or new SDK binary-package ABI is claimed. Final publication/security receipts
belong to the published release notes after this checklist is frozen.

The final ZIP/staged/installed 4,330 file hashes match exactly, as do the six
critical production binaries. Development VM CLI artifacts are not shipped.
The Windows package is isolated; user installation/environment settings are not
changed. Final installer/scanner/publication outcomes belong to release notes.
