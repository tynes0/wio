# Performance and build costs

Measure runtime, memory and build time separately. A faster compiler does not
prove a faster program; a smaller executable does not prove lower peak memory.
Wio's target is balanced, predictable cost, not one winning synthetic number.

## Locate the cost

Compilation includes lexer/parser, semantic analysis, Typed WIR, Lowered WIR,
backend emission and required native preparation/compilation/linking. A warm
native-adapter hit can still spend time preprocessing dependencies and querying
the toolchain. Report those separately from object compilation.

Runtime workloads should separate computation, indexing, allocation, formatting,
buffer growth and I/O. Mandelbrot with decimal string appends is not a pure
floating-point benchmark. Use a compute-only checksum lane and a separate byte/
file-output lane before attributing the whole difference to arithmetic.

## Compare equivalent programs

Use the same workload, representation, flags, overflow/float contract and
observable checksum in Wio/C++/C#/Python. Keep warmups outside the measured
interval and prevent constant folding/elimination of the timed work. Native
and VM get distinct final repeated runs. Prefer median plus dispersion, sample
count and environment to a cherry-picked best sample.

Millisecond workloads can need many native samples. VM runs can use fewer
samples when each is materially longer; report that difference. Background
load, clock granularity, CPU frequency, thermal state, cache/page faults,
scheduling and managed JIT/GC can all change dispersion. A noisy run is not
qualified evidence of a small speedup.

## Memory

Track allocations, bytes copied, capacity slack, live/peak storage and ownership
traffic alongside wall time. Avoid an optimization that saves a tiny calculation
but retains huge buffers indefinitely. Process RSS and allocation counts are
different quantities; compare matching metrics.

## Results and goals *

Heavy native, non-JIT VM and build-time passes remain under development. Near-C++
runtime overhead is a goal for suitable native workloads, not a guaranteed
percentage for every API/program. Historical engineering measurements are kept
with their original workload/environment; they are not relabelled as current v1
benchmarks. A consolidated qualified v1 comparison dashboard is `*`.

JIT is a post-v1 direction, not the explanation for every current VM bottleneck.
Both backends must first preserve correctness. See [testing](testing.md).
