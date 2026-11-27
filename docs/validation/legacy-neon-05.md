# Legacy/NEON task 5 — UHA04 ALZ plain match copying

Date: 2026-11-27. Decision: **retain**. Task 5 only; tasks 6–28 remain pending.

Plain ALZ matches now copy contiguous ring chunks and update history in batches.
Text/password archives take **4.0–7.4% less elapsed time** across the primary and
confirmation runs. `alz2_md64` repeats a **4.3%** reduction; `single_zeros_m2`
repeats **7.6–8.7%**. Larger mixed workloads mostly change by about 0–2%; no broad
ALZ speedup is claimed. These are elapsed-time reductions, not throughput
percentages, and are not added to earlier task gains.

Short controls fluctuate, including apparent one-byte regressions that reverse
in a final sixteen-pair check. All unfavorable samples are retained below and in
[structured evidence](legacy-neon-05.json). No stable multimedia regression was
established. Memory allocation/state size is unchanged; the CLI is 64 bytes larger.

## Workspace and baseline

Main was fast-forwarded to `261bc063ae77b699117bfc4490838b7f4b880a25`, the merge of
[PR 2](https://github.com/ghaschel/open-uharc/pull/2). Work continues on
`codex/legacy-neon-experiments` in
`/Users/guilhermehaschel/.codex/worktrees/legacy-neon/uharc`.
The old performance checkout, binaries and raw evidence remain intact.
The freshly built native release exactly reproduces the accepted task-4 CLI.

A pre-existing shared `core.worktree` setting incorrectly made Git inspect main
from the linked worktree. Moving that setting into main's `config.worktree` and
enabling per-worktree config fixes both roots; main remains clean. The original
config is backed up locally. `implementation-corrected/` includes the new tests
and real diff, superseding the first implementation snapshot, whose Git-derived
file list omitted the untracked test file. Source-bound Cargo validation used the
actual current directory throughout. No source edits were made in main.

## Implementation and verification

Only production file `crates/uharc-core/src/decoders/legacy04/alz/mod.rs` changes.
`copy_match` keeps the original byte loop for multimedia groups and lengths below
four. Plain matches are bounded by both source and destination ring ends. A
one-byte period uses fill; other matches copy one initialized period and expand
it by doubling already produced bytes. One ordinary memmove is not equivalent
when distance is shorter than length. Chunk tails reconstruct the last four
history bytes; short ring-end fragments shift the existing history. All match
bytes advance dictionary, window, wrapping position and written count even when
the visible output ends partway through the match.

Distance/length validation, MRU/repeat updates, post-match exclusion lookahead,
model/coder ordering, multimedia predictors, allocation/errors, resets, filters,
progress and public APIs are preserved. No dependencies, unsafe code or explicit
SIMD were added; no NEON attribution is made. Modern codecs and encoders are
unchanged, so there is no affected opposite encoding direction.

Four new tests first passed against an unchanged scalar copy seam in debug and
release, then passed against batching. An independent immutable-period oracle
checks 14,700 combinations of ring size, position, distance, match length, visible
output and u32 position wrapping. It includes periods 1/2/3/4 and full-window,
1/2/3-byte history retention, repeated wraps, exact/partial output and canaries.
A preserved scalar expansion oracle checks future matches/literals and all nine
multimedia groups, including subsequent adaptive predictions. Existing independent
ALZ fixtures cover model levels, multimedia, malformed input, reuse, concurrency
and solid boundaries. No fixture was added or regenerated.

**227 workspace debug tests**, **10 focused release tests**, formatting and
all-target/all-feature workspace Clippy with warnings denied pass. The exact
candidate also extracts **219/219 original independent trees** (48 UHA02,
68 UHA03, 103 UHA04). Full modern parity is deferred to the next broad acceptance;
task 29 remains the historical 731-case validation of the merged baseline.
Valid UHA03 method-78/79 fixture acquisition remains deferred.

## Diagnostic profile

An isolated copy of baseline sources profiles all 45 original UHA04 ALZ archives,
with each extracted tree verified. It counts 641,144 plain matches and 7,438,265
plain bytes: 195,167 matches shorter than four bytes, 4,497 forward overlaps and
409 source/destination wraps. There are also 537,654 multimedia match bytes.
Eighteen archives exercise plain matches, 21 only multimedia matches and six no
matches. Timers sample every 128th copy; their overhead and instrumented CLI times
are diagnostic only, not ordinary throughput results.

## Ordinary release measurements

Apple M3 Max, native macOS ARM64, Rust 1.98.1 / LLVM 22.1.8; ordinary portable
release with thin LTO and one codegen unit, no native flags or PGO. All 45 ALZ
originals plus eight other UHA04 codec controls and two early-format controls were
measured. Each primary comparison has one excluded warmup per binary and eight
alternating measured pairs. Cleanup and independent SHA-256 tree checks happen
outside the timed child; native wait4 records user/system CPU and peak RSS.
Builds, tests and profilers finish before timing.

Primary: **163 comparisons** against preceding Rust, frozen C (UHA04 only), and
pinned newer C. Uncertain text gains and apparent control regressions warranted
**55 eight-pair Rust confirmations**. Four one-byte cases then received **sixteen
further pairs** after two apparent ALZ regressions. Totals: **3,616 measured
process samples and 444 excluded warmups**, all successful and tree-verified.
Every command, input hash, archive size, sample, log hash and reproduction script
is retained in the structured report and local `build/legacy-neon-05/` checkpoints.
Negative deltas mean less elapsed time or CPU. Differences around 1–2% remain
provisional; no aggregate hides individual regressions.

### Versus preceding Rust

Primary medians and percentage changes; confirmation percentages remain separate.
The `02/` and `03/` prefixes identify early-format controls; others are UHA04.

| Archive | Previous ms | Candidate ms | Elapsed Δ | CPU Δ | Confirm elapsed Δ | Confirm CPU Δ | RSS Δ KiB | Archive bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| alz2_md64.uha | 26.692 | 25.536 | -4.3% | -4.2% | -4.3% | -4.5% | +0 | 221765 |
| alz_mm_all.uha | 70.905 | 70.448 | -0.6% | -1.1% | -0.5% | -0.8% | -24 | 449214 |
| alz_mm_b24_wav.uha | 8.659 | 8.729 | +0.8% | +2.4% | +1.4% | -0.4% | -8 | 26852 |
| alz_mm_c32_bmp.uha | 10.007 | 10.131 | +1.2% | +2.5% | -0.0% | +0.2% | +16 | 8689 |
| alz_mm_c3_wav.uha | 10.202 | 10.296 | +0.9% | +3.6% | -1.6% | +0.7% | +0 | 59949 |
| alz_mm_g16_bmp.uha | 8.549 | 8.494 | -0.6% | -2.0% | +0.2% | +1.3% | +8 | 15076 |
| alz_mm_g8_bmp.uha | 9.895 | 9.900 | +0.0% | -1.5% | +2.4% | +0.6% | +0 | 28834 |
| alz_mm_m16_wav.uha | 10.554 | 10.726 | +1.6% | -0.2% | -1.6% | -0.8% | +0 | 46398 |
| alz_mm_m16b_wav.uha | 9.670 | 9.590 | -0.8% | -0.1% | -1.7% | -1.1% | +0 | 41235 |
| alz_mm_m8_wav.uha | 8.016 | 7.978 | -0.5% | -0.1% | +1.8% | +3.1% | +0 | 15994 |
| alz_mm_pic24_bmp.uha | 8.804 | 8.993 | +2.1% | +1.4% | -6.9% | -7.4% | +0 | 18764 |
| alz_mm_pic8_bmp.uha | 5.913 | 5.896 | -0.3% | -1.9% | -1.4% | -1.2% | +0 | 231 |
| alz_mm_s8_wav.uha | 9.769 | 9.888 | +1.2% | +4.3% | +0.2% | -1.0% | +0 | 31761 |
| alz_mm_small_wav.uha | 5.887 | 5.798 | -1.5% | -0.7% | -0.2% | -1.2% | -16 | 877 |
| alz_mm_snd_voc.uha | 8.652 | 8.675 | +0.3% | +2.7% | -2.6% | -4.0% | -16 | 23905 |
| alz_mm_sound_wav.uha | 14.844 | 14.923 | +0.5% | -0.6% | -1.0% | -0.7% | -16 | 68250 |
| alz_mm_st8_wav.uha | 9.350 | 9.418 | +0.7% | -0.7% | -1.0% | -0.7% | +8 | 24101 |
| filt_exe_mz.uha | 111.890 | 112.710 | +0.7% | +0.0% | +0.0% | -0.0% | -32 | 613114 |
| full_m0_mmoff.uha | 8.566 | 8.359 | -2.4% | -4.1% | +1.2% | +3.6% | +0 | 1263004 |
| full_m1_mmoff.uha | 84.166 | 83.883 | -0.3% | -0.7% | -2.5% | -2.1% | -8 | 534672 |
| full_m1_mmon.uha | 47.523 | 46.247 | -2.7% | -2.6% | -2.1% | -2.9% | +8 | 369444 |
| full_m2_mmoff.uha | 84.084 | 83.591 | -0.6% | -1.0% | -0.7% | -0.7% | +0 | 530925 |
| full_m2_mmon.uha | 46.477 | 45.452 | -2.2% | -1.9% | -1.4% | -1.7% | -8 | 365950 |
| full_m3_mmoff.uha | 83.508 | 83.019 | -0.6% | -0.7% | -1.9% | -2.0% | +0 | 528266 |
| full_m3_mmon.uha | 46.715 | 46.502 | -0.5% | -1.0% | -2.0% | -2.1% | -16 | 363338 |
| full_mr.uha | 8.815 | 9.193 | +4.3% | +1.1% | +1.0% | -1.1% | +0 | 1128738 |
| full_mw.uha | 15.109 | 14.849 | -1.7% | -0.5% | -1.2% | -1.6% | +0 | 582222 |
| full_mx_mmoff.uha | 281.596 | 282.795 | +0.4% | +0.4% | -3.3% | -3.4% | -48 | 363983 |
| full_mz_mmoff.uha | 106.364 | 106.518 | +0.1% | +0.1% | -1.6% | -1.6% | +0 | 582321 |
| md1_m1.uha | 9.365 | 9.403 | +0.4% | +4.4% | -1.0% | -0.4% | +8 | 45835 |
| md32m_m3.uha | 25.901 | 25.169 | -2.8% | -3.5% | -1.2% | -1.7% | +0 | 216716 |
| pw_m2.uha | 8.411 | 7.920 | -5.8% | -8.3% | -4.0% | -5.8% | -8 | 33180 |
| pwph_m2.uha | 8.088 | 7.734 | -4.4% | -8.2% | -5.1% | -6.5% | +8 | 33180 |
| single_image_m1.uha | 8.923 | 8.815 | -1.2% | -0.5% | +0.5% | +0.3% | -8 | 3488 |
| single_image_m2.uha | 8.481 | 8.587 | +1.3% | -0.9% | -0.4% | +1.1% | -8 | 3488 |
| single_image_m3.uha | 8.706 | 8.633 | -0.8% | +0.3% | +1.4% | -1.5% | +0 | 3488 |
| single_one_m0.uha | 5.288 | 5.385 | +1.8% | +4.9% | -5.4% | -2.8% | +0 | 73 |
| single_one_m1.uha | 5.084 | 5.448 | +7.2% | +4.5% | +2.9% | +2.8% | +0 | 78 |
| single_one_m2.uha | 5.617 | 5.384 | -4.2% | -3.2% | -2.9% | +7.1% | +0 | 78 |
| single_one_m3.uha | 5.911 | 6.068 | +2.6% | +2.7% | +3.0% | +0.6% | +0 | 78 |
| single_random_m0.uha | 5.536 | 5.545 | +0.2% | +2.2% | -0.5% | +0.8% | +0 | 50076 |
| single_random_m1.uha | 8.747 | 8.822 | +0.9% | +1.0% | -1.0% | +0.5% | +0 | 50091 |
| single_random_m2.uha | 8.510 | 8.354 | -1.8% | -1.3% | +2.3% | -0.3% | +0 | 50091 |
| single_random_m3.uha | 8.835 | 8.676 | -1.8% | +1.4% | -3.3% | -3.0% | +8 | 50091 |
| single_sound_m1.uha | 15.063 | 15.094 | +0.2% | -0.0% | +1.1% | +0.1% | +0 | 68240 |
| single_sound_m2.uha | 15.179 | 15.196 | +0.1% | +0.6% | -1.0% | -0.8% | +0 | 68240 |
| single_sound_m3.uha | 15.279 | 15.108 | -1.1% | -1.1% | +1.6% | -0.6% | +0 | 68240 |
| single_text_m1.uha | 7.832 | 7.515 | -4.0% | -5.5% | -7.4% | -8.7% | +0 | 34980 |
| single_text_m2.uha | 7.782 | 7.469 | -4.0% | -5.2% | -4.2% | -7.8% | +0 | 33157 |
| single_text_m3.uha | 7.756 | 7.361 | -5.1% | -8.3% | -6.6% | -11.5% | +0 | 31119 |
| single_zeros_m1.uha | 5.883 | 5.836 | -0.8% | -2.5% | -1.1% | -1.1% | +0 | 91 |
| single_zeros_m2.uha | 5.981 | 5.529 | -7.6% | -8.3% | -8.7% | -7.5% | -8 | 91 |
| single_zeros_m3.uha | 5.891 | 5.980 | +1.5% | -0.6% | -2.0% | +0.9% | +8 | 91 |
| 02/R02TEXT1.UHA | 9.871 | 10.315 | +4.5% | +0.2% | +1.2% | +0.1% | +0 | 40760 |
| 03/pw_m2.uha | 11.396 | 11.392 | -0.0% | -1.6% | +0.6% | +1.1% | +0 | 36191 |

### Final one-byte confirmation

Sixteen further pairs. These cases execute no match copy. Their sign changes,
and the unchanged STORE control, show the sensitivity of millisecond-scale CLI
startup measurements; no tiny-file gain or consistent regression is claimed.

| Archive | Previous ms | Candidate ms | Elapsed Δ | CPU Δ |
| --- | ---: | ---: | ---: | ---: |
| single_one_m0.uha | 4.949 | 5.284 | +6.8% | +3.6% |
| single_one_m1.uha | 5.185 | 5.158 | -0.5% | -5.7% |
| single_one_m2.uha | 5.224 | 5.260 | +0.7% | +0.6% |
| single_one_m3.uha | 5.155 | 5.061 | -1.8% | -3.6% |

### Separate C comparisons

Primary release medians. Each reference has its own paired candidate measurements;
C comparisons describe current performance, not the gain attributable to task 5.
Positive percentages retain slower-than-C cases explicitly. Frozen C does not
support these early-format controls. The selected newer-C early trees verify;
its known wider UHA02 path-mapping limitations remain as documented in task 29.

| Archive | Reference | C ms | Rust ms | Elapsed Δ | CPU Δ | RSS Δ KiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| alz2_md64.uha | newer-c | 32.750 | 25.455 | -22.3% | -24.4% | +888 |
| alz2_md64.uha | frozen-c | 33.781 | 24.975 | -26.1% | -27.7% | -2816 |
| alz_mm_all.uha | newer-c | 71.889 | 71.480 | -0.6% | -0.8% | +2152 |
| alz_mm_all.uha | frozen-c | 76.241 | 70.292 | -7.8% | -8.3% | -504 |
| alz_mm_b24_wav.uha | newer-c | 9.909 | 8.480 | -14.4% | -18.3% | +896 |
| alz_mm_b24_wav.uha | frozen-c | 11.043 | 8.728 | -21.0% | -25.1% | -2104 |
| alz_mm_c32_bmp.uha | newer-c | 10.517 | 10.025 | -4.7% | -7.4% | +872 |
| alz_mm_c32_bmp.uha | frozen-c | 11.368 | 10.441 | -8.2% | -11.0% | -2240 |
| alz_mm_c3_wav.uha | newer-c | 9.353 | 10.412 | +11.3% | +10.7% | +880 |
| alz_mm_c3_wav.uha | frozen-c | 10.265 | 10.462 | +1.9% | +3.1% | -2176 |
| alz_mm_g16_bmp.uha | newer-c | 8.913 | 8.293 | -7.0% | -7.0% | +848 |
| alz_mm_g16_bmp.uha | frozen-c | 9.184 | 8.376 | -8.8% | -9.5% | -2232 |
| alz_mm_g8_bmp.uha | newer-c | 9.380 | 9.996 | +6.6% | +6.5% | +896 |
| alz_mm_g8_bmp.uha | frozen-c | 9.981 | 9.848 | -1.3% | -2.1% | -2176 |
| alz_mm_m16_wav.uha | newer-c | 9.492 | 10.580 | +11.5% | +14.8% | +880 |
| alz_mm_m16_wav.uha | frozen-c | 10.439 | 10.608 | +1.6% | +3.2% | -2176 |
| alz_mm_m16b_wav.uha | newer-c | 8.774 | 9.686 | +10.4% | +11.1% | +896 |
| alz_mm_m16b_wav.uha | frozen-c | 9.465 | 9.544 | +0.8% | +0.4% | -2168 |
| alz_mm_m8_wav.uha | newer-c | 7.632 | 8.044 | +5.4% | +6.9% | +880 |
| alz_mm_m8_wav.uha | frozen-c | 8.245 | 8.137 | -1.3% | -0.2% | -2168 |
| alz_mm_pic24_bmp.uha | newer-c | 9.196 | 8.985 | -2.3% | -3.4% | +848 |
| alz_mm_pic24_bmp.uha | frozen-c | 9.711 | 9.234 | -4.9% | -10.0% | -2256 |
| alz_mm_pic8_bmp.uha | newer-c | 5.012 | 5.542 | +10.6% | +24.2% | +896 |
| alz_mm_pic8_bmp.uha | frozen-c | 5.621 | 5.877 | +4.6% | +5.1% | -2088 |
| alz_mm_s8_wav.uha | newer-c | 8.909 | 9.897 | +11.1% | +13.8% | +880 |
| alz_mm_s8_wav.uha | frozen-c | 9.624 | 9.677 | +0.5% | +1.4% | -2160 |
| alz_mm_small_wav.uha | newer-c | 5.352 | 5.672 | +6.0% | +14.1% | +880 |
| alz_mm_small_wav.uha | frozen-c | 5.837 | 5.932 | +1.6% | +5.7% | -2064 |
| alz_mm_snd_voc.uha | newer-c | 8.037 | 8.858 | +10.2% | +14.2% | +872 |
| alz_mm_snd_voc.uha | frozen-c | 8.511 | 8.920 | +4.8% | +2.9% | -2160 |
| alz_mm_sound_wav.uha | newer-c | 14.783 | 14.769 | -0.1% | +2.1% | +896 |
| alz_mm_sound_wav.uha | frozen-c | 15.926 | 14.787 | -7.2% | -8.7% | -2400 |
| alz_mm_st8_wav.uha | newer-c | 8.231 | 8.939 | +8.6% | +10.3% | +872 |
| alz_mm_st8_wav.uha | frozen-c | 9.235 | 9.320 | +0.9% | -1.5% | -2184 |
| filt_exe_mz.uha | newer-c | 124.894 | 112.229 | -10.1% | -10.3% | +3136 |
| filt_exe_mz.uha | frozen-c | 140.433 | 111.389 | -20.7% | -21.1% | +744 |
| full_m0_mmoff.uha | newer-c | 6.829 | 8.620 | +26.2% | +36.5% | +880 |
| full_m0_mmoff.uha | frozen-c | 7.544 | 8.300 | +10.0% | +18.1% | -2112 |
| full_m1_mmoff.uha | newer-c | 97.849 | 83.350 | -14.8% | -15.6% | +2104 |
| full_m1_mmoff.uha | frozen-c | 99.747 | 82.737 | -17.1% | -17.9% | -568 |
| full_m1_mmon.uha | newer-c | 53.145 | 46.082 | -13.3% | -13.7% | +2112 |
| full_m1_mmon.uha | frozen-c | 56.412 | 46.121 | -18.2% | -18.6% | -560 |
| full_m2_mmoff.uha | newer-c | 97.692 | 82.414 | -15.6% | -15.9% | +2120 |
| full_m2_mmoff.uha | frozen-c | 99.427 | 82.063 | -17.5% | -17.6% | -560 |
| full_m2_mmon.uha | newer-c | 54.244 | 46.227 | -14.8% | -15.3% | +2128 |
| full_m2_mmon.uha | frozen-c | 56.215 | 45.880 | -18.4% | -19.3% | -528 |
| full_m3_mmoff.uha | newer-c | 98.170 | 82.101 | -16.4% | -16.8% | +2112 |
| full_m3_mmoff.uha | frozen-c | 100.294 | 82.237 | -18.0% | -18.2% | -560 |
| full_m3_mmon.uha | newer-c | 52.538 | 45.453 | -13.5% | -13.6% | +2144 |
| full_m3_mmon.uha | frozen-c | 55.495 | 45.241 | -18.5% | -18.7% | -552 |
| full_mr.uha | newer-c | 7.855 | 9.291 | +18.3% | +26.3% | +896 |
| full_mr.uha | frozen-c | 8.291 | 9.324 | +12.5% | +13.2% | -2096 |
| full_mw.uha | newer-c | 14.905 | 15.739 | +5.6% | +2.7% | +904 |
| full_mw.uha | frozen-c | 14.889 | 14.639 | -1.7% | -1.5% | -2144 |
| full_mx_mmoff.uha | newer-c | 280.302 | 283.964 | +1.3% | +0.8% | +1088 |
| full_mx_mmoff.uha | frozen-c | 302.358 | 280.307 | -7.3% | -7.3% | -952 |
| full_mz_mmoff.uha | newer-c | 121.953 | 108.002 | -11.4% | -11.6% | +2480 |
| full_mz_mmoff.uha | frozen-c | 134.483 | 105.472 | -21.6% | -21.9% | -144 |
| md1_m1.uha | newer-c | 9.313 | 9.122 | -2.1% | -5.6% | +856 |
| md1_m1.uha | frozen-c | 9.589 | 9.018 | -5.9% | -7.3% | -2288 |
| md32m_m3.uha | newer-c | 32.912 | 25.727 | -21.8% | -24.1% | +952 |
| md32m_m3.uha | frozen-c | 34.427 | 25.476 | -26.0% | -27.1% | -2992 |
| pw_m2.uha | newer-c | 7.517 | 7.683 | +2.2% | +2.0% | +848 |
| pw_m2.uha | frozen-c | 8.246 | 7.755 | -5.9% | -6.2% | -2520 |
| pwph_m2.uha | newer-c | 7.176 | 7.516 | +4.7% | +5.7% | +856 |
| pwph_m2.uha | frozen-c | 7.826 | 7.838 | +0.1% | -3.1% | -2512 |
| single_image_m1.uha | newer-c | 8.504 | 8.611 | +1.3% | +2.8% | +864 |
| single_image_m1.uha | frozen-c | 9.373 | 8.693 | -7.3% | -11.6% | -2216 |
| single_image_m2.uha | newer-c | 8.659 | 9.026 | +4.2% | +7.3% | +864 |
| single_image_m2.uha | frozen-c | 9.445 | 8.449 | -10.5% | -12.1% | -2224 |
| single_image_m3.uha | newer-c | 8.563 | 8.585 | +0.3% | +3.5% | +880 |
| single_image_m3.uha | frozen-c | 9.420 | 8.687 | -7.8% | -9.3% | -2240 |
| single_one_m0.uha | newer-c | 4.682 | 5.659 | +20.9% | +25.3% | +848 |
| single_one_m0.uha | frozen-c | 5.321 | 5.717 | +7.4% | +11.0% | -1712 |
| single_one_m1.uha | newer-c | 5.050 | 5.420 | +7.3% | +8.7% | +864 |
| single_one_m1.uha | frozen-c | 5.166 | 5.518 | +6.8% | +3.9% | -2096 |
| single_one_m2.uha | newer-c | 4.945 | 5.499 | +11.2% | +12.4% | +848 |
| single_one_m2.uha | frozen-c | 5.583 | 5.657 | +1.3% | +3.5% | -2096 |
| single_one_m3.uha | newer-c | 4.925 | 5.546 | +12.6% | +13.2% | +848 |
| single_one_m3.uha | frozen-c | 5.100 | 5.402 | +5.9% | +13.8% | -2096 |
| single_random_m0.uha | newer-c | 5.527 | 5.749 | +4.0% | +17.5% | +848 |
| single_random_m0.uha | frozen-c | 5.550 | 6.157 | +10.9% | +12.7% | -1712 |
| single_random_m1.uha | newer-c | 8.214 | 8.540 | +4.0% | +8.9% | +864 |
| single_random_m1.uha | frozen-c | 8.533 | 8.470 | -0.7% | +1.5% | -2192 |
| single_random_m2.uha | newer-c | 8.086 | 8.761 | +8.3% | +13.9% | +856 |
| single_random_m2.uha | frozen-c | 8.697 | 8.813 | +1.3% | -3.5% | -2184 |
| single_random_m3.uha | newer-c | 7.845 | 8.588 | +9.5% | +14.9% | +872 |
| single_random_m3.uha | frozen-c | 8.521 | 8.538 | +0.2% | -0.8% | -2192 |
| single_sound_m1.uha | newer-c | 14.927 | 14.929 | +0.0% | -0.9% | +872 |
| single_sound_m1.uha | frozen-c | 16.237 | 15.275 | -5.9% | -8.1% | -2384 |
| single_sound_m2.uha | newer-c | 14.919 | 14.981 | +0.4% | -0.1% | +896 |
| single_sound_m2.uha | frozen-c | 15.909 | 14.949 | -6.0% | -8.7% | -2392 |
| single_sound_m3.uha | newer-c | 15.270 | 14.905 | -2.4% | -0.7% | +880 |
| single_sound_m3.uha | frozen-c | 16.042 | 15.015 | -6.4% | -8.2% | -2400 |
| single_text_m1.uha | newer-c | 7.241 | 7.755 | +7.1% | +3.5% | +848 |
| single_text_m1.uha | frozen-c | 7.932 | 7.595 | -4.2% | -4.2% | -2512 |
| single_text_m2.uha | newer-c | 7.306 | 7.298 | -0.1% | +3.4% | +848 |
| single_text_m2.uha | frozen-c | 8.049 | 7.607 | -5.5% | -5.3% | -2520 |
| single_text_m3.uha | newer-c | 7.118 | 7.501 | +5.4% | +4.7% | +848 |
| single_text_m3.uha | frozen-c | 7.588 | 7.413 | -2.3% | -3.5% | -2496 |
| single_zeros_m1.uha | newer-c | 5.315 | 6.097 | +14.7% | +13.9% | +848 |
| single_zeros_m1.uha | frozen-c | 5.974 | 5.775 | -3.3% | -0.7% | -2272 |
| single_zeros_m2.uha | newer-c | 5.665 | 5.914 | +4.4% | +15.0% | +848 |
| single_zeros_m2.uha | frozen-c | 5.858 | 5.715 | -2.4% | +6.2% | -2264 |
| single_zeros_m3.uha | newer-c | 5.234 | 5.604 | +7.1% | +15.9% | +848 |
| single_zeros_m3.uha | frozen-c | 6.076 | 5.982 | -1.5% | -0.3% | -2264 |
| 02/R02TEXT1.UHA | newer-c | 8.420 | 9.930 | +17.9% | +23.8% | +248 |
| 03/pw_m2.uha | newer-c | 14.948 | 11.047 | -26.1% | -31.7% | +800 |

## Identities, reproduction and review

| Executable | SHA-256 | Bytes |
| --- | --- | ---: |
| previous-rust | `28f77466d11ec29efc81b3469b116b9d4dc190f05d1ac7b5d7af22f0e9a11064` | 1418512 |
| frozen-c | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` | 763480 |
| newer-c | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` | 1107304 |
| candidate-rust | `ac2089d46add10f6aac36e198cb013038fe6495d09306c6f8057a403c094b402` | 1418576 |

Newer C remains upstream `dde87c26501855069580ea44359b00519f9e4eaf`.
Source and compiler manifests, all test logs, baseline/candidate binaries,
initial/implementation checkpoints and validation checkpoint remain under
`build/legacy-neon-05/`. The structured report embeds the runners and their
artifact hashes. Fresh reruns should use a new output directory; existing runners
resume only matching source/binary identities and preserve completed samples.

From the recorded worktree, use
`CARGO_HOME=/Users/guilhermehaschel/Documents/Workspace/Personal/uharc/.worktrees/rust/build/cargo-home`
and `CARGO_NET_OFFLINE=true` for Cargo. Validation commands:

```sh
cargo test --workspace --all-features --locked
cargo test --release -p uharc-core --lib decoders::legacy04::alz::tests
cargo test --release -p uharc-core --test legacy04_models
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
cargo build --release --locked -p uharc-cli
python3 build/legacy-neon-05/validate.py
python3 build/legacy-neon-05/pre-benchmark.py
python3 build/legacy-neon-05/benchmark.py primary
python3 build/legacy-neon-05/benchmark.py confirmation
python3 build/legacy-neon-05/benchmark.py tiny-confirmation
```

Author self-review checked forward expansion rather than memmove semantics,
short histories, ring ends, full state advancement beyond visible output,
unchanged multimedia/error paths and post-copy lookahead. No unresolved finding.
This is not an independent review. The plan's baseline-first test and one-task
rules take precedence over generic skill progression/commit instructions.
GitHub Actions remain disabled; this experiment is uncommitted and unpushed.
