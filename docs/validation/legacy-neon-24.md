# Legacy/NEON task 24 — Multimedia predictor error accumulation

Date: 2026-11-30. Task 24 complete; task 25 follows under the authorized continuation.

Rejected all three error-accumulation rewrites. The existing compiler already vectorizes
the folds/adds, archive benefits are small or inconsistent, and the apparent PPM media
improvement does not repeat. Exact baseline production is restored; three complete-state
tests remain.

Primary modern archive CPU changes against accepted Rust range from −2.09% to +1.54%;
legacy extraction ranges from −1.16% to +2.07%. PPM native-ppm extraction changes from
−2.09% in the first series to −0.63% in confirmation. Native-sound extraction changes
from +0.14% to −2.36%, while filtered-off confirmation controls range from −5.39%
compression to +3.21% extraction. Those controls do not execute the modified error
helper, so their changes cannot establish an error-accumulation gain. All samples remain
visible. The final probe shows ALZ slot updates costing 8.35–8.68% more CPU and PPM
seven-way updates costing 2.12–2.20% more; other probes stay near noise. Initial probe
samples are preserved separately with their original binaries. No retained speedup is
claimed.

## Scope and identities

Base `2ba748cf47f9d230c6bd36d049352e19637c5190`, branch `codex/legacy-neon-experiments`.
Task 23 was committed and its complete source snapshot verified before this task. The
user authorized uninterrupted continuation through fresh final acceptance in task 29 and
the README update in task 30, with separate commits. Task 22 was pushed before task 23;
this task is committed locally. Historical task-29/30 evidence is preserved. GitHub
Actions remain disabled.

This task evaluates only the eleven prediction-error accumulators in modern ALZ
slot/six-way callers, modern PPM six/seven-way callers, and legacy Channel::measure. The
candidate forms ten independent plus/minus history terms and then folds/adds them to
their original accumulator lanes. The base error stays in lane zero. Prediction
arithmetic, global history, period searches, adaptation timing/order, first-minimum
selection, coefficient bounds and hash updates remain unchanged. Channels are not
treated as independent streams.

Modern ALZ and PPM six-way ordinary signed i32 operations remain ordinary checked-debug
operations; PPM seven-way accumulator additions retain u32 wrapping. Legacy term
construction and accumulator addition preserve explicit wrapping. No unsafe code,
dependency, public API, allocation, CPU dispatch or format changes are introduced.

Native Apple M3 Max, Rust 1.98.1 / LLVM 22.1.8, ordinary release with thin LTO and one
codegen unit, without native target flags or PGO. Newer C stays pinned at
`dde87c26501855069580ea44359b00519f9e4eaf`. Other architectures are not established.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37 | 1435408 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| alz | 4ccdbe28b358e13cae6338a78d50e3440947433c763c14e9762c53fab65225bb | 1435408 |
| ppm | a90d93c669bcb873accfd9786e57dbf43fff4c9e3d222b32065412a079048e22 | 1435408 |
| legacy | d43c4c2d78939b5f8e60972f23e32fb6a826ade29183cc3364aa91b22260c285 | 1435472 |
| final Rust | 15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37 | 1435408 |

## Correctness and generated code

Three new tests check 24,576 complete error-state transitions. Modern ALZ/PPM compare
every field against frozen scalar caller transitions whose distance calculation uses
independent wide Euclidean folding. Histories and prediction errors vary across signed
byte extrema, with channel rotation, shared/delayed global history, period rings,
16/256-step boundaries and counter wrap. PPM seven-way also starts accumulators/costs
near u32 wrap. The frozen scalar transition preserves the original fifth-coefficient
bound rule. Legacy explicitly exercises equal-error adaptation ties and uses independent
i64/u64 arithmetic over full-width terms and accumulator wrap, checks all fields before
adaptation, and independently computes ordered minimum selection, coefficient updates
and cost decay afterward.

The tests pass unchanged production in debug/release before timing, then the candidate
probes in both profiles. Review found that initial modern test history lanes mostly
stayed zero; that first passing attempt and the first ALZ validation were preserved,
inputs were strengthened, and the source-bound gates rerun. An initial standalone probe
failed to compile because two ALZ transition constants were missing; copying the exact
baseline transitions module fixed the probe before any timings. The refined parity rerun
also initially refused the first run’s existing artifact directory; that directory was
preserved with its original report before rerunning. Rebuilt probe identities changed
after test refinement, so the full kernel series was repeated against the new binaries;
the initial samples remain preserved. These were harness/coverage corrections, not
production behavior failures.

