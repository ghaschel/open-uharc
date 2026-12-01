# Legacy/NEON task 22 — Multimedia inverse filtering

Date: 2026-11-30. Task 22 complete; task 23 pending.

Retain the bounded sign/byte prefix reconstruction only for stride 3 (24-bit BMP).
Against the preceding task-21 Rust, primary/repeat extraction CPU falls 13.94–14.56% in
LZP and 5.73–6.35% in LZ78. Recognized stride-3 noise and long-toggle LZP extraction
improve 4.45% and 12.62%. Other strides keep their existing inverse implementation, and
all task-21 forward behavior remains unchanged. Exact archive/output bytes and applied
flags are preserved.

Mixed-media extraction gains are small: LZP uses 1.37–1.52% less CPU and LZ78 1.40–2.04%
less, so those results remain provisional. The initial unchanged stride-1 LZP
compression cost of 2.20% falls to 0.61% on repeat; no compression gain is attributed to
this inverse change. Stride 1 is low value in the kernel screen (0.47–2.97% less CPU).
Stride 4 regresses 33.97–38.43% and is never integrated. Adding stride 2 to the retained
candidate improves its archive extraction only 0.60%/0.76% versus baseline in LZP/LZ78
and 1.36%/1.00% in direct comparisons, while direct stride-3/mixed LZP extraction costs
1.19%/0.77% more. That addition is rejected rather than treating small differences as a
reliable win. All negative/control results remain visible. The CLI remains 1,435,408
bytes; workload RSS is reported below. These generated media do not establish
natural-recording or other-platform performance.

## Scope and method

Only modern multimedia inverse filtering is evaluated. All task-21 forward helpers and
dispatch remain byte-for-byte unchanged. Header classification, the 36-byte preserved
prefix, applied flags, operation resets, the original scalar loop and other codecs are
preserved. No unsafe code, dependencies, runtime CPU dispatch, heap allocation or public
API changes are introduced.

Base `f528858ed8c0fbc0d4f4b119730cb37891481921`, branch `codex/legacy-neon-experiments`.
The requested push before task 22 returned Everything up-to-date. Actions were verified
disabled. This request covers task 22 only; the task receives its own commit and
resumable checkpoints.

Native Apple M3 Max; ordinary Rust 1.98.1 / LLVM 22.1.8 release with thin LTO and one
codegen unit, no native target flags or PGO. Newer C remains pinned at upstream
`dde87c26501855069580ea44359b00519f9e4eaf`. These results do not establish performance
on other architectures.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 9dda3ceba1e9b873eba4be8aa08032426f2b5d7881ca248a2c18a89a90d6ebc5 | 1435408 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| stride3 | 15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37 | 1435408 |
| stride23 | f2d37d9fb166af20f67810e5dcee25dd937198b1bb684bd043a1eab3e0e6ce38 | 1435408 |
| final Rust | 15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37 | 1435408 |

Each comparison excludes one warmup per executable/operation and contains eight
alternating measured pairs. Builds, tests and profilers run outside timing. Raw process
wall/CPU time, peak RSS, commands, archive sizes and verification are preserved.
Negative changes mean less time: `100 * (candidate/reference - 1)`, not throughput
percentages. Small changes around 1–2% are provisional.

Evidence contains 344 valid archive comparisons, 60 whole-transform kernel comparisons
and 20 failed reference preflight steps, preserved separately.

## Exact state rule and implementation

For an encoded byte `e` and old channel direction `q`, the original inverse emits delta
`q ? -e : e`, toggles direction by `sign(e)`, then adds the delta to the previous
restored byte with wrapping byte arithmetic. Thus the encoded signs determine direction
independently of the reconstructed bytes. An inclusive per-channel XOR prefix yields the
direction after each sample; its preceding channel entry gives the exclusive direction
used to select the signed delta. A second, wrapping-add prefix reconstructs the output
bytes.

The bounded candidate copies sixteen encoded bytes before any write. The first STRIDE
sign entries absorb incoming channel directions; the first STRIDE deltas absorb incoming
restored-byte history. Prefix rounds use distances STRIDE, 2×STRIDE, 4×STRIDE and
8×STRIDE where below sixteen. Each round reads the preceding-round predecessor values
from a copied array. Signs are represented by zero/all-one masks, and signed deltas use
wrapping XOR/subtraction.

The last STRIDE inclusive directions and restored bytes become incoming state for the
next block in physical order. This preserves the rotating stride-three phase when a
sixteen-byte block ends mid-frame. A scalar tail continues in that order. Initial state
is zero; the header never enters prediction. Only inverse dispatch arms and three
private helpers are added; stripping those additions reproduces the complete task-21
baseline source exactly.

The all-stride screening executable contains packed XOR/add operations, but that does
not establish a vector gain for each caller. A separate optimized probe of the exact
stride-3 inverse helper emits no packed vector mnemonics. The actual retained CLI has
the same packed-instruction inventory as the task-21 baseline, whose NEON comes from
forward filtering. The measured stride-3 improvement is therefore reported as portable
prefix restructuring, not a new NEON speedup. Complete baseline/candidate assembly, the
isolated probe, binary/source identities and instruction inventories are preserved. No
native CPU flags or explicit SIMD dependency is introduced.

## Baseline profiles

An isolated task-21 baseline instruments scalar inverse filtering and both retained/old
forward paths separately from total CLI time. Instrumentation overhead is included, so
these spans are diagnostic. LZP and LZ78 use this reversible filter; ALZ and PPM use
their own multimedia prediction and serve as unchanged-path controls. `mz-off` uses the
same input with explicit `-mz -mm-`.

