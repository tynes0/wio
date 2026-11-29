# Diagnostics and error codes

A diagnostic identifies the stage, code, source span and reason for rejection.
Do not fix a runtime error by suppressing an unrelated frontend warning.
The complete source-derived code catalog remains available as the
[engineering code inventory](https://github.com/tynes0/wio/blob/main/docs/WIO_ERROR_CODES.md); codes are not renumbered
by this reference rewrite.

## Identify the stage

| Surface | Meaning |
| --- | --- |
| Lexer/parser | Invalid characters, literal state or syntax |
| Semantic analysis | Name, type, overload, visibility, lifetime or contract rejection |
| Typed/Lowered WIR | A resolved construct or IR invariant cannot be represented/verified |
| Bytecode validation | Malformed/incompatible bytecode or invalid ownership metadata |
| VM runtime | Failure during execution, native entry, bounds or selected execution policy |
| C++ compiler/linker | Native template/header/symbol/toolchain failure |
| SDK/module | ABI/capability, export, generation or ownership mismatch |

## Representative codes

WVM1008 reports finite VM instruction budget exhaustion. WIR2302/2303 identify
unary/binary Typed WIR lowering failures; passing analysis alone does not prove
that later lowering succeeds. A handwritten bytecode ownership verification
failure must be fixed in the fixture metadata, not by weakening the verifier.
Look up the exact code and its source condition before changing program behavior.

## Report a problem

Include the full code/message, source location, command/backend, toolchain and
smallest example. Preserve error/domain/native-code fields from Result values.
If an editor displays a different failure than the terminal, compare resolved
manifest, executable path and arguments first.

## Uniform diagnostics *

The full compiler/runtime/logger code migration, richer notes/fix-its and a
uniform localized diagnostic UI remain separate work. Existing uncoded messages
are not assigned invented stable codes by documentation. English/Turkish
explanations can share the same stable code without translating its identity.