Generated assembly shows existing NEON fold/add operations in all baseline caller
families. The candidate keeps the same packed-operation inventory and changes
instruction scheduling or arrangement. It does not establish a newly vectorized
mechanism. Full assembly and source identities remain in the structured evidence.

Each caller is integrated separately; the other owners use baseline production plus the
new tests. Each candidate passes 84 core, six legacy04 model and nine transform tests
(99 total) in debug/release, formatting, all-target/all-feature Clippy, 102 affected
modern parity cases and all 219 original archives. Existing frozen codec fixtures are
unchanged. Final release workspace validation passes 275 tests with two intentionally
ignored child-process fixtures; the completion gate passes 99. Full debug workspace and
all 731 parity cases follow in task 29.

Final production prefixes are restored exactly. The rebuilt final CLI matches accepted
task-23/task-22 bytes, while the three new test modules remain. All 239 Rust/Cargo
source identities are audited, with 236 unchanged files. This was author review, not
independent review; no delegation was performed.

## Profiles and measurement contract

Fresh isolated baseline profiles cover sixteen modern jobs and sixteen original
archives. Native mono, sound and PPM media come from independently verified original
fixture trees recorded in task 23; copied input hashes and full round trips are
rechecked here. Filter-disabled pairs, mixed normal data, tiny and incompressible input
remain controls. Function-level instrumentation identifies call paths/counts; clock
overhead on short helpers prevents interpreting these spans as uninstrumented cost
shares.

| Input / mode / operation | CLI ms | Error-update calls / ms |
| --- | --- | --- |
| native-mono / m1 / a | 23.000 | modern.alz.errors6: 80,088 / 3.267 |
| native-mono / m1 / x | 6.911 | modern.alz.errors6: 40,044 / 1.269 |
| native-mono / m1-off / a | 5.602 | none |
| native-mono / m1-off / x | 3.694 | none |
| native-mono / mx / a | 21.147 | modern.ppm.errors6: 80,059 / 1.965 |
| native-mono / mx / x | 14.749 | modern.ppm.errors6: 40,044 / 0.926 |
| native-mono / mx-off / a | 12.588 | none |
| native-mono / mx-off / x | 12.618 | none |
| native-sound / m1 / a | 27.829 | modern.alz.errors: 320,088 / 5.544 |
| native-sound / m1 / x | 14.529 | modern.alz.errors: 160,044 / 2.854 |
| native-sound / m1-off / a | 16.087 | none |
| native-sound / m1-off / x | 11.877 | none |
| native-sound / mx / a | 58.060 | modern.ppm.errors7: 261,434 / 4.588 |
| native-sound / mx / x | 48.922 | modern.ppm.errors7: 160,044 / 2.965 |
| native-sound / mx-off / a | 42.912 | none |
| native-sound / mx-off / x | 42.167 | none |
| native-ppm / m1 / a | 86.210 | modern.alz.errors: 563,796 / 10.242; modern.alz.errors6: 179,379 / 4.014 |
| native-ppm / m1 / x | 41.775 | modern.alz.errors: 281,898 / 4.924; modern.alz.errors6: 89,477 / 1.959 |
| native-ppm / m1-off / a | 50.441 | none |
| native-ppm / m1-off / x | 31.549 | none |
| native-ppm / mx / a | 188.520 | modern.ppm.errors6: 83,137 / 1.880; modern.ppm.errors7: 505,184 / 9.295 |
| native-ppm / mx / x | 151.408 | modern.ppm.errors6: 39,168 / 0.900; modern.ppm.errors7: 281,921 / 5.171 |
| native-ppm / mx-off / a | 140.426 | none |
| native-ppm / mx-off / x | 140.698 | none |
| normal / m1 / a | 86.646 | modern.alz.errors: 238,701 / 4.242; modern.alz.errors6: 508 / 0.011 |
| normal / m1 / x | 29.781 | modern.alz.errors: 119,240 / 2.122 |
| normal / m1-off / a | 59.836 | none |
| normal / m1-off / x | 24.811 | none |
| normal / mx / a | 169.531 | modern.ppm.errors6: 9,322 / 0.236; modern.ppm.errors7: 247,075 / 4.412 |
| normal / mx / x | 138.195 | modern.ppm.errors7: 118,525 / 2.134 |
| normal / mx-off / a | 133.428 | none |
| normal / mx-off / x | 127.150 | none |

