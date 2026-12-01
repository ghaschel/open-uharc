# Legacy/NEON task 23 — Multimedia predictor arithmetic

Date: 2026-11-30. Task 23 complete; task 24 follows under the user’s continuation request.

Rejected all three predictor-arithmetic rewrites. Modern ALZ and PPM archive changes
remain near noise, and the legacy caller has no consistent benefit. The exact accepted
production source is restored; three independent complete-state tests are retained.

Modern archive CPU changes against accepted Rust range from -0.89% to +1.00%; legacy
extraction ranges from -1.23% to +2.87%. These are individual-case results, not a
combined gain. Kernel changes range from −0.40% to +1.76%, with existing baseline
vectorization and identical legacy probe assembly. No repeat is justified to retain a
rewrite without a useful first-series improvement.

## Scope, build and attribution

Base `320a9256b88063594119d25f6c67ff8de1360c44`, branch `codex/legacy-neon-experiments`.
Task 22 was pushed and the exact remote commit verified before starting. The user
authorized uninterrupted continuation through fresh final acceptance/comparison in task
29, with separate commits and checkpoints. Historical task-29/30 pre-merge evidence is
preserved; it does not substitute for that fresh acceptance. GitHub Actions remain
disabled.

This experiment covers the five-term prediction sum in modern ALZ slot/six-way
predictors, modern PPM six-way/seven-way predictors, and legacy Channel::predict shared
by the legacy multimedia callers. Error accumulation, adaptation, period search, history
ordering, contexts and direction rules are unchanged. No future symbols are batched. No
unsafe code, dependencies, public API, feature dispatch or format changes are
introduced.

Native Apple M3 Max; ordinary Rust 1.98.1 / LLVM 22.1.8 release with thin LTO and one
codegen unit, no native target flags or PGO. Newer C stays pinned at
`dde87c26501855069580ea44359b00519f9e4eaf`. Performance on other architectures is not
established.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37 | 1435408 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| alz | fbb5f8db7a0af22ef74a91787bbba8a21415f9580e8617909b673d140023b03b | 1435408 |
| ppm | 744c6f94702b5d3d29ffabb25de986e8de2245bc6efc061eb29fa1bd91311541 | 1435408 |
| legacy | bc7e20edd6f25feba95df3edca2b3b2b57f53d2d224e6b352b3e5700094dcce1 | 1435408 |
| final Rust | 15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37 | 1435408 |

The candidate exposes four independent signed 32-bit products in a fixed array, then
reduces them and adds the fifth term. Modern arithmetic retains ordinary i32
multiplication/addition and signed division by sixteen, with the same bounded-state
behavior and checked debug operators. Legacy arithmetic explicitly preserves wrapping
products/additions before signed division. The legacy reduction is reassociated only
within wrapping arithmetic.

Each caller is integrated independently against the accepted task-22 Rust, with other
owners restored to baseline plus tests. The existing implementation already gives the
compiler independent products. Probe assembly contains mul.4s/addv.4s in ALZ and legacy,
while PPM uses scalar multiply-adds. The candidate does not add a new vector instruction
inventory; it changes modern register scheduling, and the complete legacy probe body is
identical after normalizing the crate name. An initial unmeasured probe omitted the
helper inline(always) attribute; its sources/statuses were preserved and corrected
probes rebuilt/retested before timing.

No new SIMD dependency is justified by these results. The final production source is
restored exactly; the rebuilt CLI must equal the task-22 executable byte for byte. Three
independent tests and all evidence remain.

Evidence contains 156 modern archive comparisons, 44 original-archive extraction
comparisons, 10 predictor-kernel comparisons and 4 failed reference preflight steps.
Every valid comparison uses one excluded warmup per executable/operation and eight
alternating measured pairs. Builds, tests and profilers remain outside timing. Negative
percentages mean less time: `100 * (candidate/reference - 1)`, not throughput gain.
Differences around 1–2% are provisional.

## Profiles and input selection

An isolated baseline instruments each prediction function separately. Fine-grained clock
overhead can dominate a short five-term sum; these spans identify call paths and counts
and do not establish the uninstrumented cost share. Initial generated media often select
simpler predictor classes and have zero calls to the targeted sum. They remain controls.
Mixed Silesia data and verified original UHA04 sound inputs exercise the targeted
functions.

The modern archive matrix therefore adds native-mono, native-sound and native-ppm inputs
extracted from pinned original UHA04 fixtures using accepted Rust, verified against
complete independent expected trees, and copied with recorded hashes. File naming is
normalized for modern comparisons while payload bytes remain exact. Profiles confirm the
intended ALZ/PPM slot and six-way callers are active; corresponding -mm- jobs have no
calls. Original legacy profiles retain both active and inactive archives, including the
UHA03 controls.

