# Legacy/NEON task 13 — descending fallback search

Date: 2026-11-30. Task 13 complete; task 14 is pending.

Retain detached block reductions for UHA03/UHA04 LZP and scalar block skipping
for UHA04 ALZ. Four larger UHA04 LZP cases use 4.15–7.92% less CPU in the primary
pass and 4.74–10.76% less on confirmation; random LZP extraction uses 8.02–10.84%
less CPU across both formats and final passes. Two larger-dictionary ALZ cases
use 2.46–5.04% less CPU, while full mixed ALZ gains stay around 0.68–2.06%.
Small cases remain mixed, including regressions. Reject the PPM and modern
LZP/ALZ integrations; keep five independent tests.

The unchanged 12 MiB modern `mx` control costs 5.09% elapsed / 5.27% CPU for
extraction in the first pass, then changes by −0.15% / −0.41% on repeat.
Compression changes by +1.39% / +1.38%, then −3.34% / −3.31%. This does not
establish a persistent modern improvement or regression. The binary is unchanged
between passes, and source/assembly checks do not establish the cause of the
variation. No combined average hides these controls.

This experiment changes fallback selection after row formation. Task 12's masked
rows, direct group/Fenwick searches, adaptive updates, exclusions, costs, interval
ordering and error boundaries stay intact. No allocation, unsafe code, dependency,
CPU dispatch or public API is added. Native ARM64 results do not establish gains
on other architectures. GitHub Actions remain disabled; this task is committed
separately, without a push.

## Identities and method

Base `33ea1ca33867b256c93370e53e9d80cb90695ee5`, branch `codex/legacy-neon-experiments`. Native Apple M3 Max,
Rust 1.98.1 / LLVM 22.1.8, ordinary release thin LTO and one codegen unit. No native
CPU flags, PGO or production vectorization overrides. Initial source/compiler/OS
metadata and all source manifests are retained. C references stay separately
pinned; newer upstream remains `dde87c26501855069580ea44359b00519f9e4eaf`.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | c55a64067f9470d1b52a880d0baf9675806cea3dc467eb489d2504766769f9e9 | 1418576 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| final Rust | 7a8f280abf9bb4958b76384614dda27052bf7f27a86d48df5430be5b53b2586a | 1418896 |

Each archive comparison has one excluded warmup per binary and eight alternating
measured pairs. The task contains 934 archive comparisons,
14,944 measured processes and 1,868 warmups.
Every sample records wall/CPU time, peak RSS, archive size/hash and correctness.
Output cleanup, tree hashes and verification occur outside child timing. Builds,
tests and profiles run separately from timings. Negative percentages below mean
less time, `100 * (candidate/reference - 1)`; cells show **elapsed / CPU**.

Kernel timings use 262,144 calls per process, with the same warmup/pair convention.
There are 120 kernel comparisons, 1,920
measured processes and 240 warmups. Kernel gains explain a
mechanism; archive measurements determine retention.

## Profile and candidate mechanisms

A diagnostic baseline verifies all 219 original trees and profiles modern `mz`,
`m1` and `mx` compression/test on normal and skewed inputs: 231 operations total.

| Fallback search | Calls |
| --- | --- |
| legacy03.lzp.search | 54,962 |
| legacy03.ppm.search | 4,481 |
| legacy04.alz.search | 306,953 |
| legacy04.lzp.search | 543,483 |
| legacy04.ppm.search | 216,331 |
| modern.lzp.search | 63,995 |
| modern.alz.search | 34,367 |
| modern.ppm.search | 65,480 |

Selected rows comprise 5,107 sparse (at most 16 eligible
symbols), 499,285 mixed and 785,660 dense
(at least 192 eligible symbols) cases. All 16 selected-block buckets occur.
Instrumentation spans include surrounding work and bookkeeping; do not add these
durations or treat them as ordinary archive throughput.

The accepted baseline already uses 16-symbol block totals in modern LZP and ALZ.
Legacy callers and modern PPM scan their fallback weights linearly. The first
candidate computes sums only for reached blocks, then scans the selected block.
Its ordinary CLI helper uses scalar unrolled loads/adds and reuses those values
for resolution. Improvements from that build are algorithmic block skipping,
not evidence of newly emitted NEON.