| Input / mode | Compress CLI / forward filter (ms) | Extract CLI / inverse filter (ms) |
| --- | --- | --- |
| stride1 / mz | 19.409 / 3.728 | 9.933 / 1.277 |
| stride1 / m1 | 21.767 / 0.000 | 3.127 / 0.000 |
| stride1 / mz-off | 4.863 / 0.000 | 5.587 / 0.000 |
| stride2 / mz | 5.507 / 0.996 | 5.920 / 0.660 |
| stride2 / m1 | 16.764 / 0.000 | 2.652 / 0.000 |
| stride2 / mz-off | 4.250 / 0.000 | 5.343 / 0.000 |
| stride3 / mz | 5.229 / 0.894 | 6.953 / 1.754 |
| stride3 / m1 | 16.555 / 0.000 | 2.577 / 0.000 |
| stride3 / mz-off | 4.187 / 0.000 | 5.528 / 0.000 |
| stride4 / mz | 5.374 / 0.743 | 5.763 / 0.589 |
| stride4 / m1 | 16.908 / 0.000 | 2.643 / 0.000 |
| stride4 / mz-off | 4.254 / 0.000 | 5.382 / 0.000 |
| mixed-media / mz | 7.753 / 0.523 | 11.613 / 0.595 |
| mixed-media / m1 | 21.771 / 0.000 | 3.863 / 0.000 |
| mixed-media / mx | 44.756 / 0.000 | 25.588 / 0.000 |
| normal / m1 | 74.539 / 0.000 | 24.885 / 0.000 |
| incompressible / mz | 129.525 / 0.000 | 253.758 / 0.000 |
| tiny / mz | 1.161 / 0.000 | 1.016 / 0.000 |
| stride1 / mw | 26.035 / 1.290 | 17.539 / 0.825 |
| stride2 / mw | 25.213 / 0.952 | 16.992 / 0.664 |
| stride3 / mw | 25.750 / 0.902 | 18.099 / 1.677 |
| stride4 / mw | 28.481 / 0.727 | 17.409 / 0.599 |
| mixed-media / mw | 16.859 / 0.522 | 12.129 / 0.585 |

## Kernel screening

Whole-transform probes cover all four strides with the inherited corpus,
zero/toggle/mixed-delta generators, deterministic noise, a short accepted input, and an
additional arbitrary encoded byte ramp. VOC and a rejected 1,023-byte input are
additional controls. Both inverse and unchanged forward operations are measured. Each
iteration resets a preallocated buffer; process startup, input/expected-file reads and
reset are included. Iterations are `max(2, min(4096, 8,388,608 / max(length, 1)))`.
Complete output bytes and applied flags must match immutable expected buffers generated
by the exact baseline source. These are not pure vector-throughput figures.

The all-stride standalone candidate is only a screening probe. Stride 1 improves
0.47–2.97% inverse CPU and is closed as low value; stride 4 costs 33.97–38.43% more and
is rejected. Stride 3 improves 35.20–78.39%, while stride 2 improves 2.12–4.13%. Stride
3 is integrated first, followed by a separate incremental stride-2 experiment. The
ordinary baseline already contains task-21 forward NEON; the probe name scalar denotes
the preceding inverse implementation, not a globally scalar machine-code build.

| Input / direction | Elapsed / CPU change |
| --- | --- |
| stride1-corpus / forward | -0.69% / -1.77% |
| stride1-corpus / inverse | -1.19% / -0.54% |
| stride1-zero / forward | +1.25% / +0.79% |
| stride1-zero / inverse | -2.53% / -1.22% |
| stride1-toggle / forward | +0.52% / +0.73% |
| stride1-toggle / inverse | -2.13% / -0.71% |
| stride1-mixed / forward | +0.42% / +0.08% |
| stride1-mixed / inverse | -2.45% / -2.97% |
| stride1-noise / forward | +0.29% / +0.84% |
| stride1-noise / inverse | -1.19% / -0.47% |
| stride1-short / forward | +0.71% / +0.45% |
| stride1-short / inverse | +0.35% / -0.81% |
| stride2-corpus / forward | +0.60% / -0.51% |
| stride2-corpus / inverse | -1.68% / -3.61% |
| stride2-zero / forward | +0.12% / -0.16% |
| stride2-zero / inverse | -3.18% / -3.42% |
| stride2-toggle / forward | +0.75% / +0.05% |
| stride2-toggle / inverse | -1.90% / -3.48% |
| stride2-mixed / forward | -0.13% / -0.68% |
| stride2-mixed / inverse | -2.71% / -3.72% |
| stride2-noise / forward | -1.23% / -1.10% |
| stride2-noise / inverse | -2.37% / -3.77% |
| stride2-short / forward | +1.08% / +0.12% |
| stride2-short / inverse | -0.92% / -2.12% |
| stride3-corpus / forward | +3.17% / +3.83% |
| stride3-corpus / inverse | -48.81% / -56.50% |
| stride3-zero / forward | +5.58% / +4.81% |
| stride3-zero / inverse | -28.54% / -35.20% |
| stride3-toggle / forward | +3.26% / +3.94% |
| stride3-toggle / inverse | -29.66% / -35.98% |
| stride3-mixed / forward | +3.30% / +4.16% |
| stride3-mixed / inverse | -29.77% / -36.46% |
| stride3-noise / forward | +1.88% / +3.53% |
| stride3-noise / inverse | -72.32% / -78.39% |
| stride3-short / forward | +2.73% / +2.88% |
| stride3-short / inverse | -26.00% / -35.38% |
| stride4-corpus / forward | -0.80% / -0.61% |
| stride4-corpus / inverse | +28.01% / +38.31% |
| stride4-zero / forward | -0.55% / -0.16% |
| stride4-zero / inverse | +28.86% / +38.36% |
| stride4-toggle / forward | +0.25% / -0.23% |
| stride4-toggle / inverse | +27.18% / +38.43% |
| stride4-mixed / forward | +0.06% / +0.22% |
| stride4-mixed / inverse | +27.72% / +38.14% |
| stride4-noise / forward | -0.93% / -1.09% |
| stride4-noise / inverse | +25.82% / +38.36% |
| stride4-short / forward | +1.20% / -0.02% |
| stride4-short / inverse | +18.22% / +33.97% |
| voc / forward | -0.48% / +0.90% |
| voc / inverse | -1.63% / -1.12% |
| tiny / forward | +1.13% / +0.43% |
| tiny / inverse | +0.61% / +0.76% |
| stride1-encoded-ramp / forward | +0.89% / +0.11% |
| stride1-encoded-ramp / inverse | -1.20% / -1.65% |
| stride2-encoded-ramp / forward | +0.74% / +0.35% |
| stride2-encoded-ramp / inverse | -3.08% / -4.13% |
| stride3-encoded-ramp / forward | +2.61% / +3.84% |
| stride3-encoded-ramp / inverse | -30.24% / -37.73% |
| stride4-encoded-ramp / forward | -0.13% / -0.17% |
| stride4-encoded-ramp / inverse | +28.35% / +37.86% |