| Modern input / mode | Operation | CLI ms | Predictor calls / ms |
| --- | --- | --- | --- |
| stride1 / m1 | a | 35.908 | none |
| stride1 / m1 | x | 3.841 | none |
| stride1 / m1-off | a | 20.110 | none |
| stride1 / m1-off | x | 3.073 | none |
| stride1 / mx | a | 36.762 | none |
| stride1 / mx | x | 31.718 | none |
| stride1 / mx-off | a | 33.905 | none |
| stride1 / mx-off | x | 30.982 | none |
| stride3 / m1 | a | 17.270 | none |
| stride3 / m1 | x | 2.642 | none |
| stride3 / m1-off | a | 16.231 | none |
| stride3 / m1-off | x | 2.616 | none |
| stride3 / mx | a | 35.178 | none |
| stride3 / mx | x | 31.530 | none |
| stride3 / mx-off | a | 34.227 | none |
| stride3 / mx-off | x | 31.037 | none |
| stride4 / m1 | a | 16.907 | none |
| stride4 / m1 | x | 2.623 | none |
| stride4 / m1-off | a | 16.610 | none |
| stride4 / m1-off | x | 2.633 | none |
| stride4 / mx | a | 35.071 | none |
| stride4 / mx | x | 31.039 | none |
| stride4 / mx-off | a | 34.005 | none |
| stride4 / mx-off | x | 31.168 | none |
| mixed-media / m1 | a | 21.939 | none |
| mixed-media / m1 | x | 3.849 | none |
| mixed-media / m1-off | a | 14.711 | none |
| mixed-media / m1-off | x | 3.919 | none |
| mixed-media / mx | a | 45.581 | modern.ppm.score6: 34,009 / 0.542 |
| mixed-media / mx | x | 26.112 | modern.ppm.score6: 17,018 / 0.271 |
| mixed-media / mx-off | a | 28.207 | none |
| mixed-media / mx-off | x | 25.317 | none |
| mixed-media / m2 | a | 26.616 | none |
| mixed-media / m2 | x | 3.841 | none |
| mixed-media / m3 | a | 34.415 | none |
| mixed-media / m3 | x | 3.921 | none |
| normal / m1 | a | 81.676 | modern.alz.score: 238,701 / 3.688; modern.alz.score6: 508 / 0.008 |
| normal / m1 | x | 27.805 | modern.alz.score: 119,240 / 1.823 |
| normal / mx | a | 162.574 | modern.ppm.score6: 9,322 / 0.150; modern.ppm.score7: 247,075 / 3.819 |
| normal / mx | x | 132.986 | modern.ppm.score7: 118,525 / 1.934 |
| incompressible / m1 | a | 1068.061 | modern.alz.score6: 8,388,341 / 134.289 |
| incompressible / m1 | x | 282.102 | modern.alz.score6: 4,194,048 / 67.340 |
| tiny / m1 | a | 1.156 | none |
| tiny / m1 | x | 0.889 | none |
| tiny / mx | a | 2.690 | none |
| tiny / mx | x | 2.483 | none |
| native-mono / m1 | a | 8.241 | modern.alz.score6: 80,088 / 1.272 |
| native-mono / m1 | x | 4.244 | modern.alz.score6: 40,044 / 0.638 |
| native-mono / m1-off | a | 4.081 | none |
| native-mono / m1-off | x | 2.875 | none |
| native-mono / mx | a | 17.376 | modern.ppm.score6: 80,059 / 1.275 |
| native-mono / mx | x | 13.409 | modern.ppm.score6: 40,044 / 0.681 |
| native-mono / mx-off | a | 12.117 | none |
| native-mono / mx-off | x | 12.565 | none |
| native-sound / m1 | a | 26.768 | modern.alz.score: 320,088 / 4.927 |
| native-sound / m1 | x | 13.365 | modern.alz.score: 160,044 / 2.474 |
| native-sound / m1-off | a | 15.708 | none |
| native-sound / m1-off | x | 11.839 | none |
| native-sound / mx | a | 58.573 | modern.ppm.score7: 261,434 / 4.156 |
| native-sound / mx | x | 46.540 | modern.ppm.score7: 160,044 / 2.537 |
| native-sound / mx-off | a | 40.981 | none |
| native-sound / mx-off | x | 40.435 | none |
| native-ppm / m1 | a | 80.456 | modern.alz.score: 563,796 / 8.800; modern.alz.score6: 179,379 / 2.858 |
| native-ppm / m1 | x | 39.479 | modern.alz.score: 281,898 / 4.418; modern.alz.score6: 89,477 / 1.430 |
| native-ppm / m1-off | a | 48.005 | none |
| native-ppm / m1-off | x | 30.950 | none |
| native-ppm / mx | a | 179.665 | modern.ppm.score6: 83,137 / 1.328; modern.ppm.score7: 505,184 / 8.060 |
| native-ppm / mx | x | 143.325 | modern.ppm.score6: 39,168 / 0.653; modern.ppm.score7: 281,921 / 4.419 |
| native-ppm / mx-off | a | 134.294 | none |
| native-ppm / mx-off | x | 131.075 | none |

