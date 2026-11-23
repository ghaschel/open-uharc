# Performance step 4: RLE decoding

Date: 2026-11-23. Baseline: the accepted step 3 Rust build, including the preceding
LZP and PPM changes (`4a23887a07d748b042064e637f0e5c88c98e8e523153b1a8642e62fc57473b1f`).

The RLE decoder now copies contiguous literals in slices. It checks eight bytes
at a time for the current escape markers with safe `u64::from_ne_bytes` loads,
then locates the precise boundary byte by byte. Both input and remaining output
lengths bound the scan. Short literal stretches stay on the scalar path; the
common three-byte run uses a fixed-size write.

Production edits are confined to
[`decoders/rle.rs`](../../crates/uharc-core/src/decoders/rle.rs), with boundary and
error tests in [`rle_decode.rs`](../../crates/uharc-core/tests/rle_decode.rs).
The decoder's internal run callback is removed. There are no new dependencies,
allocations, mutable globals, unsafe operations or architecture-specific APIs.
Encoding, CRC and archive I/O are unchanged. The same decoder serves RLE in
both UHARC 0.6 and 0.4.

## Investigation

The independent C archive for the 12 MiB mixed corpus contains **11,660,954
ordinary literal bytes** in **130,309 stretches**, alongside **133,158 escape
tokens**. The longest literal stretch is **252,682 bytes**. These stretches
contain **1,400,013 complete eight-byte blocks**, establishing a substantial
opportunity to avoid dispatching each literal separately.

A simpler scalar literal path first improved the release extraction result.
An initial block-scan version improved mixed-corpus decoding further, but slowed
synthetic inputs dominated by short runs. The final version enters the block
scan only from the literal path and handles three-byte runs directly. These
changes remove the substantial synthetic regressions. Preliminary reports and
the earlier source variants are retained in the machine-readable evidence.

The token counter and synthetic benchmark are standalone Rust diagnostics,
outside the production crate. Their exact source is embedded in the evidence
report. The synthetic benchmark compares the previous and current decoder in
one executable, alternates their order, includes output allocation, excludes one
warmup per decoder and verifies every decoded output outside timing. These
microbenchmarks check different input shapes; CLI results below establish the
end-to-end improvement.

## Final paired measurements

| Compared with | Operation | Baseline ms | Optimized ms | Time change |
| --- | --- | ---: | ---: | ---: |
| Previous Rust | Extraction | 27.654 | 16.695 | -39.6% |
| Previous Rust | Compression control | 38.201 | 38.081 | -0.3% |
| Frozen C | Extraction | 18.905 | 16.199 | -14.3% |
| Frozen C | Compression control | 36.810 | 36.376 | -1.2% |

RLE extraction uses **39.6% less wall time than the previous Rust build** and
**14.3% less than frozen C** on this workload. CPU medians agree: Rust
26.428 → 15.484 ms, and C 17.754 → 14.9855 ms. Compression is unchanged in source;
its small timing differences are controls, not a claimed encoding improvement.

The archive remains **11,989,041 bytes**, with normalized SHA-256
`df27bd413719e35c62f555a6b8322e4c2b224c2c017d0931a777f675b9522b63`.
Extraction peak-RSS medians are 29.47 → 29.44 MiB against previous Rust, and
29.03 → 29.45 MiB against C. This change does not establish a memory reduction.

The validated and benchmarked executable SHA-256 is
`63fb2e480a125edda21be126f58c5a0eeafa61eb4a19423af28d873fd758c969`.

The separate payload-only harness verifies the independent C stream and reports
13.443 → 3.382 ms medians before/after. Those runs are diagnostic rather than a
paired CLI comparison; use the table above for the end-to-end gain.

Final synthetic decoder medians range from about 92% less time for literal-only
inputs to near-unchanged sixteen-byte and maximum-length runs. Rotating escapes,
three-byte runs and zero-length runs also improve. The maximum-length-run result
moves from 54.06 to 55.69 microseconds (+3.0%); that 1.6-microsecond difference is
too small to establish a consistent regression. All individual samples remain
in the evidence report.


The CLI comparisons use the same 12 one-MiB Silesia prefixes with `-mr`, eight
alternating pairs and one excluded warmup per executable/operation. Per-child
wall time, CPU time and peak RSS include process startup. Every extraction must
match independently hashed inputs; every archive must match after normalizing
only creation timestamps and their dependent header checksum. Verification is
outside timing. Builds, tests and diagnostic workloads do not overlap timings.

Results apply to macOS ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO and one codegen
unit. Warm OS caches are used, without CPU affinity or fsync. Short timings are
sensitive to system activity. Compare paired runs rather than absolute timings
from separate reports; other CPUs and input distributions can behave differently.

## Validation

- **71/71 frozen RLE archive cases pass**, covering every `-mr` case in the
  expanded, gate and corpus manifests, including full Silesia, solid/ZIP inputs,
  passwords, long-run boundaries and empty directories. Normalized archives and
  every serialized region match. Frozen and new archives both verify and extract:
  **142/142 decoding checks**.
- **14 focused tests pass in both debug and release**, including CRC checks and
  the original UHARC 0.4 basic decoder fixtures. **10 archive/operation-isolation
  integration tests** pass in release, for **38 test executions** total.
- Formatting, workspace/all-target Clippy with warnings denied, and `git diff
  --check` pass.
- Candidate and frozen-reference executable hashes remain unchanged through
  parity and the final benchmark comparisons. Only the RLE decoder and its tests
  differ in the core crate from the step 3 snapshot.


The new boundary tests cover every selector and all four escape states, literal
prefixes around block boundaries, truncated tokens, oversized runs, output
limits, sentinel bytes and preservation of decoded prefixes on error. Every
byte value is also checked at 16 alignments with five different filler values,
including zero and high-bit bytes. Existing zero-length, long-run and trailing
input behavior remains covered.

Validation is scoped to RLE and its archive/legacy integration. The earlier
731-case replay remains in the steps 1–2 report; other codec suites and
cross-platform runtime checks were not repeated.

[Machine-readable evidence](rust-performance-04.json) retains executable/source
identities, all paired samples, diagnostic sources and results, discarded
variants, test logs and per-case parity outcomes. Historical reports are unchanged.