## Archive results and reference limitations

The pinned generated media corpus is inherited from codec-performance task 12 through
task 21. Four 2,097,155-byte inputs represent mono 8-bit WAV, stereo 8-bit WAV, BMP24
and stereo 16-bit WAV (strides 1/2/3/4); stride 2 changes the pinned mono input channel
header. These are generated benchmark inputs, not natural recordings. Mixed media uses
256 KiB prefixes of five pinned originals, including VOC and an executable control,
totaling 1.25 MiB.

Other controls include 768 KiB of mixed Silesia prefixes, a 4 MiB SHA-256 counter
stream, a rejected 1,023-byte input, mode-disabled pairs, and recognized
noise/long-toggle input for each stride. All input hashes are checked against pinned
manifests. The focused modern parity set includes multimedia options, wave boundaries,
solid resets and thresholds around 1,024 bytes.

Compression (`a`) must match frozen C after normalizing only the documented variable
UHA06 header fields; archive size and all other bytes remain exact. Extraction (`x`)
uses the same frozen-C archive and checks the complete output tree outside timing.
Preflight includes each binary's own round trip, candidate cross-extraction and
reference extraction of frozen-C output. Direct comparisons to the preceding candidate
isolate an additional stride; compression and unaccelerated strides remain controls.

In each of the two integrated stages, newer C passes its own LZ78 round trips but fails
candidate cross-extraction and extraction of the frozen-C archive for all five LZ78
workloads. These are interoperability limitations, not failed own round trips. Twenty
failed preflight steps and twenty excluded newer-C timing comparisons are preserved
across the stages. All measured comparisons pass their required preflight; no invalid
newer-C result is credited as a speedup. Added noise/toggle reference checks all pass.