| Original archive | CLI ms | Predictor calls / ms |
| --- | --- | --- |
| UHA03 / single_image_mx.uha | 20.792 | 0 / 0.000 |
| UHA03 / single_sound_mx.uha | 41.047 | 0 / 0.000 |
| UHA03 / single_image_m1.uha | 2.082 | 0 / 0.000 |
| UHA03 / single_sound_m1.uha | 5.376 | 0 / 0.000 |
| UHA04 / alz_mm_m8_wav.uha | 4.241 | 40,044 / 0.653 |
| UHA04 / alz_mm_st8_wav.uha | 5.545 | 60,044 / 0.945 |
| UHA04 / alz_mm_m16_wav.uha | 6.799 | 60,044 / 0.930 |
| UHA04 / alz_mm_pic24_bmp.uha | 3.770 | 0 / 0.000 |
| UHA04 / alz_mm_sound_wav.uha | 13.024 | 160,044 / 2.570 |
| UHA04 / ppm_media.uha | 133.352 | 321,089 / 5.179 |
| UHA04 / single_image_mx.uha | 14.650 | 0 / 0.000 |
| UHA04 / single_sound_mx.uha | 38.931 | 160,044 / 2.579 |
| UHA04 / full_mx_mmon.uha | 184.173 | 186,156 / 2.912 |
| UHA04 / full_m1_mmon.uha | 41.933 | 238,350 / 3.848 |
| UHA04 / full_m1_mmoff.uha | 65.594 | 0 / 0.000 |
| UHA04 / full_mx_mmoff.uha | 177.447 | 0 / 0.000 |

## Kernel screening

The probe extracts the actual baseline/candidate prediction functions and relevant state
types. It preserves production helper inlining. Each run performs 2,000,000 predictions
with four-channel rotation where applicable, smooth or deterministic noisy sample input,
real history transitions, and runtime-obscured coefficients. It includes input reads,
initialization, prediction checksumming and process startup, so it is a whole-predictor
probe, not pure multiply throughput. Baseline-generated expected output includes a trace
checksum and final prediction/history values; independent complete-state tests provide
the stronger per-symbol correctness gate.

| Caller / input | Elapsed / CPU change |
| --- | --- |
| alz-slot / smooth | +2.18% / +1.25% |
| alz-slot / noise | +2.27% / +0.96% |
| alz-six / smooth | -0.89% / -0.40% |
| alz-six / noise | +0.18% / +0.63% |
| ppm-six / smooth | -0.07% / -0.05% |
| ppm-six / noise | +2.26% / -0.32% |
| ppm-seven / smooth | +0.34% / -0.05% |
| ppm-seven / noise | -0.24% / -0.23% |
| legacy / smooth | +0.13% / -0.12% |
| legacy / noise | +0.76% / +1.76% |

## Archive comparisons

Modern compression must match frozen C after normalizing only documented variable UHA06
header fields; sizes and all remaining bytes are exact. Modern extraction uses the same
frozen-C archive and verifies the complete output tree outside timing. Preflight also
checks each reference’s own round trip, candidate cross-extraction and reference
extraction of frozen-C output. Original legacy extraction is checked against each
fixture’s independent full-tree manifest. Invalid reference results are preserved
separately and excluded from timing claims.

All modern references pass the workload preflights. Frozen historical C fails the four
selected UHA03 archives and is excluded from those timing claims; newer C and both Rust
binaries verify the independent expected trees. The four failures remain explicit in the
evidence.

