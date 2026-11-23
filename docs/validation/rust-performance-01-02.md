# Performance steps 1–2: profiling and LZP encoding

Baseline: `6fbc275` (the completed Rust redesign). Date: 2026-11-23.

This follow-up adds reproducible codec diagnostics and replaces one repeated
LZP frequency scan with an equivalent query of the existing Fenwick tree.
No probability updates, match choices, range-coder arithmetic, decoder logic,
archive format, safety checks or production dependencies change.

## Diagnostic findings

The Rust [payload harness](../../tools/uharc-dev/examples/codec_timing.rs) checks
independent input hashes and exact C payloads, with filters and archive I/O
outside the measured interval. The [profiling guide](../../bench/profiling.md)
and [baseline instrumentation patch](../../bench/diagnostics/codec-profile.patch) preserve
the diagnostic method. Hooks exist only in a scratch copy of the baseline core.

On one 12 MiB mixed Silesia input, baseline LZP encoding performs:

| Work | Count per encoding |
| --- | ---: |
| Literal encodes | 6,168,999 |
| Common-path frequency scans | 5,860,910 |
| Frequency entries visited by those scans | 486,650,733 |
| Escape-path frequency scans | 308,089 |
| Frequency entries visited by escape scans | 78,870,784 |

About 95% of literal encodes use the common scan, averaging 83 frequency entries
each. The replacement computes `total - prefix(symbol) - frequency(symbol)`
using the already-maintained tree. Prefix lookup visits at most eight entries;
the excluded previous symbol is then handled exactly as before. It adds no
table, cache or allocation. The less frequent escape scan remains unchanged.

The buffer diagnostic records 21 capacity-growth requests per LZP encoding,
with about 0.29 ms total growth time per run in the instrumented build. The live
bytes before those requests total about 8 MiB; the allocator may extend in place.
This does not support prioritizing buffer preallocation over the frequency scan
on this workload. The range writer is unchanged.

The frozen C implementation also scans frequencies. These counts establish a
removable cost, not a complete explanation of the previous Rust/C gap.

Sampled PPM decode diagnostics point to literal prediction/context processing
as the main follow-up target, with match decoding and range operations also
present. RLE payload timing is recorded, but its remaining end-to-end difference
has not been attributed to a particular function. Neither decoder was changed.

Sampled timings include nested calls and instrumentation overhead, and cannot
be added into a CPU-time budget. The diagnostic build even changed LZP timing
favorably, illustrating why those timings cannot serve as speedup evidence. Performance
claims below use ordinary release executables, never instrumented timings.

## Release measurements

| Compared with | Operation | Baseline seconds | Optimized seconds | Time change |
| --- | --- | ---: | ---: | ---: |
| Committed Rust | Compression | 0.55062 | 0.38600 | -29.9% |
| Committed Rust | Extraction | 0.50131 | 0.49764 | -0.7% |
| Frozen C | Compression | 0.48110 | 0.38044 | -20.9% |
| Frozen C | Extraction | 0.53697 | 0.54719 | +1.9% |

LZP compression uses **29.9% less wall time than committed Rust** and **20.9%
less than frozen C** in these paired runs (about 1.43× and 1.26× throughput).
CPU medians also improve: 0.54922 → 0.38462 seconds versus
committed Rust, and 0.47796 → 0.37913 seconds versus C. Decoder logic is unchanged;
the extraction measurements are controls, not a claimed decoder improvement.

Archive size remains **4,559,392 bytes**, with the same normalized hash
`811d64fb4d07091d7f48b4dc20d4b3ce5ab2240ea8b396241aa76adcff10fe09`.
Compression peak-RSS medians are 45.48 → 45.45 MiB against committed Rust;
C measures 44.99 MiB versus 45.47 MiB for the optimized Rust binary.
There is no additional model storage or allocation in the production change.

The validated and measured CLI SHA-256 is
`1d2f06bff240395d78074c0bba1abe33c68e7857b88f0bbc20227558dae3588d`.

Each comparison uses eight sequential, alternating pairs and one excluded
warmup per binary/operation. The same 12 one-MiB Silesia prefixes, flags and
release settings are used. Every archive must match after normalizing only
creation timestamps and their dependent header checksum; every extraction is
checked against independently hashed inputs, outside timing. No build, test or
other agent-controlled CPU-heavy task overlaps the measurements.

These results describe macOS ARM64 with Rust 1.98.1 / LLVM 22.1.8, thin LTO and
one codegen unit. They are not promises for every corpus or architecture. The
runner uses warm OS caches, without CPU affinity or fsync. Absolute timings
differ from the earlier redesign report; use the paired comparisons here.

## Correctness and scope

- **731/731** frozen archive cases match, including all serialized regions after
  the established timestamp/checksum normalization. The same candidate verifies
  and extracts both frozen and new archives: **1,462/1,462** decoding checks pass.
- **16** core/LZP tests pass in both debug and release; **15** archive/metadata/
  operation-isolation integration tests pass in release (**47 executions**).
- Formatting and workspace/all-target Clippy pass with warnings denied. The
  finalized timing example also passes its focused Clippy check.
- A deliberately changed reference archive pin is rejected before timing/report
  creation. Final plain and instrumented harness runs verify their independent
  payloads successfully.
- The frozen reference and candidate executable hashes remain unchanged through
  replay and the two final benchmark comparisons.

The new model test compares all 256 cumulative values with independently summed
frequencies through 60,000 updates, repeated normal/escape-model rescaling,
boundary symbols and reset. Existing pinned payload, malformed-input and
concurrent/reused-instance tests continue to apply. Archive tests cover metadata,
encryption, all compression modes and operation isolation.

Production edits are confined to
[`shared/lzp/model.rs`](../../crates/uharc-core/src/shared/lzp/model.rs).
PPM/RLE optimization, range-buffer changes, archive-copy reduction and build
tuning remain separate work. Existing safety and compatibility
requirements remain in force.

[Machine-readable evidence](rust-performance-01-02.json) retains executable and
source identities, diagnostic counts/samples, preliminary and final benchmark
samples, validation scope and per-case parity results. Historical redesign
reports are unchanged.