### stride3-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1 / mz / a | previous-rust | +3.73% / +2.20% |
| stride1 / mz / x | previous-rust | -0.41% / -0.16% |
| stride1 / mz / a | frozen-c | -40.34% / -44.39% |
| stride1 / mz / x | frozen-c | -29.01% / -32.91% |
| stride1 / mz / a | newer-c | -41.13% / -45.12% |
| stride1 / mz / x | newer-c | -28.00% / -32.54% |
| stride1 / m1 / a | previous-rust | +0.45% / +0.27% |
| stride1 / m1 / x | previous-rust | -5.33% / -1.38% |
| stride1 / m1 / a | frozen-c | -10.14% / -10.49% |
| stride1 / m1 / x | frozen-c | -9.27% / -13.62% |
| stride1 / m1 / a | newer-c | -8.61% / -8.39% |
| stride1 / m1 / x | newer-c | -6.32% / -10.13% |
| stride1 / mz-off / a | previous-rust | +1.01% / +0.71% |
| stride1 / mz-off / x | previous-rust | +0.78% / +0.28% |
| stride1 / mz-off / a | frozen-c | -42.30% / -47.38% |
| stride1 / mz-off / x | frozen-c | -23.39% / -28.35% |
| stride1 / mz-off / a | newer-c | -40.77% / -45.82% |
| stride1 / mz-off / x | newer-c | -20.79% / -27.00% |
| stride2 / mz / a | previous-rust | +0.76% / -0.05% |
| stride2 / mz / x | previous-rust | -0.20% / -0.13% |
| stride2 / mz / a | frozen-c | -42.47% / -47.90% |
| stride2 / mz / x | frozen-c | -29.32% / -34.34% |
| stride2 / mz / a | newer-c | -41.89% / -46.82% |
| stride2 / mz / x | newer-c | -28.38% / -34.06% |
| stride2 / m1 / a | previous-rust | -0.42% / -0.23% |
| stride2 / m1 / x | previous-rust | -0.11% / +0.13% |
| stride2 / m1 / a | frozen-c | -11.35% / -11.18% |
| stride2 / m1 / x | frozen-c | -9.28% / -13.53% |
| stride2 / m1 / a | newer-c | -8.02% / -8.43% |
| stride2 / m1 / x | newer-c | -7.20% / -10.32% |
| stride2 / mz-off / a | previous-rust | -0.17% / -0.10% |
| stride2 / mz-off / x | previous-rust | -1.87% / -3.01% |
| stride2 / mz-off / a | frozen-c | -40.39% / -46.90% |
| stride2 / mz-off / x | frozen-c | -22.54% / -27.83% |
| stride2 / mz-off / a | newer-c | -40.66% / -45.88% |
| stride2 / mz-off / x | newer-c | -23.37% / -26.68% |
| stride3 / mz / a | previous-rust | +0.70% / +0.52% |
| stride3 / mz / x | previous-rust | -13.29% / -14.56% |
| stride3 / mz / a | frozen-c | -42.66% / -48.29% |
| stride3 / mz / x | frozen-c | -31.46% / -36.19% |
| stride3 / mz / a | newer-c | -42.58% / -47.16% |
| stride3 / mz / x | newer-c | -29.91% / -34.42% |
| stride3 / m1 / a | previous-rust | +0.09% / +0.22% |
| stride3 / m1 / x | previous-rust | +0.86% / -0.34% |
| stride3 / m1 / a | frozen-c | -10.57% / -10.61% |
| stride3 / m1 / x | frozen-c | -12.62% / -15.13% |
| stride3 / m1 / a | newer-c | -7.23% / -7.66% |
| stride3 / m1 / x | newer-c | -9.62% / -13.32% |
| stride3 / mz-off / a | previous-rust | +0.83% / -0.06% |
| stride3 / mz-off / x | previous-rust | +0.82% / +0.49% |
| stride3 / mz-off / a | frozen-c | -42.51% / -48.06% |
| stride3 / mz-off / x | frozen-c | -23.81% / -27.95% |
| stride3 / mz-off / a | newer-c | -40.23% / -45.81% |
| stride3 / mz-off / x | newer-c | -22.56% / -27.32% |
| stride4 / mz / a | previous-rust | -0.66% / +0.17% |
| stride4 / mz / x | previous-rust | -1.40% / -0.10% |
| stride4 / mz / a | frozen-c | -44.80% / -49.88% |
| stride4 / mz / x | frozen-c | -31.64% / -35.94% |
| stride4 / mz / a | newer-c | -44.56% / -49.37% |
| stride4 / mz / x | newer-c | -30.15% / -33.96% |
| stride4 / m1 / a | previous-rust | +0.32% / +0.28% |
| stride4 / m1 / x | previous-rust | +0.52% / +0.50% |
| stride4 / m1 / a | frozen-c | -9.56% / -9.99% |
| stride4 / m1 / x | frozen-c | -9.82% / -13.57% |
| stride4 / m1 / a | newer-c | -7.57% / -8.31% |
| stride4 / m1 / x | newer-c | -8.36% / -9.65% |
| stride4 / mz-off / a | previous-rust | -1.36% / -0.47% |
| stride4 / mz-off / x | previous-rust | -1.37% / -0.32% |
| stride4 / mz-off / a | frozen-c | -41.45% / -47.52% |
| stride4 / mz-off / x | frozen-c | -23.48% / -27.97% |
| stride4 / mz-off / a | newer-c | -41.25% / -46.49% |
| stride4 / mz-off / x | newer-c | -23.02% / -27.09% |
| mixed-media / mz / a | previous-rust | -0.32% / -0.20% |
| mixed-media / mz / x | previous-rust | -1.39% / -1.52% |
| mixed-media / mz / a | frozen-c | -47.88% / -51.95% |
| mixed-media / mz / x | frozen-c | -10.52% / -11.86% |
| mixed-media / mz / a | newer-c | -46.07% / -50.21% |
| mixed-media / mz / x | newer-c | -9.89% / -10.65% |
| mixed-media / m1 / a | previous-rust | -0.23% / -0.12% |
| mixed-media / m1 / x | previous-rust | +1.30% / +1.60% |
| mixed-media / m1 / a | frozen-c | -13.39% / -13.99% |
| mixed-media / m1 / x | frozen-c | -23.43% / -29.55% |
| mixed-media / m1 / a | newer-c | -9.43% / -9.74% |
| mixed-media / m1 / x | newer-c | -21.01% / -25.65% |
| mixed-media / mx / a | previous-rust | -0.62% / -0.60% |
| mixed-media / mx / x | previous-rust | -0.20% / +0.04% |
| mixed-media / mx / a | frozen-c | -44.86% / -45.76% |
| mixed-media / mx / x | frozen-c | -16.13% / -17.16% |
| mixed-media / mx / a | newer-c | -17.58% / -18.54% |
| mixed-media / mx / x | newer-c | -15.75% / -17.39% |
| normal / m1 / a | previous-rust | +0.65% / +0.65% |
| normal / m1 / x | previous-rust | -0.28% / -0.30% |
| normal / m1 / a | frozen-c | -25.70% / -25.89% |
| normal / m1 / x | frozen-c | -9.86% / -10.06% |
| normal / m1 / a | newer-c | -20.22% / -20.65% |
| normal / m1 / x | newer-c | -8.30% / -8.66% |
| incompressible / mz / a | previous-rust | +0.79% / +0.77% |
| incompressible / mz / x | previous-rust | -0.09% / -0.07% |
| incompressible / mz / a | frozen-c | -28.49% / -28.78% |
| incompressible / mz / x | frozen-c | +2.91% / +2.93% |
| incompressible / mz / a | newer-c | -27.85% / -28.15% |
| incompressible / mz / x | newer-c | +5.21% / +5.25% |
| tiny / mz / a | previous-rust | -1.25% / +0.15% |
| tiny / mz / x | previous-rust | +0.23% / -1.85% |
| tiny / mz / a | frozen-c | -2.82% / -6.17% |
| tiny / mz / x | frozen-c | -3.76% / +0.44% |
| tiny / mz / a | newer-c | -0.45% / +2.84% |
| tiny / mz / x | newer-c | +3.83% / +6.28% |
| stride1 / mw / a | previous-rust | -0.15% / -0.42% |
| stride1 / mw / x | previous-rust | -0.09% / -0.18% |
| stride1 / mw / a | frozen-c | -7.12% / -7.16% |
| stride1 / mw / x | frozen-c | +2.71% / +3.47% |
| stride2 / mw / a | previous-rust | +0.32% / -0.01% |
| stride2 / mw / x | previous-rust | -0.59% / -0.29% |
| stride2 / mw / a | frozen-c | -5.65% / -5.37% |
| stride2 / mw / x | frozen-c | +2.24% / +2.43% |
| stride3 / mw / a | previous-rust | -0.10% / +0.00% |
| stride3 / mw / x | previous-rust | -5.58% / -6.35% |
| stride3 / mw / a | frozen-c | -7.42% / -8.07% |
| stride3 / mw / x | frozen-c | +1.71% / +1.04% |
| stride4 / mw / a | previous-rust | +0.05% / +0.13% |
| stride4 / mw / x | previous-rust | +0.30% / +0.31% |
| stride4 / mw / a | frozen-c | -7.95% / -8.59% |
| stride4 / mw / x | frozen-c | +1.86% / +1.81% |
| mixed-media / mw / a | previous-rust | +0.62% / +0.20% |
| mixed-media / mw / x | previous-rust | -1.13% / -1.40% |
| mixed-media / mw / a | frozen-c | -9.86% / -10.67% |
| mixed-media / mw / x | frozen-c | +0.95% / +1.13% |