### Modern alz

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| native-mono / m1 / a | previous-rust | +0.07% / +0.71% |
| native-mono / m1 / x | previous-rust | +2.10% / +0.30% |
| native-mono / m1 / a | frozen-c | -22.95% / -25.86% |
| native-mono / m1 / x | frozen-c | +1.96% / +2.13% |
| native-mono / m1 / a | newer-c | -15.42% / -17.78% |
| native-mono / m1 / x | newer-c | +4.85% / +5.25% |
| native-mono / m1-off / a | previous-rust | +0.75% / +0.67% |
| native-mono / m1-off / x | previous-rust | -0.45% / +1.00% |
| native-mono / m1-off / a | frozen-c | -29.94% / -34.20% |
| native-mono / m1-off / x | frozen-c | -2.92% / -4.01% |
| native-mono / m1-off / a | newer-c | -22.75% / -26.60% |
| native-mono / m1-off / x | newer-c | +0.02% / +0.43% |
| native-sound / m1 / a | previous-rust | +0.56% / +0.49% |
| native-sound / m1 / x | previous-rust | -1.32% / -0.16% |
| native-sound / m1 / a | frozen-c | -20.85% / -22.49% |
| native-sound / m1 / x | frozen-c | +7.04% / +7.77% |
| native-sound / m1 / a | newer-c | -11.57% / -12.19% |
| native-sound / m1 / x | newer-c | +8.43% / +9.20% |
| native-sound / m1-off / a | previous-rust | +0.48% / +0.14% |
| native-sound / m1-off / x | previous-rust | -0.49% / -0.31% |
| native-sound / m1-off / a | frozen-c | -67.07% / -68.88% |
| native-sound / m1-off / x | frozen-c | -53.15% / -55.82% |
| native-sound / m1-off / a | newer-c | -65.37% / -67.14% |
| native-sound / m1-off / x | newer-c | -52.98% / -55.60% |
| native-ppm / m1 / a | previous-rust | -0.28% / -0.15% |
| native-ppm / m1 / x | previous-rust | +0.46% / +0.12% |
| native-ppm / m1 / a | frozen-c | -21.71% / -21.94% |
| native-ppm / m1 / x | frozen-c | -3.37% / -3.84% |
| native-ppm / m1 / a | newer-c | -12.77% / -12.85% |
| native-ppm / m1 / x | newer-c | -2.52% / -2.74% |
| native-ppm / m1-off / a | previous-rust | -0.19% / -0.13% |
| native-ppm / m1-off / x | previous-rust | +0.21% / +0.10% |
| native-ppm / m1-off / a | frozen-c | -67.35% / -68.04% |
| native-ppm / m1-off / x | frozen-c | -66.38% / -67.43% |
| native-ppm / m1-off / a | newer-c | -65.45% / -66.21% |
| native-ppm / m1-off / x | newer-c | -66.06% / -67.11% |
| normal / m1 / a | previous-rust | +0.44% / +0.17% |
| normal / m1 / x | previous-rust | +0.82% / +0.40% |
| normal / m1 / a | frozen-c | -24.52% / -24.95% |
| normal / m1 / x | frozen-c | -10.10% / -10.87% |
| normal / m1 / a | newer-c | -19.48% / -19.76% |
| normal / m1 / x | newer-c | -8.11% / -8.85% |
| normal / m1-off / a | previous-rust | -0.35% / -0.37% |
| normal / m1-off / x | previous-rust | -0.37% / -0.05% |
| normal / m1-off / a | frozen-c | -31.72% / -32.17% |
| normal / m1-off / x | frozen-c | -12.80% / -13.27% |
| normal / m1-off / a | newer-c | -26.68% / -27.20% |
| normal / m1-off / x | newer-c | -10.72% / -11.19% |
| mixed-media / m1 / a | previous-rust | +0.28% / +0.71% |
| mixed-media / m1 / x | previous-rust | -0.54% / +0.24% |
| mixed-media / m1 / a | frozen-c | -12.43% / -12.63% |
| mixed-media / m1 / x | frozen-c | -23.88% / -29.15% |
| mixed-media / m1 / a | newer-c | -8.01% / -8.68% |
| mixed-media / m1 / x | newer-c | -20.93% / -25.55% |
| mixed-media / m1-off / a | previous-rust | -0.47% / -0.78% |
| mixed-media / m1-off / x | previous-rust | -0.48% / -0.73% |
| mixed-media / m1-off / a | frozen-c | -20.06% / -20.91% |
| mixed-media / m1-off / x | frozen-c | -23.79% / -30.02% |
| mixed-media / m1-off / a | newer-c | -14.36% / -15.16% |
| mixed-media / m1-off / x | newer-c | -20.21% / -26.44% |
| tiny / m1 / a | previous-rust | -1.56% / +0.54% |
| tiny / m1 / x | previous-rust | -0.83% / +0.30% |
| tiny / m1 / a | frozen-c | -20.84% / -26.96% |
| tiny / m1 / x | frozen-c | -2.51% / -0.89% |
| tiny / m1 / a | newer-c | -16.43% / -20.78% |
| tiny / m1 / x | newer-c | +4.05% / +5.61% |
| incompressible / m1 / a | previous-rust | -0.32% / -0.15% |
| incompressible / m1 / x | previous-rust | -0.34% / -0.30% |
| incompressible / m1 / a | frozen-c | -10.43% / -10.39% |
| incompressible / m1 / x | frozen-c | -24.52% / -24.76% |
| incompressible / m1 / a | newer-c | -3.94% / -3.89% |
| incompressible / m1 / x | newer-c | -24.85% / -25.00% |
| mixed-media / m2 / a | previous-rust | +0.14% / +0.32% |
| mixed-media / m2 / x | previous-rust | -0.20% / +0.40% |
| mixed-media / m2 / a | frozen-c | -10.36% / -10.97% |
| mixed-media / m2 / x | frozen-c | -24.92% / -30.10% |
| mixed-media / m2 / a | newer-c | -7.90% / -7.67% |
| mixed-media / m2 / x | newer-c | -20.71% / -25.50% |
| mixed-media / m3 / a | previous-rust | +0.30% / +0.58% |
| mixed-media / m3 / x | previous-rust | -0.56% / -0.45% |
| mixed-media / m3 / a | frozen-c | -10.51% / -11.09% |
| mixed-media / m3 / x | frozen-c | -23.89% / -29.74% |
| mixed-media / m3 / a | newer-c | -7.64% / -7.67% |
| mixed-media / m3 / x | newer-c | -21.92% / -25.88% |

