# Troubleshooting

Start with the exact command, working directory, `wio --version`, selected
executable path, manifest and backend/configuration. A source checkout, installed
compiler and old SDK on PATH can describe different toolchains.

## Project checks fail while run works

Use `wio project check --project PATH`, not standalone checking with missing
manifest settings. Inspect `project describe` for entry/import/include roots.
Only the entry's import closure is checked. An imported library file does not
need its own Entry; an executable target does. Missing native symbols or invalid
C++ templates require explicit build; frontend checking does not compile C++.

## VM is compiling C++

Distinguish source generation, preprocessing, toolchain queries, object compile
and linking in the native-work report. A cold custom-native project needs an
adapter; a standard-covered executable need not. A shared/static VM module still
needs its embedding wrapper. Read [backends](backends.md) before treating every
native tool invocation as a bytecode compiler regression.

## VM instruction limit exceeded

WVM1008 means the selected finite instruction budget was exhausted. Function ID
is the location, not necessarily the cause. Normal application runs use the
unlimited application policy; bounded hosts/tests can deliberately keep a limit.
Check CLI/manifest/embedding policy and rebuild an executable envelope after
changing persistent execution settings. Do not hide an infinite loop by blindly
raising a sandbox budget.

## Movement or floating results differ

First compare controlled input and delta. Low FPS alone does not explain zero
movement. Rebuild old application bytecode after toolchain updates so generated
entry code is refreshed. Reduce component copies/ref aliases and f32-to-f64
promotion separately. Keep the program unchanged when making a differential
reproducer; backend-specific workarounds can conceal the defect.

## DLL load, paths and cleanup

Deploy runtime/producers relative to the final image rather than the checkout.
Do not start a thread and wait inside Windows DLL global initialization; use
post-load startup. Affected GNU Windows wrapper/host builds may require ASCII
build/runtime/output paths. Deep Windows package staging cleanup can stall;
use a fresh staging output instead of recursively deleting broad directories.

## Security and reports

The current installer is unsigned. Verify official download provenance and
SHA-256; do not turn off system-wide protections to install it. Code signing is
a planned distribution improvement, not a claim the present file is signed.
Report source span, diagnostic code, smallest reproducer and native/VM results.
Never include secrets or private keys in a bug report.