### stride23-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1 / mz / a | previous-rust | +0.54% / -0.04% |
| stride1 / mz / x | previous-rust | +3.83% / +3.65% |
| stride1 / mz / a | frozen-c | -40.87% / -45.31% |
| stride1 / mz / x | frozen-c | -29.30% / -33.60% |
| stride1 / mz / a | newer-c | -39.42% / -44.06% |
| stride1 / mz / x | newer-c | -27.99% / -32.08% |
| stride1 / m1 / a | previous-rust | +0.32% / -0.24% |
| stride1 / m1 / x | previous-rust | -0.25% / +0.93% |
| stride1 / m1 / a | frozen-c | -10.89% / -11.70% |
| stride1 / m1 / x | frozen-c | -7.89% / -12.42% |
| stride1 / m1 / a | newer-c | -8.56% / -8.15% |
| stride1 / m1 / x | newer-c | -7.68% / -10.63% |
| stride1 / mz-off / a | previous-rust | -0.49% / +0.52% |
| stride1 / mz-off / x | previous-rust | +1.19% / +0.05% |
| stride1 / mz-off / a | frozen-c | -41.19% / -46.89% |
| stride1 / mz-off / x | frozen-c | -25.81% / -30.53% |
| stride1 / mz-off / a | newer-c | -40.87% / -45.86% |
| stride1 / mz-off / x | newer-c | -21.67% / -26.38% |
| stride2 / mz / a | previous-rust | -0.50% / -0.36% |
| stride2 / mz / x | previous-rust | +0.57% / -0.60% |
| stride2 / mz / a | frozen-c | -43.33% / -48.29% |
| stride2 / mz / x | frozen-c | -30.25% / -35.27% |
| stride2 / mz / a | newer-c | -41.91% / -46.86% |
| stride2 / mz / x | newer-c | -30.22% / -34.42% |
| stride2 / m1 / a | previous-rust | -0.30% / -0.53% |
| stride2 / m1 / x | previous-rust | -0.20% / -0.94% |
| stride2 / m1 / a | frozen-c | -9.59% / -10.39% |
| stride2 / m1 / x | frozen-c | -11.39% / -13.51% |
| stride2 / m1 / a | newer-c | -7.93% / -7.71% |
| stride2 / m1 / x | newer-c | -9.91% / -12.00% |
| stride2 / mz-off / a | previous-rust | -0.10% / +0.28% |
| stride2 / mz-off / x | previous-rust | -1.51% / +0.12% |
| stride2 / mz-off / a | frozen-c | -41.27% / -46.77% |
| stride2 / mz-off / x | frozen-c | -25.53% / -29.03% |
| stride2 / mz-off / a | newer-c | -40.67% / -46.33% |
| stride2 / mz-off / x | newer-c | -23.57% / -26.65% |
| stride3 / mz / a | previous-rust | +1.78% / +0.79% |
| stride3 / mz / x | previous-rust | -8.88% / -12.68% |
| stride3 / mz / a | frozen-c | -42.73% / -47.30% |
| stride3 / mz / x | frozen-c | -28.71% / -33.62% |
| stride3 / mz / a | newer-c | -41.60% / -46.12% |
| stride3 / mz / x | newer-c | -29.43% / -34.19% |
| stride3 / m1 / a | previous-rust | +0.14% / +0.37% |
| stride3 / m1 / x | previous-rust | -0.31% / -0.23% |
| stride3 / m1 / a | frozen-c | -9.80% / -10.16% |
| stride3 / m1 / x | frozen-c | -8.94% / -12.73% |
| stride3 / m1 / a | newer-c | -7.29% / -7.66% |
| stride3 / m1 / x | newer-c | -6.27% / -10.61% |
| stride3 / mz-off / a | previous-rust | +0.19% / +0.17% |
| stride3 / mz-off / x | previous-rust | +0.19% / -0.11% |
| stride3 / mz-off / a | frozen-c | -41.67% / -46.61% |
| stride3 / mz-off / x | frozen-c | -23.68% / -28.20% |
| stride3 / mz-off / a | newer-c | -40.56% / -46.07% |
| stride3 / mz-off / x | newer-c | -23.37% / -27.67% |
| stride4 / mz / a | previous-rust | -0.07% / +0.63% |
| stride4 / mz / x | previous-rust | +1.06% / +0.78% |
| stride4 / mz / a | frozen-c | -44.26% / -49.58% |
| stride4 / mz / x | frozen-c | -29.91% / -35.15% |
| stride4 / mz / a | newer-c | -42.33% / -48.05% |
| stride4 / mz / x | newer-c | -28.74% / -33.68% |
| stride4 / m1 / a | previous-rust | -0.18% / +1.01% |
| stride4 / m1 / x | previous-rust | -0.48% / -0.40% |
| stride4 / m1 / a | frozen-c | -10.20% / -10.46% |
| stride4 / m1 / x | frozen-c | -10.35% / -14.38% |
| stride4 / m1 / a | newer-c | -7.36% / -7.50% |
| stride4 / m1 / x | newer-c | -8.42% / -10.93% |
| stride4 / mz-off / a | previous-rust | +4.05% / +1.82% |
| stride4 / mz-off / x | previous-rust | +0.22% / +0.19% |
| stride4 / mz-off / a | frozen-c | -41.12% / -46.87% |
| stride4 / mz-off / x | frozen-c | -23.88% / -28.59% |
| stride4 / mz-off / a | newer-c | -39.46% / -45.25% |
| stride4 / mz-off / x | newer-c | -22.55% / -26.83% |
| mixed-media / mz / a | previous-rust | -0.18% / -0.57% |
| mixed-media / mz / x | previous-rust | -1.44% / -1.59% |
| mixed-media / mz / a | frozen-c | -47.92% / -51.89% |
| mixed-media / mz / x | frozen-c | -11.68% / -11.99% |
| mixed-media / mz / a | newer-c | -45.82% / -49.86% |
| mixed-media / mz / x | newer-c | -10.27% / -11.26% |
| mixed-media / m1 / a | previous-rust | -0.18% / +0.03% |
| mixed-media / m1 / x | previous-rust | +0.88% / -0.55% |
| mixed-media / m1 / a | frozen-c | -12.36% / -13.21% |
| mixed-media / m1 / x | frozen-c | -25.18% / -30.09% |
| mixed-media / m1 / a | newer-c | -7.33% / -7.87% |
| mixed-media / m1 / x | newer-c | -21.70% / -26.47% |
| mixed-media / mx / a | previous-rust | +0.33% / +0.11% |
| mixed-media / mx / x | previous-rust | -0.47% / -0.27% |
| mixed-media / mx / a | frozen-c | -44.47% / -45.37% |
| mixed-media / mx / x | frozen-c | -14.80% / -15.96% |
| mixed-media / mx / a | newer-c | -17.72% / -18.43% |
| mixed-media / mx / x | newer-c | -16.56% / -17.34% |
| normal / m1 / a | previous-rust | +0.43% / +0.59% |
| normal / m1 / x | previous-rust | -0.86% / -0.54% |
| normal / m1 / a | frozen-c | -24.86% / -25.23% |
| normal / m1 / x | frozen-c | -9.05% / -10.39% |
| normal / m1 / a | newer-c | -19.97% / -20.30% |
| normal / m1 / x | newer-c | -7.16% / -7.89% |
| incompressible / mz / a | previous-rust | -0.24% / -0.30% |
| incompressible / mz / x | previous-rust | -0.73% / -0.74% |
| incompressible / mz / a | frozen-c | -30.64% / -30.94% |
| incompressible / mz / x | frozen-c | +3.92% / +3.90% |
| incompressible / mz / a | newer-c | -28.79% / -29.12% |
| incompressible / mz / x | newer-c | +6.64% / +6.66% |
| tiny / mz / a | previous-rust | +0.37% / -0.00% |
| tiny / mz / x | previous-rust | -1.51% / +0.19% |
| tiny / mz / a | frozen-c | -5.27% / -4.99% |
| tiny / mz / x | frozen-c | +0.95% / -0.83% |
| tiny / mz / a | newer-c | +1.52% / +1.67% |
| tiny / mz / x | newer-c | +4.64% / +7.46% |
| stride1 / mw / a | previous-rust | -0.54% / -0.41% |
| stride1 / mw / x | previous-rust | -0.30% / +0.01% |
| stride1 / mw / a | frozen-c | -4.95% / -5.19% |
| stride1 / mw / x | frozen-c | +5.54% / +5.83% |
| stride2 / mw / a | previous-rust | +0.58% / +0.27% |
| stride2 / mw / x | previous-rust | -0.27% / -0.76% |
| stride2 / mw / a | frozen-c | -4.87% / -4.64% |
| stride2 / mw / x | frozen-c | +4.20% / +4.86% |
| stride3 / mw / a | previous-rust | +0.83% / +0.94% |
| stride3 / mw / x | previous-rust | -6.26% / -6.25% |
| stride3 / mw / a | frozen-c | -6.26% / -6.78% |
| stride3 / mw / x | frozen-c | +1.84% / +2.36% |
| stride4 / mw / a | previous-rust | -3.65% / -2.28% |
| stride4 / mw / x | previous-rust | +0.07% / -0.44% |
| stride4 / mw / a | frozen-c | -6.57% / -7.82% |
| stride4 / mw / x | frozen-c | +3.17% / +3.12% |
| mixed-media / mw / a | previous-rust | +0.59% / +0.57% |
| mixed-media / mw / x | previous-rust | -0.35% / -1.48% |
| mixed-media / mw / a | frozen-c | -10.50% / -11.12% |
| mixed-media / mw / x | frozen-c | -1.26% / +1.60% |