### Modern ppm

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| native-mono / mx / a | previous-rust | +0.59% / +0.41% |
| native-mono / mx / x | previous-rust | -0.25% / +0.19% |
| native-mono / mx / a | frozen-c | -30.43% / -32.94% |
| native-mono / mx / x | frozen-c | +10.59% / +11.65% |
| native-mono / mx / a | newer-c | +9.38% / +9.66% |
| native-mono / mx / x | newer-c | +10.82% / +12.55% |
| native-mono / mx-off / a | previous-rust | +0.73% / +0.06% |
| native-mono / mx-off / x | previous-rust | +0.10% / +0.53% |
| native-mono / mx-off / a | frozen-c | -32.90% / -35.30% |
| native-mono / mx-off / x | frozen-c | +11.10% / +13.00% |
| native-mono / mx-off / a | newer-c | +13.15% / +14.54% |
| native-mono / mx-off / x | newer-c | +12.33% / +13.54% |
| native-sound / mx / a | previous-rust | +0.18% / +0.09% |
| native-sound / mx / x | previous-rust | +0.29% / +0.39% |
| native-sound / mx / a | frozen-c | -50.64% / -51.63% |
| native-sound / mx / x | frozen-c | -12.66% / -13.14% |
| native-sound / mx / a | newer-c | -12.69% / -13.22% |
| native-sound / mx / x | newer-c | -11.32% / -11.93% |
| native-sound / mx-off / a | previous-rust | +0.77% / +0.42% |
| native-sound / mx-off / x | previous-rust | -0.44% / -0.26% |
| native-sound / mx-off / a | frozen-c | -56.38% / -57.39% |
| native-sound / mx-off / x | frozen-c | -17.08% / -17.52% |
| native-sound / mx-off / a | newer-c | -23.22% / -23.83% |
| native-sound / mx-off / x | newer-c | -16.91% / -17.32% |
| native-ppm / mx / a | previous-rust | +0.43% / +0.37% |
| native-ppm / mx / x | previous-rust | +0.14% / +0.04% |
| native-ppm / mx / a | frozen-c | -57.24% / -57.49% |
| native-ppm / mx / x | frozen-c | -22.62% / -22.66% |
| native-ppm / mx / a | newer-c | -22.99% / -23.19% |
| native-ppm / mx / x | newer-c | -24.98% / -25.30% |
| native-ppm / mx-off / a | previous-rust | -0.32% / -0.35% |
| native-ppm / mx-off / x | previous-rust | +0.01% / +0.01% |
| native-ppm / mx-off / a | frozen-c | -61.70% / -62.03% |
| native-ppm / mx-off / x | frozen-c | -24.58% / -24.74% |
| native-ppm / mx-off / a | newer-c | -30.55% / -30.87% |
| native-ppm / mx-off / x | newer-c | -24.55% / -24.86% |
| normal / mx / a | previous-rust | +0.27% / +0.23% |
| normal / mx / x | previous-rust | +0.03% / -0.10% |
| normal / mx / a | frozen-c | -47.99% / -48.25% |
| normal / mx / x | frozen-c | -2.40% / -2.30% |
| normal / mx / a | newer-c | -11.22% / -11.32% |
| normal / mx / x | newer-c | -2.31% / -2.18% |
| normal / mx-off / a | previous-rust | -0.40% / -0.36% |
| normal / mx-off / x | previous-rust | -0.12% / -0.15% |
| normal / mx-off / a | frozen-c | -50.91% / -51.28% |
| normal / mx-off / x | frozen-c | -1.01% / -0.87% |
| normal / mx-off / a | newer-c | -10.27% / -10.38% |
| normal / mx-off / x | newer-c | -0.33% / -0.47% |
| mixed-media / mx / a | previous-rust | +0.01% / +0.19% |
| mixed-media / mx / x | previous-rust | +0.86% / +0.22% |
| mixed-media / mx / a | frozen-c | -44.74% / -45.61% |
| mixed-media / mx / x | frozen-c | -16.27% / -17.12% |
| mixed-media / mx / a | newer-c | -18.15% / -18.86% |
| mixed-media / mx / x | newer-c | -17.03% / -17.97% |
| mixed-media / mx-off / a | previous-rust | -0.75% / -0.89% |
| mixed-media / mx-off / x | previous-rust | +0.15% / +0.06% |
| mixed-media / mx-off / a | frozen-c | -55.18% / -56.66% |
| mixed-media / mx-off / x | frozen-c | -16.34% / -16.88% |
| mixed-media / mx-off / a | newer-c | -24.03% / -25.11% |
| mixed-media / mx-off / x | newer-c | -15.67% / -16.73% |
| tiny / mx / a | previous-rust | -1.93% / -0.28% |
| tiny / mx / x | previous-rust | -1.13% / +0.72% |
| tiny / mx / a | frozen-c | -4.13% / -6.18% |
| tiny / mx / x | frozen-c | +16.60% / +21.44% |
| tiny / mx / a | newer-c | +19.58% / +27.81% |
| tiny / mx / x | newer-c | +21.91% / +30.11% |
| incompressible / mx / a | previous-rust | +0.07% / +0.08% |
| incompressible / mx / x | previous-rust | -0.55% / -0.48% |
| incompressible / mx / a | frozen-c | -55.85% / -55.92% |
| incompressible / mx / x | frozen-c | -20.36% / -20.43% |
| incompressible / mx / a | newer-c | -19.21% / -19.24% |
| incompressible / mx / x | newer-c | -20.89% / -20.94% |

### Original legacy extraction