The separate hierarchical candidate groups four existing block totals before
resolving a block and symbol in descending order. It preserves the modern callers'
row and block construction. Task 7's rejected direct LZP search remains a separate
historical control; this task does not replace or re-label that experiment.

A detached formulation separates the block-sum loop from final scalar resolution.
The final LZP helper emits 16 widened NEON block reductions, each using
`uaddl.4s`, `uaddl2.4s`, `add.4s` and `addv.4s`, followed by scalar interval
resolution. The ALZ helper keeps summation beside resolution and emits scalar
loads/adds. Its archive measurements favor this form. The final CLI is only
320 bytes larger than the baseline. These formulations change both grouping
and generated instructions, so their gains are not SIMD-only attribution.
Task 6's stable safe-code experiment path remains applicable;
no SIMD dependency or unsafe architecture API is introduced.

## Correctness

Three new caller tests first pass the original production implementation in debug
and release. They check sparse and dense rows, exclusions on block edges (including
PPM duplicate exclusions), both edges of every eligible interval, exact model rows,
reader position and future uniform reads. Two helper tests compare both retained
implementations against each other and
against independent u64 suffix intervals and literal wrap-sensitive cases.
They catch changed descending order, non-strict comparisons, zero-block mistakes,
truncated sums and invalid block skips across a 16-bit wrap.

The initial standalone preflight verifies 5,896,584 search results before timing.
It covers rotations, zero/singleton/sparse/dense/maximal rows, exclusions, block
and symbol boundaries, wide totals and invalid points, in both accumulator modes.
The detached probe verifies another 6,879,348 results. Its CPU time improves
in 23 of 24 configurations against scalar block skipping (up to 50.82%), but
one sparse, early-hit wrapped case costs 12.31% more CPU time. This unfavorable
kernel control remains in the evidence.

A block can be skipped only when its end does not exceed the 16-bit boundary in
a wrapping caller. Otherwise scalar resolution preserves each comparison before
wrapping. All u16 weights widen before summation: a row is at most 16,776,960,
within u32. Existing frozen model/stream tests check costs and coder transitions;
archive trees cover filters, dictionary wrap, solid members and errors.

All 14 isolated/final candidate builds pass 73 debug and 73 release core tests,
formatting, all-target/all-feature workspace Clippy with warnings denied, an
ordinary release build, and all 219 original archive trees. The final build also
passes 254 release workspace tests, with two subprocess fixtures intentionally
ignored and exercised by their parent tests. The final completion gate repeats
all 73 release core tests. A fresh full workspace debug run was not performed.

Affected modern replay passes 112 PPM cases on each of the scalar and detached
PPM builds, 91 LZP cases on its hierarchical build, and 290 ALZ cases on its
hierarchical build. Final modern production is byte-for-byte identical in source
to the baseline; six final input/mode combinations verify normalized compressed
bytes against frozen C and extracted trees, with 16 modern comparisons including
the confirmation. This is scoped validation, not a fresh 731-case final replay.
The final source audit checks all 238 Rust/Cargo files: seven differ, including
three test-only modern files, and the existing probability functions are intact.

Original coverage is still 48 UHA02, 68 UHA03 and 103 UHA04 archives. Valid original
UHA03 method-78/79 acquisition remains deferred. All selected C legacy rows verify;
frozen C is used only for UHA04. Modern Rust normalized compressed bytes match
frozen C, and extracted trees verify. Newer C's validity and byte equality are
recorded separately: all selected newer-C modern preflights are valid, but their
normalized archives differ from frozen C. They are not the byte oracle.

## Decisions and archive results

The legacy PPM candidate expands `Frequencies::decode_symbol` from 934 to 4,838
assembly lines in both scalar and detached builds, even though the direct-search
and row-building source is unchanged. LLVM reoptimizes the enclosing caller.
The final restored PPM caller is back to 934 lines; no archive result is attributed
solely to the added vector instructions.

Rejected controls are material: scalar PPM04's full mixed CPU reduction shrinks
from 9.53% to 1.23% on confirmation, while its executable case costs 2.06% then
4.87% more CPU. Modern scalar PPM extraction costs 5.19% more CPU on the 12 MiB
input despite small normal-input gains. A similar cost also appears in the final
control with the original modern PPM source, so this result does not isolate a
PPM-helper penalty; the decision also rests on the inconsistent smaller gains.
Modern LZP's hierarchical search costs
1.73% / 6.02% / 5.28% more CPU on normal / skewed / wrap extraction; modern ALZ
stays roughly neutral. Detached ALZ does not consistently beat the scalar form.
All are rejected, with their complete comparisons preserved.

