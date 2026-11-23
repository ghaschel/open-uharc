# Performance step 5: range-output experiments

Date: 2026-11-23. **No production change retained.** Both experiments preserved
compressed output, but neither justified replacing the accepted step 4 writer.
The rebuilt executable and every core Rust source/test match that baseline.

The previous profiling report found 21 LZP output-capacity growth requests and
about 0.29 ms of growth time per instrumented encode. That evidence suggested
limited benefit from allocation changes; these experiments check actual release
compression rather than inferring a speedup from allocation counts.

## Experiments and measurements

1. **Preallocation:** reserve `input.len()` bytes before LZP, PPM and ALZ range
   encoding, using the existing fallible reserve API. Growth remains available
   when the encoded stream is larger than the estimate.
2. **Single-byte path:** split normal emission from delayed carry bytes, moving
   the uncommon pending-byte fill into a cold helper. Arithmetic, bounds/error
   handling and five-byte termination remain unchanged.

Each experiment uses four alternating pairs with one excluded warmup per binary
and operation, on the same 12 one-MiB Silesia prefixes. The table reports
compression wall-time medians; negative changes mean less time. Full extraction
control samples, CPU time, peak RSS, commands and output hashes are in the JSON.

| Experiment | Mode | Baseline seconds | Experiment seconds | Time change | Peak RSS MiB, baseline → experiment |
| --- | --- | ---: | ---: | ---: | ---: |
| Preallocate input-sized output | mz | 0.43450 | 0.44049 | +1.4% | 46.20 → 49.75 |
| Preallocate input-sized output | mx | 3.48243 | 3.45729 | -0.7% | 82.12 → 79.94 |
| Preallocate input-sized output | m3 | 3.32810 | 3.29430 | -1.0% | 122.46 → 123.77 |
| Separate pending-byte handling | mz | 0.41239 | 0.41457 | +0.5% | 45.47 → 47.84 |
| Separate pending-byte handling | mx | 3.22371 | 3.28848 | +2.0% | 82.66 → 85.21 |
| Separate pending-byte handling | m3 | 3.20425 | 3.27772 | +2.3% | 123.15 → 121.48 |

Preallocation does not consistently improve compression and increases measured
peak RSS for LZP and ALZ. The direct-byte experiment also fails to improve
compression across the three modes. These are screening results, not universal
claims about allocation costs or guarantees that a different strategy cannot help.

The separate range-coder microbenchmark covers uniform symbols, a long delayed
carry sequence, skewed binary intervals and a small metadata-like stream. Its
mixed timings do not establish a useful end-to-end improvement. In particular,
a faster small metadata microbenchmark is insufficient to justify a shared
writer change when full archive compression does not improve.

## Preserved implementation and validation

The accepted production executable remains SHA-256
`63fb2e480a125edda21be126f58c5a0eeafa61eb4a19423af28d873fd758c969`.
The LZP, PPM and RLE improvements from steps 2–4 remain intact. Only reports and
navigation links are added by this step; both experimental edits were reverted.

- **13 frozen range/LZP/PPM/ALZ tests passed for each experiment**, for **26 test
  executions**. They include independent reference streams, carry/fixed12 coding,
  malformed intervals, resets and codec output equality.
- Every benchmark compression matched the normalized archive and every
  extraction matched independently hashed inputs. Only creation timestamps and
  their dependent header checksum may normalize away.
- The restored release build matches the baseline executable byte for byte.
  All core source/test hashes also match. Formatting, workspace/all-target
  Clippy with warnings denied, and `git diff --check` pass.
- A full parity replay and new C comparison are unnecessary for a byte-identical
  restored executable. The accepted earlier reports remain the current evidence
  for production behavior and Rust/C performance.

Measurements are scoped to macOS ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO and
one codegen unit. Timings use warm caches without affinity or fsync; builds,
tests and other agent-controlled heavy work do not overlap them. Compare paired
results rather than absolute times from separate runs. Small differences and
very short microbenchmarks remain sensitive to system activity.

[Machine-readable evidence](rust-performance-05.json) preserves both source
variants, executable identities, all benchmark samples, test logs, diagnostic
source and reproduction instructions. The next target is archive data copying.
