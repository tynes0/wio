# Testing and benchmarks

A test proves a stated behavior for stated inputs. A benchmark measures a
specified workload under a recorded environment. Passing one is not a substitute
for the other, and a fast incorrect result is not an optimization.

## Correctness tests

Keep positive and rejected examples for typing, ownership, errors, native layouts
and lifecycle. Check diagnostics as well as exit status where the diagnostic is
part of the contract. A frontend check does not test runtime output; an executed
native program does not prove the VM does the same.

```sh
wio project test --list
wio project test --filter movement
wio test --filter vm_parity
```

Project tests belong to the application; `wio test` runs the compiler repository's
test setup. Prefer Wio test programs and portable Python orchestration where
appropriate. Platform-specific shell scripts should not be the only expression
of a cross-platform behavior.

## Differential backend tests

Run the same fixture natively and through VM, control inputs and compare
observable results. Replay delta/time, RNG seed and external events. Check exact
integer/representation contracts; a floating epsilon must not hide a wrong f32
boundary. Failure, cancellation and cleanup need differential cases too.

## wio-bench

`std::benchmark` provides in-process measurement/statistics and report helpers.
The Wio-owned `wio-bench` tool orchestrates builds/runs of equivalent Wio native,
VM, C++ and C# workloads; Python can be an additional comparison. Read
`tools/wio-bench/README.md` for the executable protocol and manifest schema.
Record warmups, samples, work/operation count, checksums, toolchains and flags.

Process peak RSS, CPU time, C# managed allocation and instrumented C++ allocation
windows are different metrics. Missing memory data is unavailable, not zero.
Do not enable allocation diagnostics in the measured shipping lane and call
their overhead an inherent runtime cost.

## Release validation

Focused patches test affected/transitive contracts; broader patches use a bounded
relevant regression set. Minor transitions run the maintained full suite under
the accepted policy. Report executed and omitted scope explicitly. Splitting
commits does not make a broad semantic migration narrow.

## Run a repeatable comparison

Prepare equivalent runtime inputs and an independently expected checksum first.
Create/validate a benchmark manifest using the [wio-bench protocol](../../tools/wio-bench/README.md),
then use new output directories:

```sh
wio-bench validate compute.bench.json
wio-bench run compute.bench.json --output results-before
wio-bench run compute.bench.json --output results-after
wio-bench compare results-before/results.json results-after/results.json
wio-bench report results-after/results.json
```

The second run belongs after the intended source change and rebuild; it is not
a fabricated improvement from selecting a faster sample. Keep raw samples,
warmups, source/runtime/toolchain hashes and all failures. A correct but noisy
timing can be unqualified; missing counters are unavailable, not zero.
Separate native timing, VM timing, compiler time and process-memory metrics.

For a bug report, attach one minimal Wio source, the manifest/native fixture if
required, exact commands, expected result and both observed backend results.
For host bugs include ABI/capability and module generation, not private binaries
or credentials. The [native project](native-project.md) and [session project](sdk-hosting.md)
are reproducible integration starting points rather than benchmark baselines.
