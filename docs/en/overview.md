# Wio documentation

Wio is a statically typed language for applications that need both a high-level
programming model and direct access to C and C++ libraries. Components carry
values, objects carry managed identity, and explicit `ref` and `view` types
describe borrowing. The same language targets native code or the Wio VM.

This reference describes the v1 contract. A feature marked `*` is still under
development and may be absent or only partially available in the downloadable
toolchain. Start with [status and notation](status.md). The [std reference](stdlib.md)
instead records the current library, including compatibility APIs awaiting cleanup.

## Learn the language

Begin with [installation](getting-started.md), then [syntax](syntax.md),
[variables](variables.md), [types](types.md) and [functions](functions.md).
The detailed references cover [literal spelling](literals.md), [numeric
promotion/conversion](numbers.md), [nullable flow](nullable-flow.md),
[lambda capture](closures.md) and [pattern matching](patterns.md).
Learn [components](components.md) before [objects](objects.md): copying a value
and sharing an object are intentionally different operations.

Continue with [references](references.md), [ownership](memory.md),
[Result-based errors](errors.md), [generics](generics.md) and [attributes](attributes.md).
Examples keep identifiers and source code in Wio; changing the website language
changes the explanations, not the meaning of the program.

## Build an application

Use [projects](projects.md) for imports, native dependencies and deployment.
[Applications and systems](application.md) explain lifecycle and scheduling.
[Async](async.md) and [threads](concurrency.md) distinguish suspended work from
parallel execution. [Backends](backends.md) explain which build steps each target needs.
Use [async recipes](async-patterns.md) for scopes, cancellation and deadlines.

## Integrate existing code

[Native bindings](native.md) import C/C++ declarations. The [SDK](sdk.md) is the
opposite direction: a host loads or links a Wio module. A native C++ library is
not automatically a Wio SDK module. Keep the two ABI contracts distinct.
The [SDK ownership chapter](sdk-values.md) explains value cells, sessions and
code lifetime separately from Wio source-level object ownership.
Follow the complete [C++ → Wio → SDK project](native-project.md), then
[shared/static session hosting](sdk-hosting.md). For attribute behavior, use
[processor and composition recipes](attribute-recipes.md). The [option tables](cli-options.md)
cover command-specific switches separately from workflow explanations.

## Find an API

The std browser includes modules, realms, types, methods, fields, enum cases and
constants. Built-in members live in [their own reference](builtins.md), because
their implementations are compiler-provided rather than declarations in a std file.
Every example that depends on unfinished behavior carries `*`; do not assume a
target-v1 example is executable on the current download merely because it looks familiar.

## Reference organization

The public reference is organized by subject, not by the release that introduced
a feature. Internal release plans and engineering measurements remain separate.
[After v1](changes.md) is reserved for future user-facing change and migration notes.