| Original archive | CLI ms | Error-update calls / ms |
| --- | --- | --- |
| UHA03 / single_image_mx.uha | 20.719 | 0 / 0.000 |
| UHA03 / single_sound_mx.uha | 40.796 | 0 / 0.000 |
| UHA03 / single_image_m1.uha | 2.040 | 0 / 0.000 |
| UHA03 / single_sound_m1.uha | 5.073 | 0 / 0.000 |
| UHA04 / alz_mm_m8_wav.uha | 4.489 | 40,044 / 0.648 |
| UHA04 / alz_mm_st8_wav.uha | 5.565 | 60,044 / 0.916 |
| UHA04 / alz_mm_m16_wav.uha | 6.815 | 60,044 / 0.960 |
| UHA04 / alz_mm_pic24_bmp.uha | 3.785 | 0 / 0.000 |
| UHA04 / alz_mm_sound_wav.uha | 13.352 | 160,044 / 2.622 |
| UHA04 / ppm_media.uha | 143.249 | 321,089 / 5.271 |
| UHA04 / single_image_mx.uha | 14.895 | 0 / 0.000 |
| UHA04 / single_sound_mx.uha | 39.386 | 160,044 / 2.511 |
| UHA04 / full_mx_mmon.uha | 188.954 | 186,156 / 3.047 |
| UHA04 / full_m1_mmon.uha | 44.099 | 238,350 / 4.087 |
| UHA04 / full_m1_mmoff.uha | 65.521 | 0 / 0.000 |
| UHA04 / full_mx_mmoff.uha | 180.109 | 0 / 0.000 |

There are 128 modern, 44 valid original-archive and 10 kernel comparisons. Each uses one
excluded warmup and eight alternating measured pairs, with builds/tests/profilers
outside timing. All raw wall/CPU/RSS/size samples, identities and verified outputs
remain in the evidence. Negative percentages mean less time (`100 * (candidate/reference
- 1)`); they are not throughput percentages. Differences around 1–2% remain provisional.

The kernel executes 2,000,000 complete update calls with smooth/noisy samples, real
history/counter/adaptation transitions and four-channel rotation where applicable. It
includes process startup, input reads, state initialization and a result checksum, and
does not isolate pure fold throughput. Candidate results match accepted scalar outputs,
while the independent per-step tests provide complete-state checks.

| Kernel / input | Elapsed / CPU change |
| --- | --- |
| alz-slot / smooth | +7.75% / +8.68% |
| alz-slot / noise | +8.32% / +8.35% |
| alz-six / smooth | +0.46% / +0.23% |
| alz-six / noise | -0.11% / +0.04% |
| ppm-six / smooth | +0.16% / -0.16% |
| ppm-six / noise | -0.25% / -0.08% |
| ppm-seven / smooth | +3.42% / +2.20% |
| ppm-seven / noise | +2.37% / +2.12% |
| legacy / smooth | +0.83% / +1.48% |
| legacy / noise | -0.44% / -0.03% |

## Archive results

Modern compression preserves all bytes against frozen C except the documented normalized
variable header fields. Extraction uses frozen-C output and verifies the full
independent input tree outside timing. Preflight checks each reference’s own round trip
and interoperability. Original legacy extraction uses the independent full-tree fixture
manifests. Invalid references remain explicit and are excluded from timing claims.

All modern reference preflights pass. Frozen historical C fails the four selected UHA03
archives and is explicitly excluded from those extraction comparisons; newer C and both
Rust versions verify their independent expected trees. These four failures remain in the
structured evidence.

The primary PPM native-ppm extraction result was about 2% faster, so a separate
confirmation series repeats native-ppm and native-sound with filtered/plain pairs
against accepted Rust. Confirmation uses the exact saved and validated PPM executable
after the other caller experiments; all saved owner sources and unchanged remaining
Rust/Cargo sources are verified against its build manifest. It does not rebuild or alter
that executable. All first-series and confirmation samples remain visible.

