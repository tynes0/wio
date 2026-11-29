# Standard library guide

The std browser describes the library currently shipped with the toolchain,
not fictional future signatures. It covers all source declaration categories,
including realms, functions, objects, components, interfaces, extensions,
constructors, methods, fields, constants, aliases, enum/flagset cases and attributes.
Internal/private entries are labelled; they are not recommended public APIs.

## Import path and qualified owner

`use std::buffer;` loads a file. A declaration's realm determines its qualified
name. For example, some modules declare types directly under `std`, while others
use nested realms. Use the owner displayed with each signature rather than
constructing a name from its filename.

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

`std::span::Span` is a checked start/count range token; the borrowed array is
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
