# Performance step 3: PPM cost evaluation

Date: 2026-11-23. Baseline: the accepted steps 1–2 build, including its LZP
optimization (`1d2f06bff240395d78074c0bba1abe33c68e7857b88f0bbc20227558dae3588d`).

PPM's adaptive model repeatedly evaluates symbol costs while decoding. These
queries previously constructed a temporary 256-entry weight row and computed
two totals, then discarded the row. The new helper sums the excluded fallback
mass directly. It preserves duplicate-exclusion handling and the existing
16-bit modular calculation in the caller. The change also benefits encoding,
which uses the same cost evaluation.

Production changes are confined to
[`cost.rs`](../../crates/uharc-core/src/shared/ppm/cost.rs) and
[`probability.rs`](../../crates/uharc-core/src/shared/probability.rs).
The existing helper that returns a complete weight row remains available for
decoding paths that need it. Probability updates, coded intervals, output/error
behavior and safety checks are unchanged. No dependencies or model storage are
added; the preceding LZP optimization is retained.

## Profiling and experiments

The isolated Rust diagnostic build counted 8,242,505 literal calls, 9,485,548
cost evaluations and 18,178,359 entropy intervals per 12 MiB mixed-corpus decode.
The old weight-row helper ran 1,313,212 times across cost queries and novel-symbol
decoding. Only the cost-query uses are replaced by the new total calculation.

Inclusive sampled timings identify candidates; they overlap and are sensitive
to instrumentation and compiler behavior. Speed claims below come from normal
release executables. The [profiling guide](../../bench/profiling.md) and
[PPM diagnostic patch](../../bench/diagnostics/ppm-profile.patch) preserve the setup.

Two alternatives were evaluated and removed: static coder dispatch made the
four-pair extraction median about 2.3% slower; caching tree-search exclusion
weights produced no clear gain (about 0.1% less time). The direct-total version
reduced extraction time by 9.8% in its initial four-pair run. All preliminary
measurements remain in the evidence report; only the successful change ships.

## Final paired measurements

| Compared with | Operation | Baseline seconds | Optimized seconds | Time change |
| --- | --- | ---: | ---: | ---: |
| Previous Rust | Extraction | 2.38236 | 2.08800 | -12.4% |
| Previous Rust | Compression | 2.85485 | 2.59610 | -9.1% |
| Frozen C | Extraction | 2.06853 | 2.08590 | +0.8% |
| Frozen C | Compression | 4.83863 | 2.59044 | -46.5% |

The final Rust comparison measures **12.4% less extraction time** and **9.1% less
compression time**. CPU medians confirm the reduction: extraction 2.37913 →
2.08479 seconds; compression 2.85323 → 2.59438 seconds.

Compared with frozen C, extraction is within **0.8%** of its median time on this
workload; that small difference should be treated as near parity. Compression
uses **46.5% less time** than C. The larger C compression gap includes improvements
from earlier redesign work, not just this step.

The archive remains **3,722,562 bytes**, with normalized SHA-256
`aa72eeabf7ac18164b190d49180c8e963a3cab6a4836d5e5fbda03d048716bd5`.
Extraction peak-RSS medians are 54.91 → 54.90 MiB against previous Rust;
compression measures 82.01 → 82.59 MiB. The source change adds no model storage
or heap allocation; this run does not establish a peak-memory improvement.

The validated and benchmarked executable SHA-256 is
`4a23887a07d748b042064e637f0e5c88c98e8e523153b1a8642e62fc57473b1f`.

The workload is the same 12 one-MiB Silesia prefixes with `-mx`. Each comparison
uses eight alternating pairs and one excluded warmup per executable/operation.
Wall time, CPU time and peak RSS are measured per child. Normalized archive
equality and extracted input hashes are checked outside the timed interval.
Only creation timestamps and their dependent checksum may normalize away.
No builds or tests overlap the benchmark runs.

Results apply to macOS ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO and one codegen
unit. The runner uses warm caches without affinity or fsync. Use paired results,
rather than comparing absolute times across separate reports. Other CPUs and
corpora may have different performance.

## Validation

- **112/112 PPM archive cases pass**: all `-mx` cases from the three frozen
  manifests, including full Silesia files, solid/ZIP inputs, passwords, multimedia,
  options and Mozilla transition witnesses. Normalized archives and every region
  match. Both frozen and new archives verify and extract correctly:
  **224/224 decoding checks**.
- **22 core/PPM tests pass in both debug and release**, plus **10** archive and
  operation-isolation integration tests in release (**54 test executions**).
- Formatting, workspace/all-target Clippy with warnings denied, and a dry run of
  the saved profiling patch pass.
- Candidate and frozen-reference identities remain unchanged through parity and
  both final eight-pair comparisons. Only the two documented production source
  files differ from the step 3 baseline.

The new unit test checks the direct sum against the previous materialized-row
calculation across 256 model patterns and five exclusion lists, including
duplicates, boundary symbols and totals above 16 bits. Frozen PPM streams cover
multimedia, text, overlap, dictionary wrap, block transitions, malformed input,
reset/reuse and concurrent operations.

Coverage is scoped to the affected PPM paths. The preceding full 731-case replay
remains recorded in the steps 1–2 report; unrelated codecs, legacy 0.4 suites
and cross-platform runtime checks were not rerun for this change.

[Machine-readable evidence](rust-performance-03.json) retains executable/source
identities, all benchmark samples, diagnostics, rejected experiment diffs and
per-case parity results. Historical reports are unchanged.
