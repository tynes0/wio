# Wio 0.21.2 — bracket attributes in maintained sources

This patch changes the source shipped to developers and the code generated
by the CLI. It does not retire syntax, change user-defined attribute names,
alter native C++ identifiers, or change SDK/bytecode layout.

- Use grouped or stacked bracket lists before declarations. Preserve the
  order of each list, explicit backing types and foreign symbol paths.
- Keep scoped headers as `using cpp::header(...);`. A declaration-local
  `CppHeader` stays local. Do not replace text inside literals or comments.
- Keep legacy parser and migration inputs as compatibility fixtures.
  Parser retirement belongs to 0.21.17. The existing CLI attribute rewriter
  is not a postfix converter; review scoped headers and postfix sites manually.

## Release gates

1. Run `wio_bracket_sources` on tracked maintained Wio sources and
   `wio_bracket_templates` on generated native, shared and hybrid projects.
2. Exercise `bind import` and `bind new` with the checked-in header and
   manifest. Inspect bracket placement and type-check the generated wrappers.
3. Run the canonical Std impact workflow including bracket reflection,
   legacy equivalence and migration smoke. Rebuild the reference and compare
   signatures, native targets and identities against the previous baseline.
4. Verify the packaged CLI and installed Std together with a fresh native
   bridge project on VM and native. Record actual CI and package receipts
   on the release PR. These gates are not a repository-wide full suite.
