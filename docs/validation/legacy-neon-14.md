# Legacy/NEON task 14 — ALZ longest-match comparison

Date: 2026-11-30. Task 14 complete; task 15 pending.

Retain the bounded 16-byte comparison after the existing first eight-byte check.
Repetitive-data compression uses 4.04–9.85% less CPU in the primary pass and
4.56–9.23% less on confirmation across ALZ fast/normal/best (`m1` / `m2` / `m3`).
Elapsed-time reductions are 3.88–7.95%, then 4.91–9.22%. Best-mode mixed-data
compression uses about 2% less CPU on both the 768 KiB and 12 MiB inputs;
fast/normal mixed results remain close to baseline. This is a workload-specific
gain, not a general codec-wide improvement.

Small controls remain mixed. Unchanged repetitive `m3` extraction costs 4.25%
elapsed / 2.78% CPU in the primary pass, then 1.34% / 1.18% on confirmation.
Its short runtime makes these percentages sensitive to process overhead; no
causal explanation or extraction gain is claimed. Random and wrap encoding
remain near baseline. Keep both new tests and the frozen full-decision trace.

The candidate changes only the bounded comparison used by ALZ binary-tree insertion.
The initial eight-byte check, candidate order, recent-distance scan, tree updates,
padding and parser choices remain intact. No unsafe code, dependency, allocation,
CPU dispatch or public API is added. Measurements apply to native Apple M3 Max;
no claim is made about other architectures. GitHub Actions remain disabled.

## Method and identities

Base `c6697668e56144f98edda274dc0c63a7a8b8a45f`, branch `codex/legacy-neon-experiments`. Ordinary Rust 1.98.1 /
LLVM 22.1.8 release, thin LTO, one codegen unit, no native flags or PGO.
Newer C remains pinned to upstream `dde87c26501855069580ea44359b00519f9e4eaf`.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 7a8f280abf9bb4958b76384614dda27052bf7f27a86d48df5430be5b53b2586a | 1418896 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| reduce16 | d64dc91f0fdbf988fc327964e3d2f0e7744150a33ea7556b028db80ede187629 | 1418896 |
| final Rust | d64dc91f0fdbf988fc327964e3d2f0e7744150a33ea7556b028db80ede187629 | 1418896 |

Each comparison excludes one warmup per binary, then runs eight alternating
measured pairs. Builds, tests and profiles do not overlap timings. Verification
and directory cleanup occur outside child timing. Samples retain wall/CPU time,
peak RSS, archive bytes/hashes, command/options and correctness. Negative changes
mean less time (`100 * (candidate/reference - 1)`), not throughput percentages.
Tables show **elapsed / CPU**. No aggregate average hides unfavorable workloads.

There are 124 archive comparisons (1,984
measured processes and 248 warmups) and
66 kernel comparisons (1,056
measured processes and 132 warmups). Kernel processes each
perform 4,194,304 bounded comparisons with black-boxed slices and checked results.
Their common non-inlined call boundary is distinct from the actual inlined CLI.

## Profile and generated code

An isolated diagnostic baseline profiles ALZ `m1` / `m2` / `m3` compression on
normal mixed, random, repetitive and 12 MiB mixed inputs. All twelve produced
archives extract to the expected trees with the pinned previous Rust binary.
Call counts and comparison-length buckets guide the experiment; sampled spans
include bookkeeping and enclosing work, so they are not ordinary throughput.

| Input | Mode | Prefix comparisons | Stop before eight bytes | 255-byte matches |
| --- | --- | --- | --- | --- |
| normal | m1 | 2,162,839 | 91.04% | 6,080 |
| normal | m2 | 3,453,880 | 89.53% | 12,006 |
| normal | m3 | 6,369,611 | 89.10% | 23,100 |
| random | m1 | 7,912 | 100.00% | 0 |
| random | m2 | 7,912 | 100.00% | 0 |
| random | m3 | 7,912 | 100.00% | 0 |
| repetitive | m1 | 237,398 | 0.00% | 237,398 |
| repetitive | m2 | 471,198 | 0.00% | 471,198 |
| repetitive | m3 | 917,221 | 0.00% | 917,221 |
| large | m1 | 52,598,209 | 92.81% | 33,617 |
| large | m2 | 83,513,573 | 91.36% | 63,686 |
| large | m3 | 141,535,436 | 90.25% | 119,995 |

The baseline uses eight-byte loads, XOR and trailing-zero count, with a bounded
byte tail. Two first probes keep the first eight-byte check and then use either
16-byte array equality or a u128 XOR. Both still compile to scalar instructions.
A third formulation reduces bytewise XOR with bitwise OR and resolves a differing
block with two ordered little-endian u64 comparisons. Its ordinary CLI emits
`cmeq.16b`, `mvn.16b` and `umaxv.16b` in `Search::insert`.