| Candidate | Decision | Reason |
| --- | --- | --- |
| lzp04v | retained | Four larger final cases use 4.15–7.92% less CPU, then 4.74–10.76% less on confirmation. Random extraction uses 10.33% then 10.84% less CPU. Small inputs include regressions. |
| lzp03v | retained | Final random extraction uses 9.85% then 8.02% less CPU. Small cases are mixed. The widened NEON helper is verified in the final executable. |
| ppm03 | rejected | Most archive results remain within about 1% CPU. Only 4,481 fallback calls occur across the legacy corpus. No convincing integration gain. |
| lzp04 | superseded | Scalar blocks improve larger/random cases; detached NEON improves full mixed and random results further, so test the detached form in the final build. |
| ppm04 | rejected | Full mixed CPU gain shrinks from 9.53% to 1.23% on confirmation; executable cost grows from +2.06% to +4.87%. Caller code grows from 934 to 4,838 assembly lines. Other rows are mixed. |
| lzp03 | superseded | Scalar blocks improve random extraction, but detached NEON variant is selected for final confirmation; preserve as algorithmic control. |
| ppmv | rejected | Normal compression changes by −0.28% CPU and extraction by +1.02%; random changes by +3.80% / −5.29%, with mixed skewed-input results. All 112 parity cases pass, but generic kernel gains do not justify the integration. |
| ppm | rejected | Normal encoding gains shrink from 2.52% to 1.12% CPU; the 12 MiB control costs 5.19% CPU for extraction. A similar temporary cost also occurs in the final build with original PPM source, so this does not isolate the PPM helper. Smaller gains remain inconsistent; original modern PPM is restored. |
| ppm04v | rejected | Full mixed CPU changes from −0.17% to −5.36%; executable costs +0.49% then +3.14%, with mixed media/dictionary cases. The caller still expands to 4,838 assembly lines. No stable integration benefit. |
| alz04v | rejected | The detached form does not consistently beat scalar block skipping in ALZ: full mixed gains remain near 0–3%, and some dictionary/text gains fail confirmation. Retain scalar load reuse. |
| vector-probe | completed probe | Detached reduction emits widened NEON and passes 6,879,348 independent checks. CPU time improves in 23/24 configurations, with a 12.31% penalty in one sparse early-hit wrapped case. Five callers were evaluated; archive evidence selected two LZP integrations. |
| alz04 | retained | Final larger-dictionary CPU reductions repeat: alz2_md64 2.89% then 2.46%; md32m_m3 4.74% then 5.04%. Full mixed modes use 0.68–2.06% less CPU across final passes. Small text changes from −4.40% to +4.44%; retain the limited larger-input gain with this variability. |
| lzp | rejected | Hierarchical search of existing block totals gives no consistent extraction benefit: normal+1.73%, heavy+6.02%, wrap+5.28% CPU. Unchanged encoding controls also regress (normal+3.64%, random+8.46%). Restore original modern LZP search; retain measurements without attributing whole-binary effects solely to the kernel. |
| alz | rejected | Hierarchical search of existing block totals provides no modern ALZ extraction gain: normal m1/m2/m3 CPU +0.35/+0.68/+0.86%, wrap +0.09%; other controls mixed. All290 affected parity cases pass. Keep the original blocked search. |

### Final legacy comparisons

