# Wio documentation

[English reference](en/overview.md) · [Türkçe başvuru](tr/overview.md) · [Website](https://wio-web.vercel.app/#docs/documentation-map)

This is the target-v1 reference, not a v1 release announcement. **`*` means
ongoing development: the marked feature may be absent or partly implemented.**
Read the [status guide](en/status.md) before copying a target example.
The current std browser preserves the actual 0.20.8 source API until its std pass.

Bu başvuru v1 hedefini anlatır; v1'in yayımlandığı duyurusu değildir.
**`*` geliştirme sürüyor demektir: özellik yok veya kısmen uygulanmış olabilir.**
[Durum rehberini](tr/status.md) okuyun. Std referansı gerçek mevcut imzaları korur.

## Reference chapters / Başvuru bölümleri

| English | Türkçe |
| --- | --- |
| [Wio documentation](en/overview.md) | [Wio dokümantasyonu](tr/overview.md) |
| [Reading the v1 reference](en/status.md) | [V1 referansını okumak](tr/status.md) |
| [Installation and first program](en/getting-started.md) | [Kurulum ve ilk program](tr/getting-started.md) |
| [Source files and syntax](en/syntax.md) | [Kaynak dosyaları ve sözdizimi](tr/syntax.md) |
| [Lexical rules and literals](en/literals.md) | [Sözcüksel kurallar ve literaller](tr/literals.md) |
| [Numeric types, promotion and conversion](en/numbers.md) | [Sayısal türler, yükseltme ve dönüşüm](tr/numbers.md) |
| [Variables and initialization](en/variables.md) | [Değişkenler ve başlangıç değerleri](tr/variables.md) |
| [Types and nullability](en/types.md) | [Türler ve null değerler](tr/types.md) |
| [Nullable flow and safe access](en/nullable-flow.md) | [Nullable akış ve güvenli erişim](tr/nullable-flow.md) |
| [Operators and conversions](en/operators.md) | [Operatörler ve dönüşümler](tr/operators.md) |
| [Conditions and iteration](en/control-flow.md) | [Koşullar ve yineleme](tr/control-flow.md) |
| [Functions and callables](en/functions.md) | [Fonksiyonlar ve çağrılabilir değerler](tr/functions.md) |
| [Function values and capture semantics](en/closures.md) | [Fonksiyon değerleri ve capture semantiği](tr/closures.md) |
| [Pattern matching in detail](en/patterns.md) | [Ayrıntılı pattern matching](tr/patterns.md) |
| [Generics and specialization](en/generics.md) | [Generic türler ve özelleştirme](tr/generics.md) |
| [Components and value semantics](en/components.md) | [Component ve değer semantiği](tr/components.md) |
| [Objects and lifecycle](en/objects.md) | [Object ve yaşam döngüsü](tr/objects.md) |
| [Interfaces and dispatch](en/interfaces.md) | [Interface ve çağrı yönlendirme](tr/interfaces.md) |
| [Extensions](en/extensions.md) | [Extension yapıları](tr/extensions.md) |
| [References and views](en/references.md) | [Referanslar ve salt okunur görünümler](tr/references.md) |
| [Ownership and cleanup](en/memory.md) | [Sahiplik ve kaynak temizliği](tr/memory.md) |
| [Results and failure](en/errors.md) | [Result ve hata yönetimi](tr/errors.md) |
| [Strings and Unicode text](en/text.md) | [String ve Unicode text](tr/text.md) |
| [Arrays and containers](en/containers.md) | [Diziler ve koleksiyonlar](tr/containers.md) |
| [Imports and realms](en/modules.md) | [Import ve realm yapıları](tr/modules.md) |
| [Attributes and processors](en/attributes.md) | [Attribute ve işlemciler](tr/attributes.md) |
| [Write attribute processors and compositions](en/attribute-recipes.md) | [Attribute işlemcisi ve birleşimi yazmak](tr/attribute-recipes.md) |
| [Reflection and type traits](en/reflection.md) | [Reflection ve tür özellikleri](tr/reflection.md) |
| [Async and coroutines](en/async.md) | [Asenkron işlemler ve coroutine](tr/async.md) |
| [Async scopes, cancellation and deadlines](en/async-patterns.md) | [Async scope, iptal ve deadline](tr/async-patterns.md) |
| [Threads and synchronization](en/concurrency.md) | [Thread ve eşzamanlama](tr/concurrency.md) |
| [Applications and systems](en/application.md) | [Application ve system yapıları](tr/application.md) |
| [Native and VM backends](en/backends.md) | [Native ve VM backend](tr/backends.md) |
| [C and C++ integration](en/native.md) | [C ve C++ entegrasyonu](tr/native.md) |
| [Build a C++ library and Wio SDK host](en/native-project.md) | [C++ kütüphanesi ve Wio SDK host'u geliştirmek](tr/native-project.md) |
| [Embedding with the SDK](en/sdk.md) | [SDK ile uygulamaya gömmek](tr/sdk.md) |
| [SDK values, ownership and sessions](en/sdk-values.md) | [SDK değerleri, sahiplik ve session](tr/sdk-values.md) |
| [Host modules, sessions and tasks](en/sdk-hosting.md) | [Modül, session ve task host etmek](tr/sdk-hosting.md) |
| [Command line reference](en/cli.md) | [Komut satırı referansı](tr/cli.md) |
| [Command options and compiler switches](en/cli-options.md) | [Komut seçenekleri ve derleyici anahtarları](tr/cli-options.md) |
| [Projects and deployment](en/projects.md) | [Projeler ve dağıtım](tr/projects.md) |
| [Editors and debugging](en/editors.md) | [Editörler ve hata ayıklama](tr/editors.md) |
| [Testing and benchmarks](en/testing.md) | [Testler ve performans ölçümü](tr/testing.md) |
| [Performance and build costs](en/performance.md) | [Performans ve derleme maliyeti](tr/performance.md) |
| [Troubleshooting](en/troubleshooting.md) | [Sorun giderme](tr/troubleshooting.md) |
| [Standard library guide](en/stdlib.md) | [Standart kütüphane rehberi](tr/stdlib.md) |
| [Built-in members](en/builtins.md) | [Yerleşik üyeler](tr/builtins.md) |
| [Diagnostics and error codes](en/diagnostics.md) | [Tanılar ve hata kodları](tr/diagnostics.md) |
| [After v1](en/changes.md) | [V1 sonrasında](tr/changes.md) |

## Source-aligned API reference

[The std browser](https://wio-web.vercel.app/#std) covers 60 modules and all
source declaration categories, with bilingual descriptions, parameters, actual
return types, visibility, native symbols, examples and source links. Functional
JSON lives under [reference/std](reference/std/index.json); complete programs are
in [reference/examples](reference/examples). Built-ins have their own paired
chapter because they are implemented in the compiler, not declared in std files.

English and Turkish are bundled and reviewed. No external translation account,
paid API or runtime machine-translation request is required. Code identifiers,
file names and program output are not translated. The same chapter/anchor remains
addressable when switching languages.

## Internal plans and engineering evidence

Planning files (release plan, evolution plans, optimization plans, TODO/completion
records) remain internal work records. They are not competing public language
references and are not automatically translated into promises. ABI/WIR/bytecode
contracts, diagnostic inventories and performance measurements remain engineering
material with their original qualification scope.

- [Release plan](WIO_V1_RELEASE_PLAN.md)
- [Documentation coverage review](reference/COVERAGE_REVIEW.md)
- [Known issues](WIO_KNOWN_ISSUES.md)
- [Diagnostic source inventory](WIO_ERROR_CODES.md)
- [Native ABI](WIO_NATIVE_ABI.md)
- [VM bridge engineering](WIO_VM_NATIVE_BRIDGE.md)
- [Performance evidence](WIO_PERFORMANCE.md)

Forty obsolete public guides, pre-v1 release-note pages and delta specifications
have been consolidated. [Retirement mappings](reference/retired.json) preserve
topic destinations and immutable historical sources. [Website redirects](reference/redirects.json)
retain old routes. Git history is unchanged. Downloads still list actual released
versions; [After v1](en/changes.md) is reserved for future change/migration notes.

## Maintaining the reference

Run the focused checks from the repository root:

```sh
python tools/docs/build_builtin_reference.py
python tools/docs/build_std_reference.py
python tools/docs/build_cli_reference.py
python tools/docs/check_reference.py
python -m unittest discover -s tests/tools -p test_std_reference.py
```

Optional source checks use `check_reference.py --examples --wio PATH`; runtime
checks use `run_reference_examples.py` with a compiler, VM runner and scratch
path. They check only reference programs, not the whole compiler suite. Known
failing examples are explicitly marked rather than counted as passing.

When changing std, regenerate its reference and verify hashes, examples and both
translations. Remove a development marker only after implementation and affected
native/VM/tooling acceptance agree. Do not replace current APIs with future names
merely to make the site look complete.
