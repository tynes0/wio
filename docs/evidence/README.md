# Historical benchmark evidence

Raw JSON snapshots were removed from the working tree during the owner-approved
workspace cleanup. They are historical observations, not compiler, runtime,
SDK, VM or test fixture inputs. No Git history was rewritten.

All 241 original working files are preserved byte-for-byte in the ignored local
archive:

```text
artifacts/workspace-cleanup/2026-12-02/evidence/evidence-json-backup.zip
```

The adjacent `evidence-plan.json` records every original filename and SHA-256.
Existing Markdown citations now use the immutable Git revision that still
contains those files:

[Browse the historical snapshots](https://github.com/tynes0/wio/tree/179413c856fd2fa3ab75b8dfb77c505ae60d34fe/docs/evidence).

The benchmark reports, source/verifier scripts, Wio examples, XML results and
existing raw-data ZIPs in this directory are retained. To recover a particular
JSON locally, inspect it from the archive or use `git show` with the revision
above. No current benchmark source or measurement history was discarded.

New raw JSON should go under ignored `artifacts/evidence/<session>/` instead of
being added here. Keep reusable fixtures under `tests/`, and publish concise
Markdown summaries or deliberately versioned raw-data archives when needed.