### ALZ / primary

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| native-mono / m1 / a | previous-rust | +0.48% / +0.28% |
| native-mono / m1 / x | previous-rust | -0.06% / +0.51% |
| native-mono / m1 / a | frozen-c | -24.30% / -26.49% |
| native-mono / m1 / x | frozen-c | +2.15% / +2.33% |
| native-mono / m1 / a | newer-c | -16.93% / -19.28% |
| native-mono / m1 / x | newer-c | +1.40% / +4.84% |
| native-mono / m1-off / a | previous-rust | +0.17% / +0.13% |
| native-mono / m1-off / x | previous-rust | +0.73% / +0.77% |
| native-mono / m1-off / a | frozen-c | -29.53% / -33.77% |
| native-mono / m1-off / x | frozen-c | -3.04% / -4.12% |
| native-mono / m1-off / a | newer-c | -21.89% / -26.31% |
| native-mono / m1-off / x | newer-c | +0.25% / +1.05% |
| native-sound / m1 / a | previous-rust | -0.22% / -0.49% |
| native-sound / m1 / x | previous-rust | +1.09% / +1.54% |
| native-sound / m1 / a | frozen-c | -22.24% / -23.80% |
| native-sound / m1 / x | frozen-c | +7.70% / +8.18% |
| native-sound / m1 / a | newer-c | -12.36% / -12.78% |
| native-sound / m1 / x | newer-c | +9.11% / +10.35% |
| native-sound / m1-off / a | previous-rust | +1.22% / +0.29% |
| native-sound / m1-off / x | previous-rust | +1.57% / +0.86% |
| native-sound / m1-off / a | frozen-c | -65.48% / -67.40% |
| native-sound / m1-off / x | frozen-c | -52.60% / -55.08% |
| native-sound / m1-off / a | newer-c | -64.13% / -65.86% |
| native-sound / m1-off / x | newer-c | -51.96% / -54.07% |
| native-ppm / m1 / a | previous-rust | -0.17% / -0.02% |
| native-ppm / m1 / x | previous-rust | -0.15% / -0.09% |
| native-ppm / m1 / a | frozen-c | -22.22% / -22.59% |
| native-ppm / m1 / x | frozen-c | -3.48% / -3.47% |
| native-ppm / m1 / a | newer-c | -13.08% / -13.09% |
| native-ppm / m1 / x | newer-c | -1.82% / -1.78% |
| native-ppm / m1-off / a | previous-rust | -0.14% / +0.01% |
| native-ppm / m1-off / x | previous-rust | +0.38% / +0.38% |
| native-ppm / m1-off / a | frozen-c | -65.64% / -66.30% |
| native-ppm / m1-off / x | frozen-c | -65.00% / -66.00% |
| native-ppm / m1-off / a | newer-c | -63.79% / -64.31% |
| native-ppm / m1-off / x | newer-c | -64.49% / -65.63% |
| normal / m1 / a | previous-rust | +0.18% / -0.00% |
| normal / m1 / x | previous-rust | +0.23% / +0.58% |
| normal / m1 / a | frozen-c | -24.94% / -25.36% |
| normal / m1 / x | frozen-c | -8.72% / -9.40% |
| normal / m1 / a | newer-c | -20.13% / -20.34% |
| normal / m1 / x | newer-c | -7.54% / -7.65% |
| normal / m1-off / a | previous-rust | +0.76% / +0.52% |
| normal / m1-off / x | previous-rust | +0.98% / +0.31% |
| normal / m1-off / a | frozen-c | -31.11% / -31.64% |
| normal / m1-off / x | frozen-c | -12.43% / -12.89% |
| normal / m1-off / a | newer-c | -25.98% / -27.03% |
| normal / m1-off / x | newer-c | -9.39% / -10.10% |
| tiny / m1 / a | previous-rust | +2.05% / -0.12% |
| tiny / m1 / x | previous-rust | +0.05% / -0.50% |
| tiny / m1 / a | frozen-c | -19.53% / -27.93% |
| tiny / m1 / x | frozen-c | -2.85% / -0.91% |
| tiny / m1 / a | newer-c | -16.50% / -20.76% |
| tiny / m1 / x | newer-c | -0.08% / +4.39% |
| incompressible / m1 / a | previous-rust | +0.70% / +0.74% |
| incompressible / m1 / x | previous-rust | +0.00% / -0.11% |
| incompressible / m1 / a | frozen-c | -9.98% / -9.98% |
| incompressible / m1 / x | frozen-c | -25.30% / -25.59% |
| incompressible / m1 / a | newer-c | -3.40% / -3.45% |
| incompressible / m1 / x | newer-c | -25.29% / -25.46% |