The baseline insert has 360 disassembly lines; the candidate has 469.
`Search::scan`, `include_match` and `prefer_current` retain 329, 66 and 125 lines,
respectively. Instruction counts do not establish speed. The NEON probe uses
19.55–19.65% less CPU for equal/last-byte-different 255-byte inputs, but costs
16.38–16.49% more for mismatches at offsets 8 or 15. Mixed inputs overwhelmingly
stop before eight bytes, while repetitive inputs are favorable to wider blocks.
The u128 control gains up to 21.47% on long equality but has no emitted NEON.
Similar scalar gains show that wider grouping also matters; the measured change
is not attributed solely to SIMD instructions.
All controls and every measured kernel case remain in structured evidence.

## Correctness and scope

Two tests were added before production changes. The byte-iterator oracle checks
independent left/right alignments, every mismatch lane, unequal slice bounds,
empty inputs, tails and exact allocations. Long equality and late mismatches
reach 4,096 bytes. Existing tests also cover overlap, short periods, all search lengths through 255 and first-differing bits.

A frozen trace records 49,128 full search decisions from the pinned baseline,
including length, token, slot and distance for original/cached scans and the
parser preference result. It covers three levels, two small dictionaries, four
2,048-byte patterns, skipped/included positions, circular tree slots and padded
input tails. The fixture manifest identifies the baseline source, generator,
driver and trace hashes. Expectations are frozen before candidate edits; they
are not generated by the candidate during tests. Existing frozen ALZ payload
tests and modern parity check complete encoder choices and exact bytes.

The standalone probes pass 8,726,592 and 11,635,456 independently checked results
before timing. The first candidate passes debug/release tests but Clippy flags
constant `chunks_exact(17)` calls in the new trace test. Typed `as_chunks::<17>`
fixes this test-only issue; the original snapshot, failed log/status and subsequent
checks remain preserved. The benchmark guard prevented timing that incomplete
build. No codec correctness failure was observed.

The retained candidate passes 75 debug and 75 release core tests, formatting,
all-target/all-feature workspace Clippy with warnings denied, all 219 original
legacy archive trees, and all 290 affected modern ALZ parity cases. That replay
covers fast/normal/best modes, filters, dictionaries, passwords, buffers, corpus
inputs, solid members and exact compressed bytes against frozen C.

The final build also passes 256 release workspace tests, with two subprocess
fixtures intentionally ignored and exercised by parent tests. The completion
gate repeats all 75 release core tests. Full workspace debug tests and the full
731-case modern replay were not rerun; the focused core/debug and affected
290-case scope is recorded explicitly. Eighteen archive input/mode combinations
pass preflight output checks against pinned references before timing. All 124
archive comparisons (108 primary plus 16 confirmations) and 66 kernel comparisons
are preserved. The final source audit verifies all 238 Rust/Cargo files: only
`shared/alz/search.rs` differs; its surrounding search/parser logic is intact.

Original coverage remains 48 UHA02, 68 UHA03 and 103 UHA04 archives. Valid original
UHA03 method-78/79 acquisition stays deferred. Modern compressed-byte equality
uses frozen C; newer C validity and equality are separately recorded. Its valid
different archives are not used as a byte oracle.

## Archive results

### reduce16 / primary