### stride23-compare-stride3-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride2 / mz / a | preceding-rust | +1.51% / +0.27% |
| stride2 / mz / x | preceding-rust | +5.27% / -1.36% |
| stride2 / mw / a | preceding-rust | +0.67% / +0.60% |
| stride2 / mw / x | preceding-rust | -0.68% / -1.00% |
| stride2 / mz-off / a | preceding-rust | -1.05% / -1.10% |
| stride2 / mz-off / x | preceding-rust | +0.44% / -0.62% |
| stride3 / mz / a | preceding-rust | -0.89% / +0.25% |
| stride3 / mz / x | preceding-rust | +1.00% / +1.19% |
| mixed-media / mz / a | preceding-rust | +0.24% / +0.27% |
| mixed-media / mz / x | preceding-rust | +0.94% / +0.77% |
| normal / m1 / a | preceding-rust | +0.11% / +0.01% |
| normal / m1 / x | preceding-rust | +0.46% / +0.46% |

### stride3-patterns-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1-noise / mz / a | previous-rust | -0.53% / -0.74% |
| stride1-noise / mz / x | previous-rust | +0.12% / -0.55% |
| stride1-noise / mz / a | frozen-c | -40.48% / -41.61% |
| stride1-noise / mz / x | frozen-c | -0.85% / -0.71% |
| stride1-noise / mz / a | newer-c | -40.33% / -40.85% |
| stride1-noise / mz / x | newer-c | +1.29% / +1.21% |
| stride1-toggle / mz / a | previous-rust | -0.12% / -0.33% |
| stride1-toggle / mz / x | previous-rust | +0.39% / -0.24% |
| stride1-toggle / mz / a | frozen-c | -40.51% / -44.71% |
| stride1-toggle / mz / x | frozen-c | -36.65% / -41.46% |
| stride1-toggle / mz / a | newer-c | -35.89% / -40.40% |
| stride1-toggle / mz / x | newer-c | -35.41% / -40.84% |
| stride2-noise / mz / a | previous-rust | +0.07% / -0.03% |
| stride2-noise / mz / x | previous-rust | -1.16% / -0.97% |
| stride2-noise / mz / a | frozen-c | -41.36% / -41.88% |
| stride2-noise / mz / x | frozen-c | +0.10% / +0.23% |
| stride2-noise / mz / a | newer-c | -41.15% / -41.78% |
| stride2-noise / mz / x | newer-c | +1.57% / +1.59% |
| stride2-toggle / mz / a | previous-rust | -1.13% / -0.57% |
| stride2-toggle / mz / x | previous-rust | +0.14% / +0.11% |
| stride2-toggle / mz / a | frozen-c | -41.20% / -46.11% |
| stride2-toggle / mz / x | frozen-c | -34.09% / -39.75% |
| stride2-toggle / mz / a | newer-c | -38.68% / -44.15% |
| stride2-toggle / mz / x | newer-c | -33.79% / -38.90% |
| stride3-noise / mz / a | previous-rust | -0.31% / -0.64% |
| stride3-noise / mz / x | previous-rust | -4.47% / -4.45% |
| stride3-noise / mz / a | frozen-c | -41.99% / -42.49% |
| stride3-noise / mz / x | frozen-c | -0.14% / -0.24% |
| stride3-noise / mz / a | newer-c | -41.50% / -42.18% |
| stride3-noise / mz / x | newer-c | +1.75% / +1.74% |
| stride3-toggle / mz / a | previous-rust | +1.83% / +0.76% |
| stride3-toggle / mz / x | previous-rust | -10.77% / -12.62% |
| stride3-toggle / mz / a | frozen-c | -39.65% / -45.39% |
| stride3-toggle / mz / x | frozen-c | -34.13% / -39.78% |
| stride3-toggle / mz / a | newer-c | -39.11% / -43.49% |
| stride3-toggle / mz / x | newer-c | -34.14% / -39.68% |
| stride4-noise / mz / a | previous-rust | +0.42% / +0.76% |
| stride4-noise / mz / x | previous-rust | +0.35% / +0.32% |
| stride4-noise / mz / a | frozen-c | -42.18% / -42.79% |
| stride4-noise / mz / x | frozen-c | +0.11% / +0.20% |
| stride4-noise / mz / a | newer-c | -41.44% / -41.93% |
| stride4-noise / mz / x | newer-c | +1.68% / +2.06% |
| stride4-toggle / mz / a | previous-rust | -1.20% / -0.36% |
| stride4-toggle / mz / x | previous-rust | +2.27% / +1.42% |
| stride4-toggle / mz / a | frozen-c | -41.63% / -47.56% |
| stride4-toggle / mz / x | frozen-c | -40.73% / -40.53% |
| stride4-toggle / mz / a | newer-c | -40.93% / -46.41% |
| stride4-toggle / mz / x | newer-c | -32.93% / -39.36% |