| Archive | Previous Rust | Frozen C | Newer C |
| --- | --- | --- | --- |
| UHA03 filt_fax_mz.uha | -4.39% / -3.28% | — | -6.79% / -9.30% |
| UHA03 lzp_md1.uha | +0.52% / +0.51% | — | +4.18% / +4.38% |
| UHA03 lzp_small.uha | -3.45% / -2.29% | — | +18.82% / +20.69% |
| UHA03 lzp_small_md1.uha | -3.70% / -4.08% | — | +10.47% / +14.03% |
| UHA03 single_image_mz.uha | +0.34% / -0.72% | — | +7.23% / +9.26% |
| UHA03 single_random_mz.uha | -9.77% / -9.85% | — | -71.55% / -76.76% |
| UHA03 single_sound_mz.uha | +0.14% / -2.05% | — | -6.67% / -7.56% |
| UHA03 single_text_mw.uha | +3.66% / +2.14% | — | +11.07% / +11.36% |
| UHA03 single_text_mz.uha | +0.27% / +0.50% | — | +3.62% / +3.53% |
| UHA03 single_zeros_mz.uha | -0.51% / +1.34% | — | +7.70% / +8.51% |
| UHA02 R02TEXT1.UHA | -0.77% / -2.42% | — | +13.83% / +21.52% |
| UHA04 filt_exe_mz.uha | -7.37% / -7.86% | -53.82% / -54.79% | -47.12% / -48.09% |
| UHA04 filt_fax_mz.uha | -1.51% / -1.48% | -10.06% / -12.43% | +3.00% / +2.48% |
| UHA04 filt_media_mz.uha | -6.58% / -4.60% | -53.82% / -55.37% | -47.32% / -48.72% |
| UHA04 full_m0_mmoff.uha | +9.92% / -2.33% | +14.13% / +22.09% | +20.98% / +32.74% |
| UHA04 full_mz_mmoff.uha | -6.00% / -7.92% | -58.09% / -59.15% | -52.51% / -53.88% |
| UHA04 full_mz_mmon.uha | -3.64% / -4.15% | -49.40% / -50.60% | -42.15% / -43.74% |
| UHA04 lzp_md1.uha | -4.17% / -2.46% | -10.77% / -12.71% | +8.03% / +7.25% |
| UHA04 lzp_md32m.uha | -1.29% / -1.92% | -34.94% / -35.74% | -19.77% / -21.01% |
| UHA04 lzp_small.uha | -3.65% / -3.72% | -5.17% / -3.17% | +24.91% / +30.99% |
| UHA04 lzp_small_md1.uha | -0.67% / -1.07% | -4.73% / -4.65% | +21.94% / +22.77% |
| UHA04 single_image_mz.uha | -0.50% / -3.44% | +2.43% / -0.97% | +6.87% / +20.70% |
| UHA04 single_random_mz.uha | -7.14% / -10.33% | -68.87% / -73.44% | -67.22% / -73.06% |
| UHA04 single_sound_mz.uha | +0.96% / +1.25% | -13.98% / -14.25% | +9.31% / +9.85% |
| UHA04 single_text_mw.uha | +3.87% / +7.00% | +7.05% / +8.40% | +12.47% / +18.37% |
| UHA04 single_text_mz.uha | +3.09% / +0.76% | -7.39% / -8.16% | +14.27% / +12.98% |
| UHA04 single_zeros_mz.uha | +4.02% / +6.20% | -1.33% / +1.90% | +5.64% / +17.15% |
| UHA04 alz2_md64.uha | -2.20% / -2.89% | -28.08% / -29.33% | -24.69% / -26.28% |
| UHA04 alz_mm_all.uha | +0.06% / +0.19% | -7.66% / -7.90% | -1.87% / -1.10% |
| UHA04 alz_mm_b24_wav.uha | -3.30% / +0.31% | -17.86% / -23.93% | -14.38% / -18.06% |
| UHA04 alz_mm_c32_bmp.uha | -1.29% / +0.47% | -9.24% / -12.76% | -0.21% / +0.53% |
| UHA04 alz_mm_g16_bmp.uha | +3.40% / +3.61% | -6.17% / -10.95% | +6.91% / +2.47% |
| UHA04 alz_mm_g8_bmp.uha | -0.89% / -1.97% | +1.10% / +3.03% | +10.37% / +8.50% |
| UHA04 alz_mm_m16_wav.uha | +2.46% / +3.62% | +5.26% / +7.85% | +16.95% / +20.96% |
| UHA04 alz_mm_m16b_wav.uha | +5.81% / +5.79% | +1.67% / +0.06% | +6.22% / +10.79% |
| UHA04 alz_mm_pic24_bmp.uha | -3.27% / -1.93% | -6.83% / -9.69% | -7.14% / -6.46% |
| UHA04 alz_mm_small_wav.uha | +1.03% / -2.51% | +0.85% / +5.38% | +6.28% / +9.33% |
| UHA04 alz_mm_snd_voc.uha | -5.37% / -3.71% | -1.70% / -2.78% | +7.11% / +13.90% |
| UHA04 alz_mm_sound_wav.uha | +0.42% / +0.07% | -5.98% / -5.55% | -1.98% / -1.43% |
| UHA04 full_m1_mmoff.uha | -1.22% / -1.14% | -19.72% / -19.82% | -16.99% / -17.46% |
| UHA04 full_m1_mmon.uha | -1.30% / -1.48% | -18.78% / -20.13% | -14.63% / -15.00% |
| UHA04 full_m2_mmoff.uha | -1.30% / -1.49% | -18.77% / -19.00% | -17.28% / -17.60% |
| UHA04 full_m2_mmon.uha | -1.81% / -2.01% | -19.74% / -20.54% | -15.33% / -16.07% |
| UHA04 full_m3_mmoff.uha | -0.84% / -0.90% | -17.79% / -18.32% | -15.99% / -16.57% |
| UHA04 full_m3_mmon.uha | -1.57% / -1.75% | -20.00% / -20.55% | -15.61% / -15.93% |
| UHA04 md1_m1.uha | -4.76% / -3.16% | -3.99% / -5.00% | -3.05% / +0.75% |
| UHA04 md32m_m3.uha | -3.99% / -4.74% | -27.70% / -29.49% | -25.42% / -27.68% |
| UHA04 pw_m2.uha | +1.98% / +1.29% | +3.95% / +3.41% | -2.66% / +2.65% |
| UHA04 pwph_m2.uha | -7.75% / -8.69% | -8.51% / -9.61% | +3.41% / +6.08% |
| UHA04 single_image_m1.uha | +4.01% / +2.56% | -7.55% / -10.41% | +10.93% / +8.77% |
| UHA04 single_random_m1.uha | +1.41% / +3.65% | +0.08% / +1.49% | +13.87% / +14.42% |
| UHA04 single_sound_m1.uha | +0.90% / -0.01% | -7.30% / -8.54% | +1.85% / +0.56% |
| UHA04 single_sound_m2.uha | -0.71% / +0.16% | -7.16% / -8.90% | +2.22% / +2.01% |
| UHA04 single_sound_m3.uha | -1.25% / -2.06% | -10.94% / -9.42% | -0.80% / -0.01% |
| UHA04 single_text_m1.uha | -0.09% / -4.21% | +4.39% / +1.74% | -1.69% / +1.76% |
| UHA04 single_text_m2.uha | -6.79% / -5.18% | +8.61% / +6.24% | +11.11% / +9.18% |
| UHA04 single_text_m3.uha | -4.43% / -4.40% | -9.43% / -11.59% | +16.43% / +13.95% |
| UHA04 single_zeros_m1.uha | -6.13% / -8.52% | -3.59% / -5.64% | +0.97% / +10.21% |