### PPM / primary

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| native-mono / mx / a | previous-rust | +0.18% / -0.30% |
| native-mono / mx / x | previous-rust | -0.86% / -0.93% |
| native-mono / mx / a | frozen-c | -30.78% / -33.00% |
| native-mono / mx / x | frozen-c | +11.94% / +12.76% |
| native-mono / mx / a | newer-c | +9.16% / +9.26% |
| native-mono / mx / x | newer-c | +12.85% / +14.34% |
| native-mono / mx-off / a | previous-rust | -0.44% / -1.14% |
| native-mono / mx-off / x | previous-rust | +0.52% / +0.28% |
| native-mono / mx-off / a | frozen-c | -32.86% / -34.72% |
| native-mono / mx-off / x | frozen-c | +12.23% / +13.22% |
| native-mono / mx-off / a | newer-c | +13.17% / +13.41% |
| native-mono / mx-off / x | newer-c | +12.50% / +14.76% |
| native-sound / mx / a | previous-rust | +0.33% / +0.38% |
| native-sound / mx / x | previous-rust | -0.03% / +0.14% |
| native-sound / mx / a | frozen-c | -51.81% / -52.22% |
| native-sound / mx / x | frozen-c | -13.22% / -13.82% |
| native-sound / mx / a | newer-c | -13.77% / -13.81% |
| native-sound / mx / x | newer-c | -13.39% / -13.51% |
| native-sound / mx-off / a | previous-rust | +1.04% / +1.05% |
| native-sound / mx-off / x | previous-rust | -0.47% / -0.64% |
| native-sound / mx-off / a | frozen-c | -57.44% / -58.43% |
| native-sound / mx-off / x | frozen-c | -19.79% / -20.87% |
| native-sound / mx-off / a | newer-c | -24.77% / -25.62% |
| native-sound / mx-off / x | newer-c | -17.49% / -18.35% |
| native-ppm / mx / a | previous-rust | -0.77% / -0.76% |
| native-ppm / mx / x | previous-rust | -2.11% / -2.09% |
| native-ppm / mx / a | frozen-c | -58.51% / -58.83% |
| native-ppm / mx / x | frozen-c | -23.89% / -24.16% |
| native-ppm / mx / a | newer-c | -25.15% / -25.41% |
| native-ppm / mx / x | newer-c | -23.73% / -23.97% |
| native-ppm / mx-off / a | previous-rust | +0.24% / +0.27% |
| native-ppm / mx-off / x | previous-rust | +0.08% / +0.15% |
| native-ppm / mx-off / a | frozen-c | -63.08% / -63.46% |
| native-ppm / mx-off / x | frozen-c | -26.04% / -26.28% |
| native-ppm / mx-off / a | newer-c | -32.56% / -32.81% |
| native-ppm / mx-off / x | newer-c | -25.17% / -25.47% |
| normal / mx / a | previous-rust | -0.25% / +0.07% |
| normal / mx / x | previous-rust | -0.06% / -0.05% |
| normal / mx / a | frozen-c | -48.52% / -48.80% |
| normal / mx / x | frozen-c | -3.30% / -3.53% |
| normal / mx / a | newer-c | -12.71% / -12.81% |
| normal / mx / x | newer-c | -2.80% / -2.84% |
| normal / mx-off / a | previous-rust | -0.22% / -0.25% |
| normal / mx-off / x | previous-rust | -0.35% / -0.34% |
| normal / mx-off / a | frozen-c | -51.49% / -51.87% |
| normal / mx-off / x | frozen-c | -1.05% / -0.82% |
| normal / mx-off / a | newer-c | -11.93% / -12.08% |
| normal / mx-off / x | newer-c | -0.68% / -0.61% |
| tiny / mx / a | previous-rust | -1.54% / -0.74% |
| tiny / mx / x | previous-rust | -0.54% / +0.14% |
| tiny / mx / a | frozen-c | -0.77% / -4.17% |
| tiny / mx / x | frozen-c | +20.46% / +24.25% |
| tiny / mx / a | newer-c | +23.63% / +30.73% |
| tiny / mx / x | newer-c | +21.40% / +30.57% |
| incompressible / mx / a | previous-rust | +0.05% / +0.05% |
| incompressible / mx / x | previous-rust | -0.82% / -0.90% |
| incompressible / mx / a | frozen-c | -55.94% / -56.06% |
| incompressible / mx / x | frozen-c | -28.07% / -27.98% |
| incompressible / mx / a | newer-c | -18.43% / -18.47% |
| incompressible / mx / x | newer-c | -18.43% / -18.51% |

### PPM / confirm

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| native-ppm / mx / a | previous-rust | +0.85% / +0.38% |
| native-ppm / mx / x | previous-rust | -0.73% / -0.63% |
| native-ppm / mx-off / a | previous-rust | -5.23% / -5.39% |
| native-ppm / mx-off / x | previous-rust | +0.42% / +0.19% |
| native-sound / mx / a | previous-rust | -0.58% / -0.48% |
| native-sound / mx / x | previous-rust | -1.80% / -2.36% |
| native-sound / mx-off / a | previous-rust | +1.07% / +0.88% |
| native-sound / mx-off / x | previous-rust | +2.76% / +3.21% |

### Original legacy extraction