### stride3-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1 / mz / a | previous-rust | -0.01% / +0.61% |
| stride1 / mz / x | previous-rust | -0.03% / -0.42% |
| stride1 / mw / a | previous-rust | -0.78% / -0.54% |
| stride1 / mw / x | previous-rust | -1.71% / -0.34% |
| stride2 / mz / a | previous-rust | -1.42% / -1.07% |
| stride2 / mz / x | previous-rust | -0.74% / -0.35% |
| stride2 / mw / a | previous-rust | +0.73% / +0.81% |
| stride2 / mw / x | previous-rust | +0.34% / +0.34% |
| stride3 / mz / a | previous-rust | +0.73% / -0.24% |
| stride3 / mz / x | previous-rust | -11.02% / -13.94% |
| stride3 / mw / a | previous-rust | -0.09% / +0.10% |
| stride3 / mw / x | previous-rust | -5.97% / -5.73% |
| stride4 / mz / a | previous-rust | +1.19% / +0.34% |
| stride4 / mz / x | previous-rust | +1.05% / +0.80% |
| stride4 / mw / a | previous-rust | +0.08% / -0.29% |
| stride4 / mw / x | previous-rust | -2.98% / -1.56% |
| mixed-media / mz / a | previous-rust | +0.60% / +0.85% |
| mixed-media / mz / x | previous-rust | -1.46% / -1.37% |
| mixed-media / mw / a | previous-rust | -1.84% / -1.12% |
| mixed-media / mw / x | previous-rust | -1.32% / -2.04% |
| stride3 / m1 / a | previous-rust | +0.36% / +0.29% |
| stride3 / m1 / x | previous-rust | -0.79% / -1.47% |
| stride3 / mz-off / a | previous-rust | +0.55% / +1.10% |
| stride3 / mz-off / x | previous-rust | -0.61% / -0.56% |
| stride2 / mz-off / a | previous-rust | -0.94% / +0.37% |
| stride2 / mz-off / x | previous-rust | +0.32% / -0.21% |
| normal / m1 / a | previous-rust | +0.68% / +0.51% |
| normal / m1 / x | previous-rust | +0.10% / +0.62% |

### Absolute time, memory and size

Final-candidate primary comparisons against preceding Rust; structured evidence
preserves these metrics for every comparison.