### Legacy confirmation

| Archive | Previous Rust | Frozen C | Newer C |
| --- | --- | --- | --- |
| UHA03 lzp_md1.uha | +1.06% / +1.69% | — | — |
| UHA03 lzp_small.uha | -3.21% / -3.91% | — | — |
| UHA03 lzp_small_md1.uha | -0.46% / -0.26% | — | — |
| UHA03 single_image_mz.uha | +3.23% / +1.87% | — | — |
| UHA03 single_random_mz.uha | -4.44% / -8.02% | — | — |
| UHA03 single_text_mz.uha | -4.80% / -4.71% | — | — |
| UHA03 single_zeros_mz.uha | +3.36% / +2.03% | — | — |
| UHA02 R02TEXT1.UHA | -0.55% / +0.91% | — | — |
| UHA04 filt_exe_mz.uha | -5.28% / -5.89% | — | — |
| UHA04 filt_media_mz.uha | -3.32% / -4.74% | — | — |
| UHA04 full_m0_mmoff.uha | +3.20% / +4.25% | — | — |
| UHA04 full_mz_mmoff.uha | -10.33% / -10.76% | — | — |
| UHA04 full_mz_mmon.uha | -7.73% / -7.88% | — | — |
| UHA04 lzp_md1.uha | +3.20% / +2.28% | — | — |
| UHA04 lzp_md32m.uha | +0.43% / +0.26% | — | — |
| UHA04 lzp_small.uha | +2.76% / +1.18% | — | — |
| UHA04 lzp_small_md1.uha | +2.89% / +2.01% | — | — |
| UHA04 single_random_mz.uha | -9.68% / -10.84% | — | — |
| UHA04 single_text_mz.uha | -2.95% / +0.30% | — | — |
| UHA04 single_zeros_mz.uha | -1.16% / +0.58% | — | — |
| UHA04 alz2_md64.uha | -2.13% / -2.46% | — | — |
| UHA04 full_m1_mmoff.uha | -2.06% / -1.86% | — | — |
| UHA04 full_m1_mmon.uha | -2.10% / -2.06% | — | — |
| UHA04 full_m2_mmoff.uha | -1.46% / -1.41% | — | — |
| UHA04 full_m2_mmon.uha | +0.07% / -0.68% | — | — |
| UHA04 full_m3_mmoff.uha | -1.99% / -1.97% | — | — |
| UHA04 full_m3_mmon.uha | -1.48% / -1.51% | — | — |
| UHA04 md32m_m3.uha | -3.95% / -5.04% | — | — |
| UHA04 single_text_m3.uha | +1.72% / +4.44% | — | — |