| Archive | Reference | Elapsed / CPU change |
| --- | --- | --- |
| UHA03 / single_image_mx.uha | previous-rust | +1.82% / +2.07% |
| UHA03 / single_image_mx.uha | newer-c | -75.39% / -76.58% |
| UHA03 / single_sound_mx.uha | previous-rust | -0.09% / -0.20% |
| UHA03 / single_sound_mx.uha | newer-c | -71.02% / -71.84% |
| UHA03 / single_image_m1.uha | previous-rust | -2.14% / +0.59% |
| UHA03 / single_image_m1.uha | newer-c | -14.38% / -16.73% |
| UHA03 / single_sound_m1.uha | previous-rust | +0.14% / +0.65% |
| UHA03 / single_sound_m1.uha | newer-c | -12.31% / -14.85% |
| UHA04 / alz_mm_m8_wav.uha | previous-rust | -0.35% / -0.07% |
| UHA04 / alz_mm_m8_wav.uha | frozen-c | -1.84% / -3.18% |
| UHA04 / alz_mm_m8_wav.uha | newer-c | +7.88% / +10.23% |
| UHA04 / alz_mm_st8_wav.uha | previous-rust | -0.23% / -0.76% |
| UHA04 / alz_mm_st8_wav.uha | frozen-c | -1.82% / -1.39% |
| UHA04 / alz_mm_st8_wav.uha | newer-c | +9.16% / +11.21% |
| UHA04 / alz_mm_m16_wav.uha | previous-rust | +0.17% / +0.95% |
| UHA04 / alz_mm_m16_wav.uha | frozen-c | +3.05% / +3.35% |
| UHA04 / alz_mm_m16_wav.uha | newer-c | +15.33% / +17.67% |
| UHA04 / alz_mm_pic24_bmp.uha | previous-rust | -0.19% / +0.44% |
| UHA04 / alz_mm_pic24_bmp.uha | frozen-c | -11.24% / -12.92% |
| UHA04 / alz_mm_pic24_bmp.uha | newer-c | -4.64% / -4.57% |
| UHA04 / alz_mm_sound_wav.uha | previous-rust | -0.68% / -0.06% |
| UHA04 / alz_mm_sound_wav.uha | frozen-c | -7.33% / -8.19% |
| UHA04 / alz_mm_sound_wav.uha | newer-c | +2.23% / +2.70% |
| UHA04 / ppm_media.uha | previous-rust | +0.11% / +0.26% |
| UHA04 / ppm_media.uha | frozen-c | -35.45% / -35.55% |
| UHA04 / ppm_media.uha | newer-c | -22.50% / -22.68% |
| UHA04 / single_image_mx.uha | previous-rust | -1.11% / -0.71% |
| UHA04 / single_image_mx.uha | frozen-c | -51.33% / -53.84% |
| UHA04 / single_image_mx.uha | newer-c | -33.68% / -35.51% |
| UHA04 / single_sound_mx.uha | previous-rust | -0.37% / -0.62% |
| UHA04 / single_sound_mx.uha | frozen-c | -27.98% / -28.86% |
| UHA04 / single_sound_mx.uha | newer-c | -21.47% / -22.57% |
| UHA04 / full_mx_mmon.uha | previous-rust | -0.47% / -0.51% |
| UHA04 / full_mx_mmon.uha | frozen-c | -16.88% / -17.07% |
| UHA04 / full_mx_mmon.uha | newer-c | -5.15% / -6.58% |
| UHA04 / full_m1_mmon.uha | previous-rust | -1.40% / -1.16% |
| UHA04 / full_m1_mmon.uha | frozen-c | -19.95% / -20.56% |
| UHA04 / full_m1_mmon.uha | newer-c | -14.23% / -14.91% |
| UHA04 / full_m1_mmoff.uha | previous-rust | +0.46% / +0.20% |
| UHA04 / full_m1_mmoff.uha | frozen-c | -17.93% / -18.59% |
| UHA04 / full_m1_mmoff.uha | newer-c | -17.50% / -17.75% |
| UHA04 / full_mx_mmoff.uha | previous-rust | +0.23% / +0.45% |
| UHA04 / full_mx_mmoff.uha | frozen-c | -10.01% / -9.65% |
| UHA04 / full_mx_mmoff.uha | newer-c | -5.40% / -5.40% |

### Absolute CPU, RSS and archive size

All-reference absolute samples remain in structured evidence; accepted Rust is shown here.