| Input / mode / operation | Prior CPU (s) | Candidate CPU (s) | Prior / candidate RSS (MiB) | Archive bytes |
| --- | --- | --- | --- | --- |
| stride1 / mz / a | 0.007224 | 0.007383 | 14.09 / 14.09 | 9,280 |
| stride1 / mz / x | 0.007742 | 0.007729 | 12.03 / 12.03 | 9,280 |
| stride1 / m1 / a | 0.018619 | 0.018669 | 48.31 / 48.31 | 8,344 |
| stride1 / m1 / x | 0.004360 | 0.004300 | 12.14 / 12.14 | 8,344 |
| stride1 / mz-off / a | 0.005944 | 0.005987 | 14.08 / 14.08 | 9,303 |
| stride1 / mz-off / x | 0.006953 | 0.006973 | 12.02 / 12.02 | 9,303 |
| stride2 / mz / a | 0.006898 | 0.006894 | 14.09 / 14.09 | 9,311 |
| stride2 / mz / x | 0.007647 | 0.007638 | 12.03 / 12.03 | 9,311 |
| stride2 / m1 / a | 0.018461 | 0.018418 | 48.31 / 48.31 | 8,347 |
| stride2 / m1 / x | 0.004317 | 0.004322 | 12.14 / 12.14 | 8,347 |
| stride2 / mz-off / a | 0.005934 | 0.005928 | 14.08 / 14.08 | 9,304 |
| stride2 / mz-off / x | 0.007231 | 0.007013 | 12.02 / 12.02 | 9,304 |
| stride3 / mz / a | 0.006801 | 0.006836 | 14.09 / 14.09 | 9,287 |
| stride3 / mz / x | 0.008698 | 0.007432 | 12.03 / 12.03 | 9,287 |
| stride3 / m1 / a | 0.018892 | 0.018933 | 48.31 / 48.31 | 8,331 |
| stride3 / m1 / x | 0.004358 | 0.004342 | 12.14 / 12.14 | 8,331 |
| stride3 / mz-off / a | 0.005897 | 0.005893 | 14.08 / 14.08 | 9,290 |
| stride3 / mz-off / x | 0.006922 | 0.006955 | 12.02 / 12.02 | 9,290 |
| stride4 / mz / a | 0.006785 | 0.006797 | 14.09 / 14.09 | 9,305 |
| stride4 / mz / x | 0.007704 | 0.007696 | 12.03 / 12.03 | 9,305 |
| stride4 / m1 / a | 0.018551 | 0.018603 | 48.31 / 48.31 | 8,347 |
| stride4 / m1 / x | 0.004337 | 0.004358 | 12.14 / 12.14 | 8,347 |
| stride4 / mz-off / a | 0.005901 | 0.005873 | 14.08 / 14.08 | 9,305 |
| stride4 / mz-off / x | 0.006933 | 0.006911 | 12.02 / 12.02 | 9,305 |
| mixed-media / mz / a | 0.009313 | 0.009295 | 10.73 / 10.75 | 52,752 |
| mixed-media / mz / x | 0.013345 | 0.013143 | 8.81 / 8.81 | 52,752 |
| mixed-media / m1 / a | 0.024139 | 0.024110 | 27.66 / 27.66 | 21,108 |
| mixed-media / m1 / x | 0.005520 | 0.005608 | 7.38 / 7.38 | 21,108 |
| mixed-media / mx / a | 0.048302 | 0.048012 | 31.07 / 31.09 | 20,788 |
| mixed-media / mx / x | 0.028219 | 0.028229 | 27.82 / 27.83 | 20,788 |
| normal / m1 / a | 0.076197 | 0.076691 | 18.64 / 18.64 | 248,362 |
| normal / m1 / x | 0.026499 | 0.026420 | 6.36 / 6.36 | 248,362 |
| incompressible / mz / a | 0.136059 | 0.137102 | 24.80 / 24.80 | 4,362,343 |
| incompressible / mz / x | 0.251502 | 0.251314 | 18.19 / 18.19 | 4,362,343 |
| tiny / mz / a | 0.002605 | 0.002609 | 6.00 / 6.00 | 1,201 |
| tiny / mz / x | 0.002627 | 0.002578 | 5.98 / 5.98 | 1,201 |
| stride1 / mw / a | 0.027548 | 0.027433 | 12.31 / 12.31 | 2,235,634 |
| stride1 / mw / x | 0.018545 | 0.018512 | 10.17 / 10.17 | 2,235,634 |
| stride2 / mw / a | 0.027010 | 0.027007 | 12.31 / 12.31 | 2,236,282 |
| stride2 / mw / x | 0.018452 | 0.018399 | 10.17 / 10.17 | 2,236,282 |
| stride3 / mw / a | 0.026886 | 0.026887 | 12.31 / 12.31 | 2,239,300 |
| stride3 / mw / x | 0.019400 | 0.018168 | 10.17 / 10.17 | 2,239,300 |
| stride4 / mw / a | 0.026605 | 0.026640 | 12.31 / 12.31 | 2,234,760 |
| stride4 / mw / x | 0.018290 | 0.018347 | 10.17 / 10.16 | 2,234,760 |
| mixed-media / mw / a | 0.018029 | 0.018065 | 8.75 / 8.75 | 1,392,948 |
| mixed-media / mw / x | 0.013189 | 0.013005 | 7.36 / 7.36 | 1,392,948 |

## Validation and review

One new integration test first passes against the unchanged baseline in debug and
release. An independent original scalar channel model restores arbitrary encoded bytes
directly, without generating expected values through forward filtering or the new prefix
formula. Six headers, two base lengths (1,024/4,096), sixteen tails, six patterns and
sixteen allocation alignments produce 18,432 complete-output comparisons. Patterns
include all-zero, long 0x80 chains with a later positive byte, all 0xff, alternating
signs, full byte ramps and deterministic noise. Hand-derived repeated 0x80 and 0xff
outputs anchor the oracle. Full headers, flags and padding guards are checked.

The all-stride standalone candidate passes that oracle in debug and optimized builds
before timing. Existing filter-2/3/4/5 fixtures, scalar channel oracle and task-21
forward tests remain unchanged. Each integrated stage passes 78 core and nine transform
tests in debug/release, formatting, workspace/all-target/all-feature Clippy, all 102
selected affected modern parity cases and all 219 original legacy archives (48 UHA02, 68
UHA03, 103 UHA04).

Final release workspace validation passes 269 tests, with two intentionally ignored
child-process fixtures. The focused completion gate passes 87 tests. Full 731-case
modern parity and full debug workspace remain deferred to campaign acceptance. Valid
original UHA03 method-78/79 fixture acquisition remains deferred.

The final source is restored from the measured stride3 snapshot with fresh mtimes, then
rebuilt and required to match that exact pinned executable. Full implementation/source
checkpoints precede final validation. The focused completion record retains its entire
log, including core tests omitted by the task-done wrapper tail. Task 22 receives a
separate commit; the requested push before it was already up to date. Task 23 is not
started.

All 239 Rust/Cargo files are audited; 237 remain unchanged. The author checked exclusive
direction, wrapping sums, per-round source snapshots, carry initialization, stride-three
rotation and bounded block/tail access. No unresolved correctness or scope issue was
found. No independent or delegated review was performed.

The audit verifies 9,829 artifact identities, source-bound logs, inputs/binaries,
complete outputs, samples/medians, reference limitations and final executable identity.
Initial, implementation and pre-validation checkpoints plus resumable per-case/per-pair
records remain under `build/legacy-neon-22/`. Prior task artifacts are preserved;
`RESUME.md` records completion. Actions remain disabled.

## Reproduction

The [structured evidence](legacy-neon-22.json) embeds scripts, source variants,
assembly, observations and identities. `common.py` supplies the pinned offline Cargo
environment. `setup.py` pins the task-21 baseline and inherited inputs; `prepare.py`
supplies fresh profile instrumentation and parity selection. `add-tests.py` validates
the independent test on baseline; `profile-run.py` records diagnostic spans.
`variants.py`, `kernel-prepare.py` and `kernel-run.py` build and screen the all-stride
candidate. Restore implementation snapshots with fresh source mtimes, then run
`validate-stage.py STAGE` and `benchmark.py STAGE LABEL`. Preserve prior attempts; reuse
requires matching source, binary and log hashes.

Task 22 ends here. Task 23 has not started.
