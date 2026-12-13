# Standard library guide

The std browser describes the library currently shipped with the toolchain,
not fictional future signatures. It covers all source declaration categories,
including realms, functions, objects, components, interfaces, extensions,
constructors, methods, fields, constants, aliases, enum/flagset cases and attributes.
Internal/private entries are labelled; they are not recommended public APIs.

## Import path and qualified owner

`use Std::Buffer;` loads `std/Buffer.wio`; standard import spelling is
case-sensitive on every platform. Public types use short names such as
`Std::ByteBuffer`, `Std::StringBuilder`, `Std::Vector2`, and `Std::Span`.
Transparent aliases preserve the underlying nominal type and ownership.
Function families remain realms; an explicit alias such as
`use Std::Span as Windows;` selects `Std::Spans` operations, not a new type.
Module filenames and function realms need not be identical. Use the qualified
owner shown with each signature. Maintained std/tool Wio filenames are PascalCase.

## Read an entry

Each declaration records its source identity, visibility, signature and native
mapping where applicable. Callable documentation separates parameters, return
contract, receiver mutation, error behavior and examples. Overloads stay separate
because different arguments can select different behavior. Types expose fields,
constructors and related members; enums expose their cases and underlying values.

Examples use bracket attributes, but preserve the current API types. A Result
return permits ordinary/`!`/`?` handling according to its caller; an Option return
does not acquire that syntax by documentation convention. A boolean result might
be status or actual data: read the operation's contract.

## Choose a family

- Core: result, option, traits, meta, attribute, reflect and resource.
- Text/formats: strings, chars, unicode, convert, builders, encoding, JSON, CSV,
  configuration, serialization, localization, MIME and regex.
- Values/memory: collections, algorithms, sort, iterator, range, vector, span,
  tuple, queue, sets, buffer, heap and binary.
- Numeric/utilities: math, numeric, bigint, geometry, hash, random, statistics,
  semantic versions and UUID.
- System: console, I/O, filesystem, path, OS, environment, platform, process,
  stream, compression, logging, assertions and benchmarks.
- Time/concurrency: time, async, concurrency, events and networking.

## Current contracts worth noticing

`Std::Span` is a non-generic checked start/count range token; the borrowed array is
passed separately because view references do not escape into stored fields.
It is not a stored dangling pointer disguised as a C++ span. The hash default
is FNV-1a; SHA-256 is a distinct cryptographic hash API. The default random
generator is MT19937; deterministic PRNGs are not secure random bytes.

## Standardization pass *

Result-first checked APIs, Try/Raw/redundant alias retirement, marker flags,
module consolidation and uniform source style are planned migrations. The
reference must be regenerated and reviewed when they land. Do not rename today's
API to its desired future name in a source-aligned entry. Public API removal
needs consumer migration, not just deleting a documentation row.

## Read a complete API entry

Choose a module, then a type. Fields, constructors, methods, enum/flagset cases
and extension operations stay inside their owner; searching a member keeps that
owner visible. Private declarations are implementation details, not recommended
public dependencies. Use the visibility filter when browsing only public APIs.

Each callable entry carries the real signature, generic slots, parameter types/
defaults, receiver mutation, return contract, native identity, usage pattern
and source. The module has a complete source example and its family-level
behavior/failure boundary. Open overloads separately: a similarly named function
with different parameters/return types is not the same operation. Attribute
entries include target/retention/policy declarations; enum values stay under
their enum rather than becoming unrelated global API cards.

## Failure, units and cost checklist

Result-returning operations preserve structured failures. Option means absence;
strict/direct APIs can fail instead of returning either container. Raw/Try/Or
compatibility names are not interchangeable. A fallback can conceal missing
data; use it only when that is application policy. Check milliseconds versus
seconds, bytes versus text scalars, positions versus counts, and borrowed views
versus returned owning copies.

Reserve/append can reuse capacity but does not promise zero allocations. Map/
filter/Sorted operations that return containers may allocate/copy. Hash traversal
is not stable ordering; SHA-256 is not the default lookup hash. Regex runtime
and recursion limits are not arbitrary-input complexity guarantees. Inspect
native operations' OS error and shutdown contracts. Numerical/case-folding/
normalization helpers have accuracy/encoding domains, not universal synonyms.
No unmeasured complexity or speed ratio is promised by a method name.

For ordinary language behavior start with [built-in members](builtins.md);
for a foreign library start with [the native project](native-project.md). The
current std examples and source are preserved until the actual standardization
pass, so the documentation does not teach nonexistent future API names.