| Caller / case / operation | Prior / candidate CPU seconds | Prior / candidate RSS MiB | Archive bytes |
| --- | --- | --- | --- |
| alz/primary / native-mono / m1 / a | 0.007409 / 0.007429 | 6.42 / 6.42 | 16,001 |
| alz/primary / native-mono / m1 / x | 0.004773 / 0.004797 | 6.09 / 6.09 | 16,001 |
| alz/primary / native-mono / m1-off / a | 0.005586 / 0.005593 | 6.45 / 6.45 | 18,846 |
| alz/primary / native-mono / m1-off / x | 0.004483 / 0.004517 | 6.11 / 6.11 | 18,846 |
| alz/primary / native-sound / m1 / a | 0.019565 / 0.019469 | 8.81 / 8.81 | 68,229 |
| alz/primary / native-sound / m1 / x | 0.011099 / 0.011269 | 6.15 / 6.16 | 68,229 |
| alz/primary / native-sound / m1-off / a | 0.018248 / 0.018301 | 8.70 / 8.70 | 153,505 |
| alz/primary / native-sound / m1-off / x | 0.014656 / 0.014782 | 6.23 / 6.23 | 153,505 |
| alz/primary / native-ppm / m1 / a | 0.064041 / 0.064025 | 14.75 / 14.75 | 278,761 |
| alz/primary / native-ppm / m1 / x | 0.033049 / 0.033020 | 6.39 / 6.39 | 278,761 |
| alz/primary / native-ppm / m1-off / a | 0.052610 / 0.052615 | 14.92 / 14.91 | 457,820 |
| alz/primary / native-ppm / m1-off / x | 0.033736 / 0.033863 | 6.53 / 6.53 | 457,820 |
| alz/primary / normal / m1 / a | 0.079632 / 0.079630 | 18.64 / 18.62 | 248,362 |
| alz/primary / normal / m1 / x | 0.027304 / 0.027464 | 6.36 / 6.36 | 248,362 |
| alz/primary / normal / m1-off / a | 0.062481 / 0.062806 | 18.66 / 18.66 | 262,778 |
| alz/primary / normal / m1-off / x | 0.026803 / 0.026887 | 6.38 / 6.38 | 262,778 |
| alz/primary / tiny / m1 / a | 0.002557 / 0.002555 | 6.17 / 6.17 | 1,091 |
| alz/primary / tiny / m1 / x | 0.002506 / 0.002494 | 6.11 / 6.11 | 1,091 |
| alz/primary / incompressible / m1 / a | 0.857135 / 0.863466 | 60.89 / 60.89 | 4,195,054 |
| alz/primary / incompressible / m1 / x | 0.191468 / 0.191262 | 18.14 / 18.14 | 4,195,054 |
| ppm/primary / native-mono / mx / a | 0.017893 / 0.017840 | 24.20 / 24.20 | 15,998 |
| ppm/primary / native-mono / mx / x | 0.014828 / 0.014690 | 23.41 / 23.39 | 15,998 |
| ppm/primary / native-mono / mx-off / a | 0.014433 / 0.014268 | 23.98 / 23.98 | 18,151 |
| ppm/primary / native-mono / mx-off / x | 0.014657 / 0.014698 | 23.42 / 23.41 | 18,151 |
| ppm/primary / native-sound / mx / a | 0.051819 / 0.052018 | 25.62 / 25.62 | 66,627 |
| ppm/primary / native-sound / mx / x | 0.045185 / 0.045247 | 23.88 / 23.88 | 66,627 |
| ppm/primary / native-sound / mx-off / a | 0.046032 / 0.046518 | 25.42 / 25.42 | 92,339 |
| ppm/primary / native-sound / mx-off / x | 0.044975 / 0.044687 | 23.89 / 23.89 | 92,339 |
| ppm/primary / native-ppm / mx / a | 0.173995 / 0.172668 | 27.77 / 27.77 | 269,555 |
| ppm/primary / native-ppm / mx / x | 0.150374 / 0.147228 | 25.14 / 25.14 | 269,555 |
| ppm/primary / native-ppm / mx-off / a | 0.145667 / 0.146057 | 29.55 / 29.56 | 344,587 |
| ppm/primary / native-ppm / mx-off / x | 0.144498 / 0.144713 | 25.20 / 25.20 | 344,587 |
| ppm/primary / normal / mx / a | 0.165260 / 0.165376 | 28.89 / 28.88 | 220,067 |
| ppm/primary / normal / mx / x | 0.136841 / 0.136773 | 26.02 / 26.02 | 220,067 |
| ppm/primary / normal / mx-off / a | 0.139026 / 0.138679 | 28.83 / 28.81 | 220,732 |
| ppm/primary / normal / mx-off / x | 0.135662 / 0.135206 | 26.02 / 26.02 | 220,732 |
| ppm/primary / tiny / mx / a | 0.004534 / 0.004500 | 24.94 / 24.94 | 1,087 |
| ppm/primary / tiny / mx / x | 0.004335 / 0.004341 | 23.22 / 23.22 | 1,087 |
| ppm/primary / incompressible / mx / a | 0.911801 / 0.912256 | 51.19 / 51.19 | 4,194,426 |
| ppm/primary / incompressible / mx / x | 0.802262 / 0.795052 | 39.31 / 39.31 | 4,194,426 |
| ppm/confirm / native-ppm / mx / a | 0.244827 / 0.245769 | 30.17 / 30.33 | 269,555 |
| ppm/confirm / native-ppm / mx / x | 0.199238 / 0.197981 | 25.18 / 25.14 | 269,555 |
| ppm/confirm / native-ppm / mx-off / a | 0.186108 / 0.176071 | 29.55 / 29.56 | 344,587 |
| ppm/confirm / native-ppm / mx-off / x | 0.176652 / 0.176985 | 25.20 / 25.20 | 344,587 |
| ppm/confirm / native-sound / mx / a | 0.062307 / 0.062008 | 25.62 / 25.62 | 66,627 |
| ppm/confirm / native-sound / mx / x | 0.054175 / 0.052897 | 23.88 / 23.88 | 66,627 |
| ppm/confirm / native-sound / mx-off / a | 0.054848 / 0.055332 | 25.42 / 25.41 | 92,339 |
| ppm/confirm / native-sound / mx-off / x | 0.052038 / 0.053707 | 23.89 / 23.89 | 92,339 |
| legacy / single_image_mx.uha / x | 0.030394 / 0.031023 | 21.21 / 21.21 | 3,473 |
| legacy / single_sound_mx.uha / x | 0.045206 / 0.045114 | 21.46 / 21.47 | 66,369 |
| legacy / single_image_m1.uha / x | 0.003784 / 0.003806 | 6.05 / 6.05 | 3,869 |
| legacy / single_sound_m1.uha / x | 0.006990 / 0.007036 | 6.14 / 6.14 | 100,742 |
| legacy / alz_mm_m8_wav.uha / x | 0.004965 / 0.004961 | 5.88 / 5.88 | 15,994 |
| legacy / alz_mm_st8_wav.uha / x | 0.005934 / 0.005889 | 5.89 / 5.89 | 24,101 |
| legacy / alz_mm_m16_wav.uha / x | 0.007238 / 0.007306 | 5.91 / 5.91 | 46,398 |
| legacy / alz_mm_pic24_bmp.uha / x | 0.005751 / 0.005777 | 5.88 / 5.88 | 18,764 |
| legacy / alz_mm_sound_wav.uha / x | 0.011033 / 0.011026 | 5.94 / 5.94 | 68,250 |
| legacy / ppm_media.uha / x | 0.141118 / 0.141488 | 22.82 / 22.81 | 276,549 |
| legacy / single_image_mx.uha / x | 0.017588 / 0.017464 | 21.33 / 21.33 | 3,475 |
| legacy / single_sound_mx.uha / x | 0.038414 / 0.038175 | 21.66 / 21.66 | 66,360 |
| legacy / full_mx_mmon.uha / x | 0.196947 / 0.195941 | 25.83 / 25.83 | 328,976 |
| legacy / full_m1_mmon.uha / x | 0.040219 / 0.039752 | 8.89 / 8.89 | 369,444 |
| legacy / full_m1_mmoff.uha / x | 0.072326 / 0.072471 | 9.02 / 9.02 | 534,672 |
| legacy / full_mx_mmoff.uha / x | 0.199271 / 0.200166 | 25.86 / 25.86 | 363,983 |

## Reproduction and continuation

[Structured evidence](legacy-neon-24.json) embeds reproduction scripts, probe sources,
assembly, source-bound verification and an audited manifest of 5,704 artifacts.
`build/legacy-neon-24/RESUME.md` and immutable source checkpoints preserve the current
state. Initial attempts remain under `initial-probe/` and `initial-test-coverage/`. No
prior evidence was discarded.

Run setup/profile preparation on the accepted baseline, then add-tests/refine-tests and
variants/kernel-prepare/kernel-run. Integrate one owner with implement.py, run
validate-stage.py, and benchmark.py OWNER primary or benchmark-legacy.py. Finalize only
after the recorded decision, then collect/write/update documentation and verify
committed snapshot blobs. Restore snapshots with fresh mtimes and reuse cached checks
only when all source/binary/log identities match.

Valid original UHA03 method-78/79 fixture acquisition remains deferred. Task 25 follows
after this separate task-24 commit, continuing through fresh final acceptance in task 29
and the README update in task 30. Actions stay disabled.
