# Wio Documentation Index

This directory is the main documentation map for Wio.

Wio 0.20.5: [native VM adapter cache and private build cohorts](WIO_0_20_5_RELEASE_NOTES.md).

Wio 0.20.4: [native dependency records](WIO_0_20_4_RELEASE_NOTES.md).

Wio 0.20.3: [native adapter requirements identities](WIO_0_20_3_RELEASE_NOTES.md).

Wio 0.20.2: [bytecode-first VM executable builds](WIO_0_20_2_RELEASE_NOTES.md).

Wio 0.20.1: [VM application execution policy](WIO_0_20_1_RELEASE_NOTES.md).

Wio 0.20.0: [analysis-only project checks and release qualification](WIO_0_20_RELEASE_NOTES.md).

Wio 0.19.0: [release scope](WIO_0_19_RELEASE_NOTES.md) and
[preparation evidence](WIO_0_19_RELEASE_CHECKLIST.md). Published versions and
downloads are listed on [GitHub Releases](https://github.com/tynes0/wio/releases).

The current docs strategy is:

- keep the root `README.md` fast and practical
- keep this file as the documentation hub
- keep major areas in dedicated, website-ready companion documents
- keep formal contracts separate from tutorials and troubleshooting

That lets the docs work well both:

- directly inside the repository
- as the canonical content source consumed by the existing `wio-web` site

---

## 1. Start Here

If you are brand new to Wio, read in this order:

1. [Getting started](./WIO_GETTING_STARTED.md)
2. [CLI reference](./WIO_CLI_REFERENCE.md)
3. [Project system](./WIO_PROJECT_SYSTEM.md)
4. [v1 freeze snapshot](./WIO_V1_FREEZE.md)
5. [v1 release plan](./WIO_V1_RELEASE_PLAN.md)

That path gives you:

- first install/build steps
- first commands
- first project flow
- the current `v1` stability reading

---

## 2. Tutorials And Practical Guides

- [Getting started](./WIO_GETTING_STARTED.md)
- [Interop guide](./WIO_INTEROP_GUIDE.md)
- [Examples guide](./WIO_EXAMPLES.md)
- [Troubleshooting](./WIO_TROUBLESHOOTING.md)
- [Known issues and qualification gaps](./WIO_KNOWN_ISSUES.md)
- [Error and status code reference](./WIO_ERROR_CODES.md)
- [Branch maintenance and recovery record](./WIO_BRANCH_MAINTENANCE.md)
- [FAQ](./WIO_FAQ.md)

These documents answer practical workflow questions such as:

- how do I get Wio running?
- how do I call native C++?
- how does a host call Wio?
- which example should I open first?
- where do generated files go?
- why does Wio make certain product/design choices?

---

## 3. Reference Documents

### 3.1 Language And Runtime

- [Wio 0.8 nullability and lifetime specification](./spec/WIO_LANGUAGE_SPEC_0_8.md)
- [Wio 0.9 generics and constraints specification](./spec/WIO_LANGUAGE_SPEC_0_9.md)
- [Wio 0.10 const generics and native components specification](./spec/WIO_LANGUAGE_SPEC_0_10.md)
- [Wio 0.11 language and standard-library foundation specification](./spec/WIO_LANGUAGE_SPEC_0_11.md)
- [Wio 0.13 coherence and Unicode specification](./spec/WIO_LANGUAGE_SPEC_0_13.md)
- [Wio 0.15 typed attribute specification](./spec/WIO_LANGUAGE_SPEC_0_15.md)
- [Wio v1 language coherence candidate specification](./spec/WIO_LANGUAGE_SPEC_V1_COHERENCE.md)
- [Wio standard library contract 0.11](./spec/WIO_STD_SPEC_0_11.md)
- [Async and coroutine model](./WIO_ASYNC_MODEL.md)
- [Async and multithreading evolution plan](./WIO_ASYNC_EVOLUTION_PLAN.md)
- [Language reference](./WIO_LANGUAGE_DRAFT.md)
- [Language evolution plan](./WIO_LANGUAGE_EVOLUTION_PLAN.md)
- [Wio 0.15 attribute system plan](./WIO_ATTRIBUTE_SYSTEM_PLAN.md)
- [Reference and view lifetimes](./REFERENCE_LIFETIMES.md)
- [Runtime type model](./WIO_RUNTIME_TYPE_MODEL.md)

Use these when the question is about:

- syntax
- semantics
- `ref` / `view` / `deref`
- generics and packs
- object/component/interface meaning
- runtime type boundaries such as `any`, `Box`, and `opaque`
- proposed application/system semantics and future syntax decisions
- post-0.11 async, task, executor, and thread-safety direction

### 3.2 Tooling And Project System

- [CLI reference](./WIO_CLI_REFERENCE.md)
- [Project system](./WIO_PROJECT_SYSTEM.md)
- [Self-hosted CLI architecture](./WIO_SELF_HOSTED_CLI.md)
- [WIR compiler pipeline](./WIO_WIR_PIPELINE.md)
- [Async WIR and coroutine lowering contract](./WIO_ASYNC_WIR.md)
- [Application, system, attribute, and reflection WIR contract](./WIO_APPLICATION_ATTRIBUTE_WIR.md)
- [Editor ecosystem plan](./WIO_EDITOR_ECOSYSTEM_PLAN.md)

Use these when the question is about:

- commands
- manifests
- build/run/package/install behavior
- CLI bootstrap and Wio/Argonaut-Wio migration
- Typed WIR, Lowered WIR, and backend cutover rules
- cache/output policy
- packaged toolchain usage

### 3.3 Standard Library And SDK

- [Standard library](./WIO_STD.md)
- [Host SDK](./WIO_SDK.md)
- [Wio 0.17 language delta](./spec/WIO_LANGUAGE_SPEC_0_17.md)
- [Wio 0.17 application model and migration](./WIO_0_17_APPLICATION_MODEL.md)
- [Wio 0.17 release notes](./WIO_0_17_RELEASE_NOTES.md)
- [Wio 0.17 acceptance matrix](./WIO_0_17_ACCEPTANCE.md)
- [Wio 0.18 release notes](./WIO_0_18_RELEASE_NOTES.md)
- [Wio 0.18.1 hotfix release notes](./WIO_0_18_1_RELEASE_NOTES.md)
- [Wio 0.16 language delta](./spec/WIO_LANGUAGE_SPEC_0_16.md)
- [SDK 0.14 parity matrix](./WIO_SDK_0_14_PARITY_MATRIX.md)
- [SDK evolution and v1 parity plan](./WIO_SDK_EVOLUTION_PLAN.md)

Use these when the question is about:

- what std ships
- what is stable vs experimental
- exported object/component behavior
- enum/flagset wrappers
- dynamic host reflection
- hot reload behavior

---

## 4. Release, Quality, And Compatibility

- [Wio 0.15 release notes](./WIO_0_15_RELEASE_NOTES.md)
- [Wio 0.16 release notes](./WIO_0_16_RELEASE_NOTES.md)
- [Wio 0.16 acceptance matrix](./WIO_0_16_ACCEPTANCE.md)
- [Wio 0.17 release notes](./WIO_0_17_RELEASE_NOTES.md)
- [Wio 0.17 acceptance matrix](./WIO_0_17_ACCEPTANCE.md)
- [Wio 0.18 release notes](./WIO_0_18_RELEASE_NOTES.md)
- [Wio 0.18.1 hotfix release notes](./WIO_0_18_1_RELEASE_NOTES.md)
- [v1 freeze snapshot](./WIO_V1_FREEZE.md)
- [v1 release plan](./WIO_V1_RELEASE_PLAN.md)
- [Post-v1 roadmap](./WIO_POST_V1_ROADMAP.md)
- [Versioning and compatibility](./WIO_COMPATIBILITY.md)
- [Performance and memory notes](./WIO_PERFORMANCE.md)
- [Traceability](./WIO_TRACEABILITY.md)

These are the "how should I read the product right now?" documents.

Use them when you want to answer:

- is this part of `v1`?
- which pre-v1 release owns it?
- where does deliberately deferred work live?
- is this stable or experimental?
- how do I think about performance?
- which tests prove a feature is real?

---

## 5. Documentation Growth Policy

As Wio grows, keep this split:

- `README.md` at repo root:
  fast orientation, common commands, and entry links
- `docs/README.md`:
  navigation and document map used by the repository and `wio-web`
- major contracts:
  language, project system, std, SDK, runtime model, freeze, compatibility
- companion docs:
  getting started, CLI reference, guides, troubleshooting, FAQ, examples

When a document starts trying to do too many jobs at once, prefer this move:

1. create a focused companion document
2. keep the parent document as the overview/contract
3. link the companion document from here

`wio-web` fetches these Markdown files from the Wio repository. Keep canonical
technical content here; keep site navigation, presentation, search, and release
selection in the web repository.
