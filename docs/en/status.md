# Reading the v1 reference

The website describes the target Wio v1 contract. It does not announce that v1
has shipped. The download page identifies the actual available toolchain.

## The development marker

`*` means development is ongoing. The marked contract may be completely absent,
partially implemented, or awaiting compatibility and acceptance work. The marker
applies to the heading, row or example where it appears, not to every other
feature in the same chapter. A marked example is a target contract, not a
promise that the current compiler accepts it.

Remove a marker only after implementation, affected native/VM tests and required
SDK/tooling consumers agree. Merely accepting syntax is not completion.

## Accepted direction versus unsettled details

Some decisions are settled: bracket attribute attachment, Result-first checked
standard APIs and retiring `while` in favor of `loop`. Their remaining migrations
are marked separately. Other details still need a decision: the `fit`/`cast`
conversion matrix, reference-depth conveniences, range-membership grammar,
duration units during contextual numeric conversion and the exact static-member
surface. Those sections say what is unresolved; they do not invent a grammar.

## Current std and v1 language examples

The std browser is a current-source reference. It keeps the real `Option`,
`Try...`, `Raw` and Result-returning signatures until their migration actually
lands. Attribute attachment is displayed in bracket form without changing the
native identity or API signature. Do not infer a Result return from the v1
direction when a current declaration returns another type.

## Backend parity

Native and VM implement one language. Given the same controlled inputs they must
produce the same observable state and output. A performance difference is not
permission for a semantic difference. Clock readings, RNG seeds, I/O and scheduling
are inputs that must be controlled when comparing programs. Full conformance
qualification remains `*`; focused passing cases do not prove every program.

## Compatibility and internal plans

Unmarked text explains the supported model; specific restrictions remain beside
the affected operation. Versioned binaries, module ABI revisions and bytecode
formats are separate identifiers. Internal plans record work and evidence; they
do not override the public status markers or automatically enable a feature.