| Archive | Reference | Elapsed / CPU change |
| --- | --- | --- |
| UHA03 / single_image_mx.uha | previous-rust | +0.50% / +0.31% |
| UHA03 / single_image_mx.uha | newer-c | -75.06% / -76.32% |
| UHA03 / single_sound_mx.uha | previous-rust | +1.80% / +1.81% |
| UHA03 / single_sound_mx.uha | newer-c | -71.45% / -72.25% |
| UHA03 / single_image_m1.uha | previous-rust | +0.13% / -0.24% |
| UHA03 / single_image_m1.uha | newer-c | -12.36% / -16.32% |
| UHA03 / single_sound_m1.uha | previous-rust | -0.10% / -0.64% |
| UHA03 / single_sound_m1.uha | newer-c | -12.48% / -14.45% |
| UHA04 / alz_mm_m8_wav.uha | previous-rust | +2.73% / +2.87% |
| UHA04 / alz_mm_m8_wav.uha | frozen-c | -1.60% / +0.36% |
| UHA04 / alz_mm_m8_wav.uha | newer-c | +6.65% / +8.68% |
| UHA04 / alz_mm_st8_wav.uha | previous-rust | -1.60% / -0.40% |
| UHA04 / alz_mm_st8_wav.uha | frozen-c | -3.02% / -1.47% |
| UHA04 / alz_mm_st8_wav.uha | newer-c | +7.23% / +9.51% |
| UHA04 / alz_mm_m16_wav.uha | previous-rust | -0.20% / +0.25% |
| UHA04 / alz_mm_m16_wav.uha | frozen-c | +2.83% / +2.32% |
| UHA04 / alz_mm_m16_wav.uha | newer-c | +11.66% / +15.04% |
| UHA04 / alz_mm_pic24_bmp.uha | previous-rust | -0.46% / -0.85% |
| UHA04 / alz_mm_pic24_bmp.uha | frozen-c | -10.45% / -11.96% |
| UHA04 / alz_mm_pic24_bmp.uha | newer-c | -3.35% / -3.83% |
| UHA04 / alz_mm_sound_wav.uha | previous-rust | +0.38% / +0.13% |
| UHA04 / alz_mm_sound_wav.uha | frozen-c | -8.32% / -9.21% |
| UHA04 / alz_mm_sound_wav.uha | newer-c | +1.34% / +1.14% |
| UHA04 / ppm_media.uha | previous-rust | +2.47% / +2.55% |
| UHA04 / ppm_media.uha | frozen-c | -33.51% / -33.82% |
| UHA04 / ppm_media.uha | newer-c | -22.03% / -22.31% |
| UHA04 / single_image_mx.uha | previous-rust | -1.07% / -0.52% |
| UHA04 / single_image_mx.uha | frozen-c | -51.47% / -53.62% |
| UHA04 / single_image_mx.uha | newer-c | -32.23% / -33.88% |
| UHA04 / single_sound_mx.uha | previous-rust | -0.98% / -1.23% |
| UHA04 / single_sound_mx.uha | frozen-c | -28.02% / -28.74% |
| UHA04 / single_sound_mx.uha | newer-c | -21.21% / -22.09% |
| UHA04 / full_mx_mmon.uha | previous-rust | +2.31% / +2.07% |
| UHA04 / full_mx_mmon.uha | frozen-c | -15.53% / -15.55% |
| UHA04 / full_mx_mmon.uha | newer-c | -15.19% / -15.34% |
| UHA04 / full_m1_mmon.uha | previous-rust | -0.53% / -0.21% |
| UHA04 / full_m1_mmon.uha | frozen-c | -18.76% / -19.45% |
| UHA04 / full_m1_mmon.uha | newer-c | -13.75% / -14.13% |
| UHA04 / full_m1_mmoff.uha | previous-rust | +0.34% / +0.28% |
| UHA04 / full_m1_mmoff.uha | frozen-c | -17.92% / -18.47% |
| UHA04 / full_m1_mmoff.uha | newer-c | -16.47% / -16.98% |
| UHA04 / full_mx_mmoff.uha | previous-rust | +0.04% / -0.07% |
| UHA04 / full_mx_mmoff.uha | frozen-c | -7.41% / -7.37% |
| UHA04 / full_mx_mmoff.uha | newer-c | -10.34% / -10.43% |

### Absolute CPU, RSS and archive size

Comparisons to accepted Rust; all other reference metrics remain in structured evidence.