| Input / mode / operation | Previous Rust | Frozen C | Newer C |
| --- | --- | --- | --- |
| normal / m1 / compress | -0.43% / -0.52% | -25.32% / -25.73% | -20.25% / -20.38% |
| normal / m1 / extract | +0.08% / +0.16% | -9.75% / -10.34% | -7.51% / -8.58% |
| normal / m2 / compress | -0.20% / -0.27% | -21.83% / -21.95% | -16.55% / -16.84% |
| normal / m2 / extract | +0.49% / -0.08% | -10.06% / -10.70% | -8.47% / -9.15% |
| normal / m3 / compress | -2.17% / -2.19% | -20.01% / -20.20% | -15.60% / -15.75% |
| normal / m3 / extract | -0.28% / -0.43% | -10.44% / -11.02% | -7.60% / -8.01% |
| normal / mx / compress | -0.22% / -0.44% | -48.96% / -49.20% | -13.16% / -13.13% |
| normal / mx / extract | -0.36% / -0.70% | -4.47% / -4.58% | -3.80% / -3.89% |
| normal / mz / compress | +0.29% / +0.19% | -38.98% / -40.55% | -37.00% / -38.15% |
| normal / mz / extract | -0.57% / -0.35% | +4.97% / +4.96% | +6.25% / +6.45% |
| large / m1 / compress | -0.09% / -0.09% | -20.15% / -20.15% | -16.01% / -16.01% |
| large / m1 / extract | +0.46% / +0.40% | -10.17% / -9.20% | -7.63% / -7.75% |
| large / m2 / compress | -0.78% / -0.79% | -16.65% / -16.65% | -13.01% / -12.91% |
| large / m2 / extract | -0.77% / -0.72% | -10.36% / -10.37% | -9.62% / -9.69% |
| large / m3 / compress | -2.29% / -2.29% | -18.75% / -18.86% | -13.36% / -13.33% |
| large / m3 / extract | -0.56% / -0.22% | -9.88% / -9.80% | -9.17% / -9.20% |
| repetitive / m1 / compress | -3.88% / -4.04% | -5.01% / -4.31% | -1.62% / -1.72% |
| repetitive / m1 / extract | +0.08% / -0.66% | +7.27% / +11.81% | +11.90% / +15.34% |
| repetitive / m2 / compress | -5.32% / -6.37% | -6.99% / -7.48% | -5.68% / -5.91% |
| repetitive / m2 / extract | -2.50% / -0.59% | +10.82% / +10.42% | +10.47% / +13.96% |
| repetitive / m3 / compress | -7.95% / -9.85% | -9.55% / -10.06% | -8.30% / -9.15% |
| repetitive / m3 / extract | +4.25% / +2.78% | +9.78% / +11.10% | +12.80% / +16.37% |
| random / m1 / compress | +0.34% / -0.01% | -44.92% / -48.37% | -37.75% / -41.75% |
| random / m1 / extract | -1.27% / -1.96% | -10.81% / -13.22% | -9.03% / -11.04% |
| random / m2 / compress | +0.04% / +1.31% | -42.30% / -46.00% | -37.40% / -41.60% |
| random / m2 / extract | +1.25% / +1.44% | -12.47% / -15.28% | -11.08% / -12.73% |
| random / m3 / compress | +1.32% / +1.14% | -38.31% / -45.50% | -36.48% / -40.03% |
| random / m3 / extract | +0.15% / +0.89% | -12.62% / -15.47% | -10.93% / -13.52% |
| wrap / m1 / compress | -0.47% / -0.20% | -27.89% / -28.26% | -14.01% / -13.97% |
| wrap / m1 / extract | -0.19% / -0.18% | +0.02% / -0.36% | +1.00% / +1.27% |
| wrap / m2 / compress | +0.13% / +0.24% | -25.19% / -25.67% | -12.67% / -12.76% |
| wrap / m2 / extract | +1.03% / +1.09% | +5.19% / +5.50% | +0.37% / -0.11% |
| wrap / m3 / compress | +0.15% / +0.23% | -25.91% / -26.27% | -12.59% / -12.82% |
| wrap / m3 / extract | +0.29% / +0.20% | -0.09% / -0.34% | +0.66% / +0.58% |
| tiny / m1 / compress | +0.43% / -1.85% | -2.86% / -6.19% | +2.82% / +2.33% |
| tiny / m1 / extract | -0.64% / -1.38% | +1.48% / +1.91% | +8.86% / +12.86% |

### reduce16 / confirm

| Input / mode / operation | Previous Rust | Frozen C | Newer C |
| --- | --- | --- | --- |
| normal / m1 / compress | -1.20% / -1.06% | — | — |
| normal / m1 / extract | -0.50% / -0.79% | — | — |
| normal / m2 / compress | -0.46% / -0.43% | — | — |
| normal / m2 / extract | -0.77% / -0.94% | — | — |
| normal / m3 / compress | -1.93% / -1.91% | — | — |
| normal / m3 / extract | -0.14% / -0.09% | — | — |
| large / m3 / compress | -2.04% / -2.05% | — | — |
| large / m3 / extract | +0.68% / +0.68% | — | — |
| repetitive / m1 / compress | -4.91% / -4.56% | — | — |
| repetitive / m1 / extract | +1.76% / +1.28% | — | — |
| repetitive / m2 / compress | -6.75% / -6.85% | — | — |
| repetitive / m2 / extract | -0.87% / -1.37% | — | — |
| repetitive / m3 / compress | -9.22% / -9.23% | — | — |
| repetitive / m3 / extract | +1.34% / +1.18% | — | — |
| random / m2 / compress | -1.38% / -0.39% | — | — |
| random / m2 / extract | +1.64% / +1.10% | — | — |

Normal mixed input comprises twelve 64 KiB Silesia prefixes; large input uses
twelve 1 MiB prefixes. Input manifests preserve all hashes/sizes. Wrap controls
use `-md1 -b32`, and frozen metadata is disabled for byte comparisons. Tiny and
short/random controls include process/filesystem overhead. Small changes near
1–2% are provisional; RSS variability carries no memory-saving claim.

## Checkpoints and review

[Structured evidence](legacy-neon-14.json) embeds patches, runner/probe sources,
raw samples, source/compiler/binary/input identities, profiles, assembly, parity,
validation records and artifact hashes. The frozen trace and manifest live under
`tests/fixtures/rust-native/alz/search/`. Raw experiment artifacts remain in
`build/legacy-neon-14/` with `RESUME.md`, immutable initial/implementation/final
snapshots, pinned binaries and a post-commit `publication.json`.

Author review checks bounds, mismatch-byte ordering, tail behavior, overlapping
immutable windows, full search decisions, parser/source isolation and machine-code
attribution. No delegated or independent reviewer was used. No workflow changes,
cleanup of previous artifacts, push, or task-15 work is included.

To reproduce, use the recorded offline Cargo environment and base, apply the
embedded stage patch with fresh mtimes, and verify executable hashes. Existing
comparisons resume from saved pairs; use a new output directory for fresh
measurements. The root README's historical full acceptance comparison remains
unchanged; these focused measurements do not replace that campaign.