### Modern controls

| Input / method / operation | Previous Rust | Frozen C | Newer C |
| --- | --- | --- | --- |
| normal / m1 / compress | +0.82% / +0.69% | — | — |
| normal / m1 / extract | -0.07% / +0.30% | — | — |
| normal / m2 / compress | +0.62% / +0.67% | — | — |
| normal / m2 / extract | +2.12% / +0.82% | — | — |
| normal / m3 / compress | +1.12% / +1.09% | — | — |
| normal / m3 / extract | -0.24% / -0.25% | — | — |
| normal / mx / compress | -0.03% / -0.04% | — | — |
| normal / mx / extract | -1.17% / -1.06% | — | — |
| normal / mz / compress | +0.92% / +1.01% | — | — |
| normal / mz / extract | +0.42% / +0.62% | — | — |
| large / mx / compress | +1.39% / +1.38% | — | — |
| large / mx / extract | +5.09% / +5.27% | — | — |

### Modern control confirmation

| Input / method / operation | Previous Rust | Frozen C | Newer C |
| --- | --- | --- | --- |
| normal / mx / compress | +0.27% / +0.38% | — | — |
| normal / mx / extract | +0.69% / +0.73% | — | — |
| large / mx / compress | -3.34% / -3.31% | — | — |
| large / mx / extract | -0.15% / -0.41% | — | — |

All isolated builds, rejected variants and confirmations remain in structured
evidence with raw samples and medians. Do not pool separate runs into one gain or
multiply these percentages by earlier tasks. Tiny inputs include process/filesystem
overhead; near-zero effects are provisional. RSS variation is preserved without
a memory-saving claim. Normal modern input is twelve 64 KiB Silesia prefixes;
other input identities and sizes, including skewed, random, tiny and wrap controls,
are in the evidence.

## Checkpoints and review

[Structured evidence](legacy-neon-13.json) embeds candidate patches, runner/probe
source, raw samples, source/compiler/binary/input identities, diagnostic profiles,
actual assembly, parity records, validation statuses and an artifact manifest.
Raw files remain under `build/legacy-neon-13/`. The initial snapshot, baseline-test
checkpoint, each `implementation-*` checkpoint and pinned executable precede long
checks. Per-case and per-comparison saves support resumption. `RESUME.md`, the final
immutable snapshot and `publication.json` identify the committed finish.

Author review checks widened bounds, wrap guards, descending order and strict
inequalities, exclusions, coder removal/cost state, private visibility, caller
isolation and generated-code attribution. No delegated or independent reviewer
was used. No workflow changes, cleanup of earlier artifacts or task-14 work is
included.

To reproduce, use the recorded offline Cargo environment, recorded base and
embedded stage patch. Restore sources with fresh mtimes, build and check executable
hashes; never infer a candidate from Cargo freshness. Existing timing rows resume
rather than being overwritten. Use fresh output directories for a new campaign.
The scripts preserve scalar, hierarchical and detached candidates separately.
The root README's previous full acceptance comparison remains historical; this
focused task does not replace that campaign with partial totals.