| Caller / input / mode / operation | Prior / candidate CPU (s) | Prior / candidate RSS (MiB) | Archive bytes |
| --- | --- | --- | --- |
| alz / native-mono / m1 / a | 0.007346 / 0.007398 | 6.42 / 6.42 | 16,001 |
| alz / native-mono / m1 / x | 0.004723 / 0.004738 | 6.09 / 6.09 | 16,001 |
| alz / native-mono / m1-off / a | 0.005518 / 0.005555 | 6.45 / 6.45 | 18,846 |
| alz / native-mono / m1-off / x | 0.004469 / 0.004513 | 6.11 / 6.11 | 18,846 |
| alz / native-sound / m1 / a | 0.018596 / 0.018686 | 8.81 / 8.81 | 68,229 |
| alz / native-sound / m1 / x | 0.010932 / 0.010915 | 6.16 / 6.16 | 68,229 |
| alz / native-sound / m1-off / a | 0.017405 / 0.017430 | 8.70 / 8.70 | 153,505 |
| alz / native-sound / m1-off / x | 0.013573 / 0.013531 | 6.23 / 6.23 | 153,505 |
| alz / native-ppm / m1 / a | 0.061356 / 0.061267 | 14.76 / 14.75 | 278,761 |
| alz / native-ppm / m1 / x | 0.031584 / 0.031621 | 6.39 / 6.39 | 278,761 |
| alz / native-ppm / m1-off / a | 0.050015 / 0.049951 | 14.91 / 14.91 | 457,820 |
| alz / native-ppm / m1-off / x | 0.032220 / 0.032252 | 6.53 / 6.53 | 457,820 |
| alz / normal / m1 / a | 0.076619 / 0.076749 | 18.64 / 18.62 | 248,362 |
| alz / normal / m1 / x | 0.026445 / 0.026552 | 6.36 / 6.36 | 248,362 |
| alz / normal / m1-off / a | 0.060812 / 0.060588 | 18.66 / 18.66 | 262,778 |
| alz / normal / m1-off / x | 0.025877 / 0.025864 | 6.38 / 6.39 | 262,778 |
| alz / mixed-media / m1 / a | 0.024306 / 0.024477 | 27.66 / 27.66 | 21,108 |
| alz / mixed-media / m1 / x | 0.005572 / 0.005585 | 7.38 / 7.38 | 21,108 |
| alz / mixed-media / m1-off / a | 0.016903 / 0.016771 | 27.67 / 27.66 | 21,108 |
| alz / mixed-media / m1-off / x | 0.005602 / 0.005561 | 7.38 / 7.38 | 21,108 |
| alz / tiny / m1 / a | 0.002590 / 0.002604 | 6.17 / 6.17 | 1,091 |
| alz / tiny / m1 / x | 0.002489 / 0.002497 | 6.11 / 6.11 | 1,091 |
| alz / incompressible / m1 / a | 0.838721 / 0.837470 | 60.89 / 60.89 | 4,195,054 |
| alz / incompressible / m1 / x | 0.191492 / 0.190926 | 18.14 / 18.14 | 4,195,054 |
| alz / mixed-media / m2 / a | 0.029751 / 0.029845 | 27.67 / 27.66 | 21,112 |
| alz / mixed-media / m2 / x | 0.005581 / 0.005603 | 7.38 / 7.38 | 21,112 |
| alz / mixed-media / m3 / a | 0.037895 / 0.038116 | 26.39 / 26.39 | 21,112 |
| alz / mixed-media / m3 / x | 0.005584 / 0.005559 | 7.38 / 7.38 | 21,112 |
| ppm / native-mono / mx / a | 0.017394 / 0.017466 | 24.20 / 24.20 | 15,998 |
| ppm / native-mono / mx / x | 0.014323 / 0.014350 | 23.40 / 23.41 | 15,998 |
| ppm / native-mono / mx-off / a | 0.014138 / 0.014147 | 23.98 / 23.98 | 18,151 |
| ppm / native-mono / mx-off / x | 0.014169 / 0.014245 | 23.41 / 23.42 | 18,151 |
| ppm / native-sound / mx / a | 0.051101 / 0.051145 | 25.62 / 25.62 | 66,627 |
| ppm / native-sound / mx / x | 0.044591 / 0.044768 | 23.86 / 23.87 | 66,627 |
| ppm / native-sound / mx-off / a | 0.044778 / 0.044965 | 25.41 / 25.42 | 92,339 |
| ppm / native-sound / mx-off / x | 0.043828 / 0.043714 | 23.88 / 23.89 | 92,339 |
| ppm / native-ppm / mx / a | 0.172080 / 0.172711 | 27.77 / 27.77 | 269,555 |
| ppm / native-ppm / mx / x | 0.143855 / 0.143913 | 25.14 / 25.14 | 269,555 |
| ppm / native-ppm / mx-off / a | 0.145838 / 0.145332 | 29.55 / 29.55 | 344,587 |
| ppm / native-ppm / mx-off / x | 0.140887 / 0.140904 | 25.20 / 25.20 | 344,587 |
| ppm / normal / mx / a | 0.163940 / 0.164316 | 28.90 / 28.91 | 220,067 |
| ppm / normal / mx / x | 0.134406 / 0.134267 | 26.02 / 26.02 | 220,067 |
| ppm / normal / mx-off / a | 0.138714 / 0.138217 | 28.83 / 28.83 | 220,732 |
| ppm / normal / mx-off / x | 0.132489 / 0.132296 | 26.02 / 26.02 | 220,732 |
| ppm / mixed-media / mx / a | 0.049406 / 0.049499 | 31.08 / 31.08 | 20,788 |
| ppm / mixed-media / mx / x | 0.028804 / 0.028868 | 27.83 / 27.82 | 20,788 |
| ppm / mixed-media / mx-off / a | 0.031711 / 0.031428 | 30.83 / 30.81 | 20,785 |
| ppm / mixed-media / mx-off / x | 0.028573 / 0.028590 | 27.83 / 27.83 | 20,785 |
| ppm / tiny / mx / a | 0.004406 / 0.004393 | 24.94 / 24.94 | 1,087 |
| ppm / tiny / mx / x | 0.004150 / 0.004180 | 23.22 / 23.22 | 1,087 |
| ppm / incompressible / mx / a | 0.906703 / 0.907395 | 51.19 / 51.19 | 4,194,426 |
| ppm / incompressible / mx / x | 0.775940 / 0.772242 | 39.31 / 39.31 | 4,194,426 |
| legacy / UHA03 single_image_mx.uha / x | 0.022427 / 0.022496 | 21.20 / 21.20 | 3,473 |
| legacy / UHA03 single_sound_mx.uha / x | 0.042929 / 0.043706 | 21.47 / 21.46 | 66,369 |
| legacy / UHA03 single_image_m1.uha / x | 0.003592 / 0.003584 | 6.05 / 6.06 | 3,869 |
| legacy / UHA03 single_sound_m1.uha / x | 0.006668 / 0.006625 | 6.14 / 6.14 | 100,742 |
| legacy / UHA04 alz_mm_m8_wav.uha / x | 0.004703 / 0.004838 | 5.88 / 5.88 | 15,994 |
| legacy / UHA04 alz_mm_st8_wav.uha / x | 0.005622 / 0.005600 | 5.89 / 5.89 | 24,101 |
| legacy / UHA04 alz_mm_m16_wav.uha / x | 0.006920 / 0.006937 | 5.91 / 5.91 | 46,398 |
| legacy / UHA04 alz_mm_pic24_bmp.uha / x | 0.005463 / 0.005417 | 5.88 / 5.88 | 18,764 |
| legacy / UHA04 alz_mm_sound_wav.uha / x | 0.010527 / 0.010541 | 5.94 / 5.94 | 68,250 |
| legacy / UHA04 ppm_media.uha / x | 0.131768 / 0.135131 | 22.81 / 22.81 | 276,549 |
| legacy / UHA04 single_image_mx.uha / x | 0.017106 / 0.017016 | 21.33 / 21.33 | 3,475 |
| legacy / UHA04 single_sound_mx.uha / x | 0.037212 / 0.036754 | 21.66 / 21.66 | 66,360 |
| legacy / UHA04 full_mx_mmon.uha / x | 0.186518 / 0.190376 | 25.83 / 25.83 | 328,976 |
| legacy / UHA04 full_m1_mmon.uha / x | 0.038769 / 0.038687 | 8.89 / 8.89 | 369,444 |
| legacy / UHA04 full_m1_mmoff.uha / x | 0.067774 / 0.067966 | 9.02 / 9.02 | 534,672 |
| legacy / UHA04 full_mx_mmoff.uha / x | 0.185441 / 0.185308 | 25.86 / 25.86 | 363,983 |

## Validation, review and resumption

Three new tests compare complete state after 24,576 prediction steps. Modern ALZ and PPM
each cover 8,192 slot/six-way predictions with channel changes, signed sample/history
extrema, coefficient signs, truncating division, period-ring wrap, context branches and
returned byte/direction values. Their arithmetic oracle uses independent wide i64 sums
over bounded model states. ALZ compares its entire state; PPM compares every field of
the affected predictor structures. Legacy covers 8,192 steps across four channels with
arbitrary full-width i32 coefficients/history, extrema and counter sentinels, using
independent i128 arithmetic narrowed to i32 before division and checking every Channel
field.

Tests pass on unchanged production in debug/release before implementation, then on the
standalone candidate in both profiles. An initial Clippy failure concerned two test-only
default initializers; those were corrected and the refined baseline rerun, with initial
sources/logs preserved. Each production caller integration passes 81 core tests, six
legacy04 model tests and nine transform tests (96 total) in debug/release, formatting,
all-target/all-feature Clippy, 102 affected modern parity cases and all 219 original
legacy archives. Existing frozen predictor/codec fixtures remain unchanged.

Final release workspace validation passes 272 tests with two intentionally ignored
child-process fixtures; the focused completion gate passes 96. Full debug workspace and
complete 731-case modern parity are scheduled for the fresh final acceptance in task 29.
Valid original UHA03 method-78/79 fixture acquisition remains deferred.

Final source and CLI identities are checked after restoring the baseline production
code; only the three new test modules remain. Per-caller candidate checks and all timing
artifacts remain resumable.

All 239 Rust/Cargo files are audited; 236 remain unchanged. The three changed files
contain only appended test modules after restoration. All production prefixes match the
accepted baseline exactly, and final CLI identity matches task 22. The author reviewed
signed widths, multiplication/reduction order, wrapping before division, history update
order, complete-state assertions, source isolation and measurement attribution. No
independent or delegated review was performed.

The evidence audit checks 5,950 artifact identities, binaries/inputs, source-bound logs,
all samples/medians, expected outputs and reference limitations. Initial, per-caller
implementation and pre-validation checkpoints remain under `build/legacy-neon-23/`, with
raw logs and `RESUME.md`. A final full-source snapshot and commit verification preserve
the handoff. Actions remain disabled.

## Reproduction

The [structured evidence](legacy-neon-23.json) embeds scripts, probe/variant sources,
assembly and observations. `setup.py` pins accepted binaries and sources; `prepare.py`
and `prepare-native-media.py` identify active profile paths and verified native media.
`add-tests.py`/`refine-tests.py` record baseline checks. `variants.py`,
`kernel-prepare.py`, `refine-kernel.py` and `kernel-run.py` reproduce the arithmetic
probes. `implement.py OWNER` restores the other owners and snapshots one candidate;
`validate-stage.py OWNER`, `benchmark.py OWNER primary` and `benchmark-legacy.py`
perform gates and measurements. Restore source snapshots with fresh mtimes. Preserve
earlier attempts and reuse only matching source/binary/log identities.

After committing task 23, continue with task 24 under the current user authorization.
