# Legacy/NEON task 21 — Multimedia forward filtering

Date: 2026-11-30. Task 21 complete; task 22 pending.

Retain bounded sixteen-byte forward filtering for strides 1, 2 and 3; keep stride 4 on
the existing constant-stride loop. Against the preceding Rust, final-candidate
primary/repeat LZP compression CPU falls 9.64–9.87% for stride 1, 1.79–2.22% for stride
2 and 11.17–11.28% for stride 3. Mixed-media LZP compression uses 4.79–5.50% less CPU.
Stride-3 LZ78 compression improves 3.38–3.84%; other LZ78 changes are small. Exact bytes
and applied flags are preserved.

Stride 2 has a smaller, provisional benefit, supported by an independent preceding-stage
comparison (2.29% less LZP compression CPU) and 8.01–9.39% kernel savings. Recognized
noise costs 0.82% more compression CPU for stride 2, while long-toggle input improves
3.42%; this does not establish a gain for every input. Stride 4 is rejected before
integration after 47.92–55.16% forward kernel regressions. Unchanged-path controls and
all negative samples remain visible. A direct preceding-stage mixed-media extraction
comparison costs 5.61% more CPU; final-candidate primary/repeat comparisons against the
original baseline instead use 0.68%/1.29% less CPU. No inverse-algorithm gain is
claimed. Generated media are limited benchmark evidence, not natural-recording or
cross-platform performance claims. The CLI size stays 1,435,408 bytes; per-workload
process RSS is reported below.

## Scope and method

Only modern multimedia forward filtering is evaluated. Header classification, the
36-byte preserved prefix, applied flags, operation resets, inverse filtering and all
other codecs remain unchanged. The existing constant-stride implementation remains the
fallback. No unsafe code, dependencies, runtime CPU dispatch, heap allocation or public
API changes are introduced.

Base `234f8bc2f76c66913770557bb091a98f245c26d3`, branch `codex/legacy-neon-experiments`.
Positive task 19 was pushed and remotely verified. Negative task 20 was committed
separately before task 21 and not pushed on its own. The user authorized completing
these next two tasks and pushing positive results. GitHub Actions remain disabled; task
22 is outside this request.

Native Apple M3 Max; ordinary Rust 1.98.1 / LLVM 22.1.8 release with thin LTO and one
codegen unit, no native target flags or PGO. Newer C remains pinned at upstream
`dde87c26501855069580ea44359b00519f9e4eaf`. These measurements do not establish
performance on other architectures.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | f9b29bd9163d1e6f3fab8eb6599896943c917ce459977f31e9db94cff9237c9d | 1435408 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| stride1 | 7d27e230f0839b16af350378e5d69ed266b945744d21da81ef3c3f92dee83c8e | 1435408 |
| stride12 | 6938e1693097758f7fa026dcd4fb0804b5f6a080f2751f34079e3c318b9943a8 | 1435408 |
| stride123 | 9dda3ceba1e9b873eba4be8aa08032426f2b5d7881ca248a2c18a89a90d6ebc5 | 1435408 |
| final Rust | 9dda3ceba1e9b873eba4be8aa08032426f2b5d7881ca248a2c18a89a90d6ebc5 | 1435408 |

Each comparison excludes one warmup per executable/operation and contains eight
alternating measured pairs. Builds, tests and profilers run outside timing. Raw process
wall/CPU time, peak RSS, commands, archive sizes and verification remain available.
Negative changes mean less time: `100 * (candidate/reference - 1)`, not throughput
percentages. Small results around 1–2% are provisional.

Evidence contains 480 valid archive comparisons, 52 whole-transform kernel comparisons
and 30 failed reference preflight steps, preserved separately.

## Exact state rule and implementation

For one channel, let `d = raw - previous` modulo 256 and let `q` be the old direction
bit. The original algorithm emits `q ? -d : d`, then toggles direction if the emitted
byte is at least 128. This gives the exact next-state rule `q_next = sign(d) XOR (((d &
127) == 0) AND q)`: zero holds direction, 0x80 toggles it, positive nonzero deltas reset
it to false, and other negative deltas reset it to true. In particular, 0x80 cannot be
handled like an ordinary negative delta because its wrapping negation is also 0x80.

The bounded candidate copies sixteen original bytes before writing output. It computes
channel deltas and composes the direction transitions at distances STRIDE, 2×STRIDE,
4×STRIDE and 8×STRIDE where applicable. Each composition round reads snapshots of the
preceding round. This preserves long hold/toggle chains while allowing independent
operations across samples. Output uses the direction before each sample, not the
inclusive state after it.

Raw-byte and direction carry arrays start at zero, keeping the header out of prediction.
Their last STRIDE entries become the next block's incoming channel order. This rotates
correctly for stride 3 when a sixteen-byte block ends partway through a frame. A scalar
tail uses the same incoming state. The original inverse/scalar function body is
preserved exactly; only guarded forward dispatch arms and two private helpers are added
in candidate stages.

Disassembly of the exact retained CLI confirms partial compiler-generated NEON,
including six sub.8b and seven eor.8b instructions plus packed sign/mask operations in
the multimedia transform. Prefix composition also uses scalar integer operations; this
is not a wholly sixteen-lane vector kernel and the gains cannot be assigned solely to
NEON. Standalone probes inline their transform into main; their complete bodies and the
actual CLI body are preserved separately. An initial assembly counter omitted eight-byte
lane mnemonics; corrected counters and original records are both preserved. No explicit
target-feature flags or architecture dispatch are added.

## Baseline profiles

An isolated baseline build measures forward/inverse filtering separately from total CLI
time. Instrumentation overhead is included, so these spans are diagnostic. LZP and LZ78
use this reversible byte transform; ALZ and PPM use their own multimedia prediction and
serve as unchanged-path controls here. `mz-off` uses the same input with explicit `-mz
-mm-`.

| Input / mode | Compress CLI / forward filter (ms) | Extract CLI / inverse filter (ms) |
| --- | --- | --- |
| stride1 / mz | 17.185 / 3.370 | 10.812 / 1.788 |
| stride1 / m1 | 21.808 / 0.000 | 3.212 / 0.000 |
| stride1 / mz-off | 4.944 / 0.000 | 5.574 / 0.000 |
| stride2 / mz | 5.732 / 1.157 | 5.875 / 0.662 |
| stride2 / m1 | 16.776 / 0.000 | 2.672 / 0.000 |
| stride2 / mz-off | 4.335 / 0.000 | 5.135 / 0.000 |
| stride3 / mz | 6.124 / 1.780 | 6.981 / 1.738 |
| stride3 / m1 | 16.643 / 0.000 | 2.609 / 0.000 |
| stride3 / mz-off | 4.239 / 0.000 | 5.174 / 0.000 |
| stride4 / mz | 4.985 / 0.723 | 5.749 / 0.588 |
| stride4 / m1 | 16.483 / 0.000 | 2.597 / 0.000 |
| stride4 / mz-off | 4.306 / 0.000 | 5.234 / 0.000 |
| mixed-media / mz | 8.374 / 1.023 | 11.830 / 0.719 |
| mixed-media / m1 | 21.828 / 0.000 | 3.951 / 0.000 |
| mixed-media / mx | 44.826 / 0.000 | 25.827 / 0.000 |
| normal / m1 | 74.818 / 0.000 | 24.524 / 0.000 |
| incompressible / mz | 127.247 / 0.000 | 246.170 / 0.000 |
| tiny / mz | 1.085 / 0.000 | 0.985 / 0.000 |
| stride1 / mw | 30.039 / 2.120 | 17.507 / 1.151 |
| stride2 / mw | 26.614 / 1.188 | 17.147 / 0.661 |
| stride3 / mw | 26.252 / 1.809 | 18.060 / 1.708 |
| stride4 / mw | 25.221 / 0.730 | 17.039 / 0.597 |
| mixed-media / mw | 17.140 / 0.995 | 11.850 / 0.694 |

## Kernel screening

Whole-transform probes cover each stride with the inherited corpus, zero holds, long
0x80 toggles, mixed signs, deterministic noise and a short accepted input. VOC and a
rejected 1,023-byte input are additional cases. Both forward and unchanged inverse
operations are measured. Each iteration resets a preallocated buffer;
input/expected-file reads, reset and process startup are included. Iterations are
`max(2, min(4096, 8,388,608 / max(length, 1)))`. Final bytes and applied flags must
match the immutable baseline output. These are not pure vector-throughput figures.

The all-stride standalone candidate is used for screening only. Stride 4 costs
47.92–55.16% more forward CPU across its six controls and is never integrated into
production. Strides 1, 2 and 3 proceed to sequential archive experiments. Inverse
timings are controls and are not credited as forward-algorithm gains.

| Input / direction | Elapsed / CPU change |
| --- | --- |
| stride1-corpus / forward | -20.85% / -24.69% |
| stride1-corpus / inverse | -15.20% / -18.09% |
| stride1-zero / forward | -20.40% / -24.22% |
| stride1-zero / inverse | -13.97% / -18.01% |
| stride1-toggle / forward | -20.73% / -24.80% |
| stride1-toggle / inverse | -15.03% / -17.83% |
| stride1-mixed / forward | -22.47% / -25.58% |
| stride1-mixed / inverse | -15.38% / -18.12% |
| stride1-noise / forward | -21.39% / -24.94% |
| stride1-noise / inverse | -14.75% / -18.92% |
| stride1-short / forward | -19.30% / -25.40% |
| stride1-short / inverse | -12.71% / -17.56% |
| stride2-corpus / forward | -7.91% / -9.02% |
| stride2-corpus / inverse | -0.25% / +0.00% |
| stride2-zero / forward | -5.81% / -8.54% |
| stride2-zero / inverse | -0.44% / +0.35% |
| stride2-toggle / forward | -7.16% / -8.92% |
| stride2-toggle / inverse | +0.21% / +0.53% |
| stride2-mixed / forward | -7.15% / -8.89% |
| stride2-mixed / inverse | +0.62% / -0.39% |
| stride2-noise / forward | -7.24% / -9.39% |
| stride2-noise / inverse | -0.07% / +0.11% |
| stride2-short / forward | -5.88% / -8.01% |
| stride2-short / inverse | +0.29% / -0.24% |
| stride3-corpus / forward | -28.80% / -34.62% |
| stride3-corpus / inverse | -0.65% / -1.19% |
| stride3-zero / forward | -11.37% / -14.11% |
| stride3-zero / inverse | +0.49% / -0.71% |
| stride3-toggle / forward | -13.48% / -18.55% |
| stride3-toggle / inverse | -0.24% / +0.19% |
| stride3-mixed / forward | -14.20% / -16.40% |
| stride3-mixed / inverse | +1.19% / +0.47% |
| stride3-noise / forward | -75.70% / -79.65% |
| stride3-noise / inverse | -0.43% / -0.01% |
| stride3-short / forward | -12.55% / -16.06% |
| stride3-short / inverse | -0.46% / -0.49% |
| stride4-corpus / forward | +40.73% / +53.85% |
| stride4-corpus / inverse | +0.49% / +0.58% |
| stride4-zero / forward | +42.59% / +55.16% |
| stride4-zero / inverse | -0.01% / +0.47% |
| stride4-toggle / forward | +40.49% / +53.95% |
| stride4-toggle / inverse | -1.23% / -0.57% |
| stride4-mixed / forward | +41.09% / +54.32% |
| stride4-mixed / inverse | +0.38% / +0.39% |
| stride4-noise / forward | +41.03% / +53.59% |
| stride4-noise / inverse | +0.43% / +0.65% |
| stride4-short / forward | +34.07% / +47.92% |
| stride4-short / inverse | -1.46% / -0.57% |
| voc / forward | -23.50% / -26.96% |
| voc / inverse | -18.49% / -22.06% |
| tiny / forward | -1.38% / -0.62% |
| tiny / inverse | +0.98% / +0.30% |

## Archive results and reference limitations

Four 2,097,155-byte inputs cover mono 8-bit WAV, stereo 8-bit WAV, BMP24 and stereo
16-bit WAV, representing strides 1/2/3/4. Stride 2 is derived from the pinned mono file
by changing its channel header. These generated inputs originate in the previous
codec-performance task 12 corpus, not natural media recordings. Its five original files
are independently hash-checked before reuse. A mixed-media set uses 256 KiB prefixes of
those files (1.25 MiB total), including VOC and an executable control.

Other controls include 768 KiB of mixed Silesia prefixes, a 4 MiB SHA-256 counter stream
that is incompressible in its measured archive, and the 1,023-byte input. Additional
recognized-noise and long-0x80-chain archives reuse immutable kernel inputs for every
stride. All initial samples remain preserved. Modern parity covers multimedia
modes/options, wave boundaries, solid resets and thresholds around 1,024 bytes.

Compression (`a`) must match frozen C after normalizing only the documented variable
UHA06 header fields; size and all other bytes remain exact. Extraction (`x`) uses the
same frozen-C archive and checks the complete output tree outside timing. Preflight
includes each binary's own round trip, candidate cross-extraction and reference
extraction of the frozen-C archive. Direct comparison groups use the preceding validated
candidate to isolate an added stride.

For each of the three integrated stages, newer C passes its own LZ78 round trips but
fails candidate cross-extraction and extraction of the frozen-C archive for all five
LZ78 workloads. These are interoperability limitations, not failed own round trips.
Thirty failed preflight steps and thirty excluded newer-C timing comparisons are
recorded across stages. All measured comparisons pass their own preflight; no invalid
newer-C result is credited as a speedup. Added noise/toggle reference checks all pass.

### stride1-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1 / mz / a | previous-rust | -7.32% / -8.94% |
| stride1 / mz / x | previous-rust | -3.70% / -3.89% |
| stride1 / mz / a | frozen-c | -41.93% / -45.89% |
| stride1 / mz / x | frozen-c | -29.51% / -33.45% |
| stride1 / mz / a | newer-c | -39.58% / -44.74% |
| stride1 / mz / x | newer-c | -28.33% / -32.37% |
| stride1 / m1 / a | previous-rust | -0.39% / -0.92% |
| stride1 / m1 / x | previous-rust | -0.93% / +0.41% |
| stride1 / m1 / a | frozen-c | -10.46% / -10.93% |
| stride1 / m1 / x | frozen-c | -9.00% / -12.12% |
| stride1 / m1 / a | newer-c | -7.46% / -7.34% |
| stride1 / m1 / x | newer-c | -6.01% / -10.72% |
| stride1 / mz-off / a | previous-rust | -0.35% / +0.23% |
| stride1 / mz-off / x | previous-rust | -0.12% / -0.80% |
| stride1 / mz-off / a | frozen-c | -41.24% / -47.60% |
| stride1 / mz-off / x | frozen-c | -25.95% / -29.63% |
| stride1 / mz-off / a | newer-c | -40.54% / -46.84% |
| stride1 / mz-off / x | newer-c | -23.20% / -26.60% |
| stride2 / mz / a | previous-rust | +0.24% / -0.34% |
| stride2 / mz / x | previous-rust | +1.84% / +1.34% |
| stride2 / mz / a | frozen-c | -42.13% / -47.27% |
| stride2 / mz / x | frozen-c | -30.11% / -34.96% |
| stride2 / mz / a | newer-c | -42.15% / -46.31% |
| stride2 / mz / x | newer-c | -29.35% / -33.81% |
| stride2 / m1 / a | previous-rust | -0.11% / -0.47% |
| stride2 / m1 / x | previous-rust | -0.19% / +0.19% |
| stride2 / m1 / a | frozen-c | -10.32% / -10.83% |
| stride2 / m1 / x | frozen-c | -12.58% / -14.02% |
| stride2 / m1 / a | newer-c | -7.99% / -8.05% |
| stride2 / m1 / x | newer-c | -6.45% / -8.69% |
| stride2 / mz-off / a | previous-rust | -1.16% / -1.12% |
| stride2 / mz-off / x | previous-rust | -1.86% / -0.99% |
| stride2 / mz-off / a | frozen-c | -42.38% / -47.89% |
| stride2 / mz-off / x | frozen-c | -25.21% / -29.20% |
| stride2 / mz-off / a | newer-c | -41.02% / -46.29% |
| stride2 / mz-off / x | newer-c | -23.86% / -27.97% |
| stride3 / mz / a | previous-rust | +0.59% / -0.48% |
| stride3 / mz / x | previous-rust | -1.11% / -0.62% |
| stride3 / mz / a | frozen-c | -36.10% / -40.98% |
| stride3 / mz / x | frozen-c | -22.33% / -25.97% |
| stride3 / mz / a | newer-c | -36.10% / -40.38% |
| stride3 / mz / x | newer-c | -21.01% / -24.15% |
| stride3 / m1 / a | previous-rust | +2.76% / +2.39% |
| stride3 / m1 / x | previous-rust | -0.18% / -0.57% |
| stride3 / m1 / a | frozen-c | -9.99% / -10.45% |
| stride3 / m1 / x | frozen-c | -7.72% / -13.79% |
| stride3 / m1 / a | newer-c | -6.14% / -6.64% |
| stride3 / m1 / x | newer-c | -7.44% / -10.24% |
| stride3 / mz-off / a | previous-rust | -1.38% / -0.98% |
| stride3 / mz-off / x | previous-rust | +0.49% / -0.15% |
| stride3 / mz-off / a | frozen-c | -41.63% / -47.36% |
| stride3 / mz-off / x | frozen-c | -23.98% / -27.67% |
| stride3 / mz-off / a | newer-c | -40.73% / -46.48% |
| stride3 / mz-off / x | newer-c | -22.33% / -26.99% |
| stride4 / mz / a | previous-rust | -0.48% / +0.11% |
| stride4 / mz / x | previous-rust | -0.88% / -0.10% |
| stride4 / mz / a | frozen-c | -43.56% / -49.50% |
| stride4 / mz / x | frozen-c | -29.89% / -34.85% |
| stride4 / mz / a | newer-c | -43.83% / -48.60% |
| stride4 / mz / x | newer-c | -29.69% / -34.23% |
| stride4 / m1 / a | previous-rust | +1.29% / +1.59% |
| stride4 / m1 / x | previous-rust | +0.33% / -0.41% |
| stride4 / m1 / a | frozen-c | -10.71% / -10.17% |
| stride4 / m1 / x | frozen-c | -9.95% / -13.67% |
| stride4 / m1 / a | newer-c | -6.86% / -7.39% |
| stride4 / m1 / x | newer-c | -7.43% / -10.45% |
| stride4 / mz-off / a | previous-rust | +0.75% / +0.83% |
| stride4 / mz-off / x | previous-rust | +0.75% / +1.19% |
| stride4 / mz-off / a | frozen-c | -41.83% / -47.50% |
| stride4 / mz-off / x | frozen-c | -24.12% / -28.40% |
| stride4 / mz-off / a | newer-c | -41.57% / -46.53% |
| stride4 / mz-off / x | newer-c | -22.97% / -26.90% |
| mixed-media / mz / a | previous-rust | -2.01% / -2.45% |
| mixed-media / mz / x | previous-rust | -0.76% / -0.97% |
| mixed-media / mz / a | frozen-c | -45.99% / -49.52% |
| mixed-media / mz / x | frozen-c | -9.31% / -10.70% |
| mixed-media / mz / a | newer-c | -44.29% / -48.57% |
| mixed-media / mz / x | newer-c | -8.26% / -9.18% |
| mixed-media / m1 / a | previous-rust | -1.20% / -1.03% |
| mixed-media / m1 / x | previous-rust | -1.05% / -0.76% |
| mixed-media / m1 / a | frozen-c | -12.23% / -12.66% |
| mixed-media / m1 / x | frozen-c | -24.41% / -29.76% |
| mixed-media / m1 / a | newer-c | -8.59% / -8.38% |
| mixed-media / m1 / x | newer-c | -21.69% / -26.59% |
| mixed-media / mx / a | previous-rust | -0.09% / +0.10% |
| mixed-media / mx / x | previous-rust | +0.01% / -0.11% |
| mixed-media / mx / a | frozen-c | -45.24% / -46.16% |
| mixed-media / mx / x | frozen-c | -16.27% / -17.65% |
| mixed-media / mx / a | newer-c | -18.03% / -18.56% |
| mixed-media / mx / x | newer-c | -16.59% / -17.96% |
| normal / m1 / a | previous-rust | +0.56% / +0.69% |
| normal / m1 / x | previous-rust | -0.27% / -0.23% |
| normal / m1 / a | frozen-c | -24.22% / -24.57% |
| normal / m1 / x | frozen-c | -9.15% / -9.85% |
| normal / m1 / a | newer-c | -20.58% / -20.84% |
| normal / m1 / x | newer-c | -7.90% / -8.28% |
| incompressible / mz / a | previous-rust | +0.03% / +0.02% |
| incompressible / mz / x | previous-rust | -0.53% / -0.53% |
| incompressible / mz / a | frozen-c | -28.98% / -29.35% |
| incompressible / mz / x | frozen-c | +4.77% / +4.76% |
| incompressible / mz / a | newer-c | -28.98% / -29.33% |
| incompressible / mz / x | newer-c | +7.14% / +7.02% |
| tiny / mz / a | previous-rust | +0.50% / +1.07% |
| tiny / mz / x | previous-rust | +3.64% / +0.41% |
| tiny / mz / a | frozen-c | -4.56% / -8.99% |
| tiny / mz / x | frozen-c | -0.99% / -1.35% |
| tiny / mz / a | newer-c | +0.14% / +2.75% |
| tiny / mz / x | newer-c | +5.84% / +8.76% |
| stride1 / mw / a | previous-rust | -1.58% / -2.34% |
| stride1 / mw / x | previous-rust | -2.62% / -2.68% |
| stride1 / mw / a | frozen-c | -5.25% / -5.68% |
| stride1 / mw / x | frozen-c | +5.38% / +5.84% |
| stride2 / mw / a | previous-rust | -0.20% / -0.61% |
| stride2 / mw / x | previous-rust | -0.86% / -0.67% |
| stride2 / mw / a | frozen-c | -5.16% / -5.42% |
| stride2 / mw / x | frozen-c | +4.72% / +4.80% |
| stride3 / mw / a | previous-rust | -0.46% / -0.64% |
| stride3 / mw / x | previous-rust | +0.43% / +0.34% |
| stride3 / mw / a | frozen-c | -3.34% / -3.58% |
| stride3 / mw / x | frozen-c | +10.46% / +11.57% |
| stride4 / mw / a | previous-rust | +0.66% / +0.73% |
| stride4 / mw / x | previous-rust | +0.22% / +0.67% |
| stride4 / mw / a | frozen-c | -7.34% / -8.09% |
| stride4 / mw / x | frozen-c | +3.87% / +4.40% |
| mixed-media / mw / a | previous-rust | +0.08% / +0.23% |
| mixed-media / mw / x | previous-rust | -1.10% / -1.49% |
| mixed-media / mw / a | frozen-c | -6.65% / -7.21% |
| mixed-media / mw / x | frozen-c | +6.22% / +6.49% |

### stride12-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1 / mz / a | previous-rust | -8.20% / -8.89% |
| stride1 / mz / x | previous-rust | -2.25% / -3.02% |
| stride1 / mz / a | frozen-c | -39.54% / -44.73% |
| stride1 / mz / x | frozen-c | -28.56% / -32.48% |
| stride1 / mz / a | newer-c | -39.77% / -43.97% |
| stride1 / mz / x | newer-c | -29.03% / -32.38% |
| stride1 / m1 / a | previous-rust | +0.29% / +0.08% |
| stride1 / m1 / x | previous-rust | +0.68% / -0.80% |
| stride1 / m1 / a | frozen-c | -10.16% / -10.35% |
| stride1 / m1 / x | frozen-c | -10.48% / -13.93% |
| stride1 / m1 / a | newer-c | -8.29% / -8.26% |
| stride1 / m1 / x | newer-c | -9.30% / -10.55% |
| stride1 / mz-off / a | previous-rust | +1.61% / +1.79% |
| stride1 / mz-off / x | previous-rust | +0.95% / +1.43% |
| stride1 / mz-off / a | frozen-c | -41.54% / -46.98% |
| stride1 / mz-off / x | frozen-c | -24.24% / -27.91% |
| stride1 / mz-off / a | newer-c | -40.77% / -46.28% |
| stride1 / mz-off / x | newer-c | -22.39% / -27.01% |
| stride2 / mz / a | previous-rust | -2.30% / -2.47% |
| stride2 / mz / x | previous-rust | +0.70% / -0.36% |
| stride2 / mz / a | frozen-c | -42.66% / -47.48% |
| stride2 / mz / x | frozen-c | -29.91% / -34.51% |
| stride2 / mz / a | newer-c | -42.08% / -47.19% |
| stride2 / mz / x | newer-c | -28.95% / -32.92% |
| stride2 / m1 / a | previous-rust | -0.76% / -0.52% |
| stride2 / m1 / x | previous-rust | -0.98% / +0.53% |
| stride2 / m1 / a | frozen-c | -9.98% / -10.65% |
| stride2 / m1 / x | frozen-c | -7.88% / -12.01% |
| stride2 / m1 / a | newer-c | -7.07% / -7.48% |
| stride2 / m1 / x | newer-c | -8.81% / -10.96% |
| stride2 / mz-off / a | previous-rust | +0.60% / +0.39% |
| stride2 / mz-off / x | previous-rust | +0.38% / +2.00% |
| stride2 / mz-off / a | frozen-c | -41.64% / -47.08% |
| stride2 / mz-off / x | frozen-c | -24.47% / -28.19% |
| stride2 / mz-off / a | newer-c | -41.20% / -46.67% |
| stride2 / mz-off / x | newer-c | -21.88% / -26.71% |
| stride3 / mz / a | previous-rust | -0.46% / -0.01% |
| stride3 / mz / x | previous-rust | +0.38% / -0.76% |
| stride3 / mz / a | frozen-c | -36.66% / -40.75% |
| stride3 / mz / x | frozen-c | -22.05% / -25.79% |
| stride3 / mz / a | newer-c | -36.15% / -40.07% |
| stride3 / mz / x | newer-c | -20.84% / -24.18% |
| stride3 / m1 / a | previous-rust | -0.72% / -0.53% |
| stride3 / m1 / x | previous-rust | -0.40% / +0.46% |
| stride3 / m1 / a | frozen-c | -11.18% / -11.02% |
| stride3 / m1 / x | frozen-c | -8.95% / -11.68% |
| stride3 / m1 / a | newer-c | -7.34% / -7.50% |
| stride3 / m1 / x | newer-c | -6.37% / -8.95% |
| stride3 / mz-off / a | previous-rust | +0.66% / +0.52% |
| stride3 / mz-off / x | previous-rust | -0.94% / -0.65% |
| stride3 / mz-off / a | frozen-c | -41.77% / -46.89% |
| stride3 / mz-off / x | frozen-c | -24.06% / -28.39% |
| stride3 / mz-off / a | newer-c | -39.93% / -45.16% |
| stride3 / mz-off / x | newer-c | -23.11% / -26.92% |
| stride4 / mz / a | previous-rust | +2.48% / +1.10% |
| stride4 / mz / x | previous-rust | -0.98% / +0.60% |
| stride4 / mz / a | frozen-c | -42.84% / -48.53% |
| stride4 / mz / x | frozen-c | -30.07% / -34.85% |
| stride4 / mz / a | newer-c | -42.56% / -48.50% |
| stride4 / mz / x | newer-c | -29.57% / -34.34% |
| stride4 / m1 / a | previous-rust | +0.64% / +0.31% |
| stride4 / m1 / x | previous-rust | -0.58% / -0.42% |
| stride4 / m1 / a | frozen-c | -10.40% / -11.23% |
| stride4 / m1 / x | frozen-c | -12.12% / -15.38% |
| stride4 / m1 / a | newer-c | -8.05% / -8.26% |
| stride4 / m1 / x | newer-c | -6.92% / -8.78% |
| stride4 / mz-off / a | previous-rust | -0.35% / -0.13% |
| stride4 / mz-off / x | previous-rust | +0.71% / +0.93% |
| stride4 / mz-off / a | frozen-c | -41.21% / -47.07% |
| stride4 / mz-off / x | frozen-c | -23.45% / -28.04% |
| stride4 / mz-off / a | newer-c | -40.58% / -46.46% |
| stride4 / mz-off / x | newer-c | -24.57% / -26.92% |
| mixed-media / mz / a | previous-rust | -1.36% / -1.67% |
| mixed-media / mz / x | previous-rust | +0.14% / -0.58% |
| mixed-media / mz / a | frozen-c | -46.18% / -50.01% |
| mixed-media / mz / x | frozen-c | -10.49% / -10.94% |
| mixed-media / mz / a | newer-c | -44.55% / -48.28% |
| mixed-media / mz / x | newer-c | -8.27% / -10.50% |
| mixed-media / m1 / a | previous-rust | -0.33% / -0.09% |
| mixed-media / m1 / x | previous-rust | +0.23% / -0.33% |
| mixed-media / m1 / a | frozen-c | -12.19% / -12.86% |
| mixed-media / m1 / x | frozen-c | -24.72% / -29.80% |
| mixed-media / m1 / a | newer-c | -9.45% / -9.61% |
| mixed-media / m1 / x | newer-c | -22.55% / -26.69% |
| mixed-media / mx / a | previous-rust | -0.04% / +0.09% |
| mixed-media / mx / x | previous-rust | -0.27% / -0.01% |
| mixed-media / mx / a | frozen-c | -44.15% / -45.21% |
| mixed-media / mx / x | frozen-c | -15.94% / -17.64% |
| mixed-media / mx / a | newer-c | -18.55% / -19.41% |
| mixed-media / mx / x | newer-c | -16.20% / -17.25% |
| normal / m1 / a | previous-rust | +0.43% / +0.49% |
| normal / m1 / x | previous-rust | +0.18% / +0.09% |
| normal / m1 / a | frozen-c | -24.64% / -24.99% |
| normal / m1 / x | frozen-c | -9.00% / -9.55% |
| normal / m1 / a | newer-c | -19.78% / -20.01% |
| normal / m1 / x | newer-c | -7.32% / -7.82% |
| incompressible / mz / a | previous-rust | -0.43% / -0.66% |
| incompressible / mz / x | previous-rust | +0.62% / +0.61% |
| incompressible / mz / a | frozen-c | -29.83% / -30.16% |
| incompressible / mz / x | frozen-c | +2.94% / +2.95% |
| incompressible / mz / a | newer-c | -29.30% / -29.59% |
| incompressible / mz / x | newer-c | +6.77% / +6.75% |
| tiny / mz / a | previous-rust | +0.27% / -0.66% |
| tiny / mz / x | previous-rust | +1.96% / -0.40% |
| tiny / mz / a | frozen-c | -7.17% / -9.15% |
| tiny / mz / x | frozen-c | -1.59% / -1.33% |
| tiny / mz / a | newer-c | +1.16% / +2.57% |
| tiny / mz / x | newer-c | +5.91% / +8.56% |
| stride1 / mw / a | previous-rust | -2.61% / -2.79% |
| stride1 / mw / x | previous-rust | -0.87% / -1.12% |
| stride1 / mw / a | frozen-c | -4.48% / -4.56% |
| stride1 / mw / x | frozen-c | +5.24% / +5.83% |
| stride2 / mw / a | previous-rust | +0.21% / -0.24% |
| stride2 / mw / x | previous-rust | +0.17% / -0.34% |
| stride2 / mw / a | frozen-c | -6.02% / -6.22% |
| stride2 / mw / x | frozen-c | +5.17% / +5.60% |
| stride3 / mw / a | previous-rust | -0.65% / -0.17% |
| stride3 / mw / x | previous-rust | -0.10% / -0.13% |
| stride3 / mw / a | frozen-c | -2.38% / -2.65% |
| stride3 / mw / x | frozen-c | +9.91% / +10.58% |
| stride4 / mw / a | previous-rust | -0.39% / -0.12% |
| stride4 / mw / x | previous-rust | +0.76% / +1.07% |
| stride4 / mw / a | frozen-c | -4.83% / -5.15% |
| stride4 / mw / x | frozen-c | +4.53% / +5.19% |
| mixed-media / mw / a | previous-rust | -1.50% / -2.14% |
| mixed-media / mw / x | previous-rust | -1.19% / -1.10% |
| mixed-media / mw / a | frozen-c | -7.35% / -6.96% |
| mixed-media / mw / x | frozen-c | +4.25% / +6.04% |

### stride12-compare-stride1-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride2 / mz / a | preceding-rust | -1.41% / -2.29% |
| stride2 / mz / x | preceding-rust | -0.26% / -1.02% |
| stride2 / mw / a | preceding-rust | -0.81% / -1.03% |
| stride2 / mw / x | preceding-rust | +0.25% / +0.40% |
| stride2 / mz-off / a | preceding-rust | -1.07% / -0.39% |
| stride2 / mz-off / x | preceding-rust | -0.00% / -0.72% |
| stride1 / mz / a | preceding-rust | -0.27% / -0.71% |
| stride1 / mz / x | preceding-rust | -0.40% / -1.52% |
| mixed-media / mz / a | preceding-rust | +0.38% / +0.47% |
| mixed-media / mz / x | preceding-rust | -1.94% / -1.55% |
| normal / m1 / a | preceding-rust | -0.22% / -0.27% |
| normal / m1 / x | preceding-rust | +1.36% / +1.00% |

### stride123-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1 / mz / a | previous-rust | -8.67% / -9.87% |
| stride1 / mz / x | previous-rust | -1.79% / -3.24% |
| stride1 / mz / a | frozen-c | -40.01% / -44.99% |
| stride1 / mz / x | frozen-c | -29.51% / -33.50% |
| stride1 / mz / a | newer-c | -39.05% / -43.62% |
| stride1 / mz / x | newer-c | -28.30% / -32.56% |
| stride1 / m1 / a | previous-rust | -0.22% / +0.20% |
| stride1 / m1 / x | previous-rust | +1.23% / +0.13% |
| stride1 / m1 / a | frozen-c | -10.03% / -10.60% |
| stride1 / m1 / x | frozen-c | -9.28% / -13.50% |
| stride1 / m1 / a | newer-c | -6.33% / -6.65% |
| stride1 / m1 / x | newer-c | -8.92% / -11.72% |
| stride1 / mz-off / a | previous-rust | -1.21% / -0.56% |
| stride1 / mz-off / x | previous-rust | +0.80% / +0.57% |
| stride1 / mz-off / a | frozen-c | -39.61% / -46.06% |
| stride1 / mz-off / x | frozen-c | -24.32% / -28.16% |
| stride1 / mz-off / a | newer-c | -40.70% / -45.95% |
| stride1 / mz-off / x | newer-c | -22.56% / -26.53% |
| stride2 / mz / a | previous-rust | -2.06% / -2.22% |
| stride2 / mz / x | previous-rust | +0.16% / -0.42% |
| stride2 / mz / a | frozen-c | -43.50% / -47.68% |
| stride2 / mz / x | frozen-c | -30.03% / -33.75% |
| stride2 / mz / a | newer-c | -41.19% / -46.32% |
| stride2 / mz / x | newer-c | -30.25% / -33.83% |
| stride2 / m1 / a | previous-rust | -0.04% / -0.19% |
| stride2 / m1 / x | previous-rust | +0.15% / +0.44% |
| stride2 / m1 / a | frozen-c | -10.68% / -10.98% |
| stride2 / m1 / x | frozen-c | -9.89% / -14.48% |
| stride2 / m1 / a | newer-c | -7.43% / -7.85% |
| stride2 / m1 / x | newer-c | -8.43% / -10.55% |
| stride2 / mz-off / a | previous-rust | -0.88% / +0.80% |
| stride2 / mz-off / x | previous-rust | -0.28% / -0.19% |
| stride2 / mz-off / a | frozen-c | -41.43% / -46.94% |
| stride2 / mz-off / x | frozen-c | -24.30% / -28.35% |
| stride2 / mz-off / a | newer-c | -40.09% / -46.22% |
| stride2 / mz-off / x | newer-c | -22.60% / -26.45% |
| stride3 / mz / a | previous-rust | -9.85% / -11.17% |
| stride3 / mz / x | previous-rust | +0.63% / +1.08% |
| stride3 / mz / a | frozen-c | -42.95% / -48.06% |
| stride3 / mz / x | frozen-c | -21.84% / -25.08% |
| stride3 / mz / a | newer-c | -42.51% / -46.95% |
| stride3 / mz / x | newer-c | -20.78% / -23.23% |
| stride3 / m1 / a | previous-rust | +0.18% / +0.29% |
| stride3 / m1 / x | previous-rust | -0.56% / -0.30% |
| stride3 / m1 / a | frozen-c | -10.53% / -11.04% |
| stride3 / m1 / x | frozen-c | -10.50% / -14.92% |
| stride3 / m1 / a | newer-c | -7.79% / -7.92% |
| stride3 / m1 / x | newer-c | -9.96% / -10.97% |
| stride3 / mz-off / a | previous-rust | -0.33% / -1.54% |
| stride3 / mz-off / x | previous-rust | -7.74% / -6.00% |
| stride3 / mz-off / a | frozen-c | -40.81% / -46.72% |
| stride3 / mz-off / x | frozen-c | -23.73% / -28.60% |
| stride3 / mz-off / a | newer-c | -40.34% / -45.94% |
| stride3 / mz-off / x | newer-c | -23.55% / -26.93% |
| stride4 / mz / a | previous-rust | -1.80% / -2.00% |
| stride4 / mz / x | previous-rust | -1.63% / -0.57% |
| stride4 / mz / a | frozen-c | -43.78% / -49.23% |
| stride4 / mz / x | frozen-c | -29.85% / -34.06% |
| stride4 / mz / a | newer-c | -43.29% / -48.41% |
| stride4 / mz / x | newer-c | -30.43% / -34.49% |
| stride4 / m1 / a | previous-rust | -1.07% / -1.10% |
| stride4 / m1 / x | previous-rust | +0.23% / +1.85% |
| stride4 / m1 / a | frozen-c | -10.36% / -10.87% |
| stride4 / m1 / x | frozen-c | -9.53% / -13.29% |
| stride4 / m1 / a | newer-c | -7.38% / -7.73% |
| stride4 / m1 / x | newer-c | -7.49% / -9.56% |
| stride4 / mz-off / a | previous-rust | +0.89% / +1.04% |
| stride4 / mz-off / x | previous-rust | -1.47% / -2.20% |
| stride4 / mz-off / a | frozen-c | -41.11% / -47.49% |
| stride4 / mz-off / x | frozen-c | -23.69% / -28.47% |
| stride4 / mz-off / a | newer-c | -39.75% / -45.41% |
| stride4 / mz-off / x | newer-c | -23.28% / -27.78% |
| mixed-media / mz / a | previous-rust | -4.86% / -5.50% |
| mixed-media / mz / x | previous-rust | -0.33% / -0.68% |
| mixed-media / mz / a | frozen-c | -46.76% / -50.74% |
| mixed-media / mz / x | frozen-c | -8.92% / -10.24% |
| mixed-media / mz / a | newer-c | -45.50% / -49.29% |
| mixed-media / mz / x | newer-c | -8.52% / -9.05% |
| mixed-media / m1 / a | previous-rust | -0.44% / -0.34% |
| mixed-media / m1 / x | previous-rust | -1.37% / -1.55% |
| mixed-media / m1 / a | frozen-c | -12.21% / -12.69% |
| mixed-media / m1 / x | frozen-c | -23.27% / -29.43% |
| mixed-media / m1 / a | newer-c | -9.46% / -9.66% |
| mixed-media / m1 / x | newer-c | -21.87% / -27.44% |
| mixed-media / mx / a | previous-rust | +0.43% / +0.26% |
| mixed-media / mx / x | previous-rust | +0.09% / +0.14% |
| mixed-media / mx / a | frozen-c | -44.51% / -45.61% |
| mixed-media / mx / x | frozen-c | -16.91% / -18.22% |
| mixed-media / mx / a | newer-c | -18.10% / -18.56% |
| mixed-media / mx / x | newer-c | -16.63% / -17.86% |
| normal / m1 / a | previous-rust | -0.24% / -0.29% |
| normal / m1 / x | previous-rust | +0.27% / +0.11% |
| normal / m1 / a | frozen-c | -24.57% / -24.83% |
| normal / m1 / x | frozen-c | -9.17% / -9.94% |
| normal / m1 / a | newer-c | -20.05% / -20.30% |
| normal / m1 / x | newer-c | -6.71% / -7.19% |
| incompressible / mz / a | previous-rust | +0.53% / +0.57% |
| incompressible / mz / x | previous-rust | -0.25% / -0.26% |
| incompressible / mz / a | frozen-c | -30.01% / -30.35% |
| incompressible / mz / x | frozen-c | +4.15% / +4.15% |
| incompressible / mz / a | newer-c | -29.08% / -29.42% |
| incompressible / mz / x | newer-c | +6.66% / +6.75% |
| tiny / mz / a | previous-rust | -2.80% / -1.29% |
| tiny / mz / x | previous-rust | -0.89% / -0.61% |
| tiny / mz / a | frozen-c | -4.40% / -7.69% |
| tiny / mz / x | frozen-c | +0.68% / +0.94% |
| tiny / mz / a | newer-c | +1.48% / +2.11% |
| tiny / mz / x | newer-c | +6.45% / +8.78% |
| stride1 / mw / a | previous-rust | -1.29% / -1.23% |
| stride1 / mw / x | previous-rust | -2.11% / -1.86% |
| stride1 / mw / a | frozen-c | -4.41% / -4.68% |
| stride1 / mw / x | frozen-c | +4.76% / +4.96% |
| stride2 / mw / a | previous-rust | -1.30% / -1.79% |
| stride2 / mw / x | previous-rust | -0.90% / -0.36% |
| stride2 / mw / a | frozen-c | -4.93% / -5.63% |
| stride2 / mw / x | frozen-c | +4.23% / +5.83% |
| stride3 / mw / a | previous-rust | -3.20% / -3.84% |
| stride3 / mw / x | previous-rust | +0.33% / +0.26% |
| stride3 / mw / a | frozen-c | -4.66% / -5.47% |
| stride3 / mw / x | frozen-c | +9.99% / +10.94% |
| stride4 / mw / a | previous-rust | -1.03% / -0.81% |
| stride4 / mw / x | previous-rust | -1.78% / +0.03% |
| stride4 / mw / a | frozen-c | -6.86% / -7.17% |
| stride4 / mw / x | frozen-c | -0.07% / +4.25% |
| mixed-media / mw / a | previous-rust | -0.77% / -1.33% |
| mixed-media / mw / x | previous-rust | +4.68% / -0.16% |
| mixed-media / mw / a | frozen-c | -7.98% / -8.58% |
| mixed-media / mw / x | frozen-c | +2.17% / +3.40% |

### stride123-compare-stride12-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride3 / mz / a | preceding-rust | -8.62% / -10.49% |
| stride3 / mz / x | preceding-rust | +1.07% / -0.61% |
| stride3 / mw / a | preceding-rust | -6.15% / -3.76% |
| stride3 / mw / x | preceding-rust | +4.22% / -0.17% |
| stride3 / mz-off / a | preceding-rust | -0.13% / -0.26% |
| stride3 / mz-off / x | preceding-rust | +1.39% / +0.75% |
| stride2 / mz / a | preceding-rust | +0.26% / -0.19% |
| stride2 / mz / x | preceding-rust | -3.11% / -1.66% |
| mixed-media / mz / a | preceding-rust | -2.93% / -3.52% |
| mixed-media / mz / x | preceding-rust | +4.97% / +5.61% |
| normal / m1 / a | preceding-rust | -0.45% / -0.52% |
| normal / m1 / x | preceding-rust | +0.13% / +0.50% |

### stride123-patterns-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1-noise / mz / a | previous-rust | -1.11% / -1.00% |
| stride1-noise / mz / x | previous-rust | -0.78% / -0.88% |
| stride1-noise / mz / a | frozen-c | -40.54% / -41.10% |
| stride1-noise / mz / x | frozen-c | -1.01% / -1.23% |
| stride1-noise / mz / a | newer-c | -40.22% / -40.84% |
| stride1-noise / mz / x | newer-c | +0.25% / +0.34% |
| stride1-toggle / mz / a | previous-rust | -9.61% / -11.46% |
| stride1-toggle / mz / x | previous-rust | -4.04% / -4.10% |
| stride1-toggle / mz / a | frozen-c | -36.66% / -41.36% |
| stride1-toggle / mz / x | frozen-c | -37.14% / -42.52% |
| stride1-toggle / mz / a | newer-c | -35.96% / -40.69% |
| stride1-toggle / mz / x | newer-c | -33.84% / -39.37% |
| stride2-noise / mz / a | previous-rust | +0.83% / +0.82% |
| stride2-noise / mz / x | previous-rust | -0.94% / -0.70% |
| stride2-noise / mz / a | frozen-c | -40.67% / -41.24% |
| stride2-noise / mz / x | frozen-c | -0.83% / -0.72% |
| stride2-noise / mz / a | newer-c | -40.57% / -41.23% |
| stride2-noise / mz / x | newer-c | +1.74% / +1.75% |
| stride2-toggle / mz / a | previous-rust | -4.39% / -3.42% |
| stride2-toggle / mz / x | previous-rust | +0.25% / +0.19% |
| stride2-toggle / mz / a | frozen-c | -40.24% / -45.19% |
| stride2-toggle / mz / x | frozen-c | -33.97% / -39.27% |
| stride2-toggle / mz / a | newer-c | -39.25% / -44.01% |
| stride2-toggle / mz / x | newer-c | -33.00% / -38.41% |
| stride3-noise / mz / a | previous-rust | -8.49% / -8.84% |
| stride3-noise / mz / x | previous-rust | -0.54% / -0.44% |
| stride3-noise / mz / a | frozen-c | -41.71% / -42.24% |
| stride3-noise / mz / x | frozen-c | +3.15% / +3.29% |
| stride3-noise / mz / a | newer-c | -41.20% / -41.85% |
| stride3-noise / mz / x | newer-c | +5.07% / +5.14% |
| stride3-toggle / mz / a | previous-rust | -7.93% / -9.51% |
| stride3-toggle / mz / x | previous-rust | -0.88% / +0.14% |
| stride3-toggle / mz / a | frozen-c | -38.96% / -44.37% |
| stride3-toggle / mz / x | frozen-c | -29.01% / -33.33% |
| stride3-toggle / mz / a | newer-c | -38.79% / -43.72% |
| stride3-toggle / mz / x | newer-c | -27.51% / -31.03% |
| stride4-noise / mz / a | previous-rust | +0.06% / +0.23% |
| stride4-noise / mz / x | previous-rust | +0.25% / +0.21% |
| stride4-noise / mz / a | frozen-c | -42.05% / -42.56% |
| stride4-noise / mz / x | frozen-c | +0.48% / +0.47% |
| stride4-noise / mz / a | newer-c | -40.76% / -41.27% |
| stride4-noise / mz / x | newer-c | +2.59% / +2.53% |
| stride4-toggle / mz / a | previous-rust | -0.99% / -0.46% |
| stride4-toggle / mz / x | previous-rust | -0.28% / -0.21% |
| stride4-toggle / mz / a | frozen-c | -41.03% / -47.03% |
| stride4-toggle / mz / x | frozen-c | -34.67% / -40.09% |
| stride4-toggle / mz / a | newer-c | -40.73% / -45.83% |
| stride4-toggle / mz / x | newer-c | -34.23% / -39.76% |

### stride123-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| stride1 / mz / a | previous-rust | -8.71% / -9.64% |
| stride1 / mz / x | previous-rust | -3.48% / -4.15% |
| stride1 / mw / a | previous-rust | -2.02% / -1.86% |
| stride1 / mw / x | previous-rust | -1.10% / -1.00% |
| stride2 / mz / a | previous-rust | -2.89% / -1.79% |
| stride2 / mz / x | previous-rust | +0.15% / -0.37% |
| stride2 / mw / a | previous-rust | -0.25% / -0.42% |
| stride2 / mw / x | previous-rust | +0.47% / +0.75% |
| stride3 / mz / a | previous-rust | -9.37% / -11.28% |
| stride3 / mz / x | previous-rust | +1.20% / +0.60% |
| stride3 / mw / a | previous-rust | -3.32% / -3.38% |
| stride3 / mw / x | previous-rust | -0.32% / -0.21% |
| stride4 / mz / a | previous-rust | -1.73% / +0.11% |
| stride4 / mz / x | previous-rust | +0.37% / +0.31% |
| mixed-media / mz / a | previous-rust | -5.03% / -4.79% |
| mixed-media / mz / x | previous-rust | -1.69% / -1.29% |
| stride3 / m1 / a | previous-rust | +0.06% / -0.43% |
| stride3 / m1 / x | previous-rust | +1.82% / +1.13% |
| stride1 / mz-off / a | previous-rust | -0.71% / -0.76% |
| stride1 / mz-off / x | previous-rust | +0.28% / -0.21% |
| stride2 / mz-off / a | previous-rust | +0.69% / +0.21% |
| stride2 / mz-off / x | previous-rust | +0.61% / +0.06% |
| normal / m1 / a | previous-rust | -0.31% / -0.26% |
| normal / m1 / x | previous-rust | +0.09% / +0.30% |

### Absolute time, memory and size

Final-candidate primary comparisons against previous Rust; the structured evidence
preserves these metrics for every comparison.

| Input / mode / operation | Prior CPU (s) | Candidate CPU (s) | Prior / candidate RSS (MiB) | Archive bytes |
| --- | --- | --- | --- | --- |
| stride1 / mz / a | 0.008160 | 0.007354 | 14.12 / 14.09 | 9,280 |
| stride1 / mz / x | 0.008207 | 0.007941 | 12.05 / 12.03 | 9,280 |
| stride1 / m1 / a | 0.019234 | 0.019273 | 48.33 / 48.31 | 8,344 |
| stride1 / m1 / x | 0.004373 | 0.004379 | 12.16 / 12.14 | 8,344 |
| stride1 / mz-off / a | 0.006013 | 0.005980 | 14.11 / 14.08 | 9,303 |
| stride1 / mz-off / x | 0.006953 | 0.006993 | 12.03 / 12.02 | 9,303 |
| stride2 / mz / a | 0.007150 | 0.006992 | 14.12 / 14.09 | 9,311 |
| stride2 / mz / x | 0.007797 | 0.007764 | 12.05 / 12.03 | 9,311 |
| stride2 / m1 / a | 0.019239 | 0.019203 | 48.33 / 48.31 | 8,347 |
| stride2 / m1 / x | 0.004331 | 0.004351 | 12.16 / 12.14 | 8,347 |
| stride2 / mz-off / a | 0.005917 | 0.005964 | 14.11 / 14.08 | 9,304 |
| stride2 / mz-off / x | 0.006951 | 0.006938 | 12.03 / 12.02 | 9,304 |
| stride3 / mz / a | 0.007787 | 0.006918 | 14.12 / 14.09 | 9,287 |
| stride3 / mz / x | 0.008746 | 0.008841 | 12.05 / 12.03 | 9,287 |
| stride3 / m1 / a | 0.019217 | 0.019273 | 48.33 / 48.31 | 8,331 |
| stride3 / m1 / x | 0.004396 | 0.004383 | 12.16 / 12.14 | 8,331 |
| stride3 / mz-off / a | 0.006058 | 0.005966 | 14.11 / 14.08 | 9,290 |
| stride3 / mz-off / x | 0.007907 | 0.007432 | 12.03 / 12.02 | 9,290 |
| stride4 / mz / a | 0.007007 | 0.006867 | 14.12 / 14.09 | 9,305 |
| stride4 / mz / x | 0.007699 | 0.007655 | 12.05 / 12.03 | 9,305 |
| stride4 / m1 / a | 0.019500 | 0.019286 | 48.33 / 48.31 | 8,347 |
| stride4 / m1 / x | 0.004334 | 0.004415 | 12.16 / 12.14 | 8,347 |
| stride4 / mz-off / a | 0.006052 | 0.006115 | 14.11 / 14.08 | 9,305 |
| stride4 / mz-off / x | 0.007264 | 0.007104 | 12.03 / 12.02 | 9,305 |
| mixed-media / mz / a | 0.010077 | 0.009524 | 10.77 / 10.73 | 52,752 |
| mixed-media / mz / x | 0.013672 | 0.013579 | 8.83 / 8.81 | 52,752 |
| mixed-media / m1 / a | 0.024813 | 0.024730 | 27.69 / 27.66 | 21,108 |
| mixed-media / m1 / x | 0.005619 | 0.005532 | 7.39 / 7.38 | 21,108 |
| mixed-media / mx / a | 0.049224 | 0.049350 | 31.11 / 31.08 | 20,788 |
| mixed-media / mx / x | 0.028755 | 0.028796 | 27.81 / 27.83 | 20,788 |
| normal / m1 / a | 0.080758 | 0.080520 | 18.64 / 18.64 | 248,362 |
| normal / m1 / x | 0.027641 | 0.027672 | 6.38 / 6.38 | 248,362 |
| incompressible / mz / a | 0.137939 | 0.138723 | 24.83 / 24.80 | 4,362,343 |
| incompressible / mz / x | 0.263299 | 0.262617 | 18.20 / 18.19 | 4,362,343 |
| tiny / mz / a | 0.002602 | 0.002568 | 6.03 / 6.00 | 1,201 |
| tiny / mz / x | 0.002704 | 0.002687 | 6.00 / 5.98 | 1,201 |
| stride1 / mw / a | 0.028809 | 0.028454 | 12.34 / 12.31 | 2,235,634 |
| stride1 / mw / x | 0.019453 | 0.019092 | 10.19 / 10.17 | 2,235,634 |
| stride2 / mw / a | 0.028159 | 0.027655 | 12.34 / 12.31 | 2,236,282 |
| stride2 / mw / x | 0.019131 | 0.019062 | 10.19 / 10.17 | 2,236,282 |
| stride3 / mw / a | 0.029479 | 0.028348 | 12.34 / 12.31 | 2,239,300 |
| stride3 / mw / x | 0.020126 | 0.020179 | 10.19 / 10.17 | 2,239,300 |
| stride4 / mw / a | 0.027935 | 0.027707 | 12.34 / 12.31 | 2,234,760 |
| stride4 / mw / x | 0.019190 | 0.019196 | 10.19 / 10.17 | 2,234,760 |
| mixed-media / mw / a | 0.019298 | 0.019041 | 8.80 / 8.75 | 1,392,948 |
| mixed-media / mw / x | 0.013871 | 0.013849 | 7.38 / 7.36 | 1,392,948 |

## Validation and review

One new integration test first passes against the unchanged baseline in debug and
release. It exhaustively checks all 512 single-step direction transitions, then compares
12,288 complete outputs with an independent scalar per-channel oracle. The oracle
follows the original output-and-toggle rule and does not use the new prefix formula. Six
header configurations cover BMP, VOC, mono/stereo 8-bit WAV and mono/stereo 16-bit WAV.
Cases vary sixteen allocation alignments, all sixteen tails, base lengths 1,024/4,096,
long zero/0x80 chains and sign resets. Padding guards, full headers and returned flags
are checked.

The all-stride standalone candidate passes the same new oracle in debug and optimized
builds before timing. Existing independent filter-2/3/4/5 expected bytes, the original
multimedia channel oracle and all earlier transform tests remain unchanged. Each
integrated stage passes 78 core tests and eight transform tests in debug/release,
formatting, workspace/all-target/all-feature Clippy, all 102 selected affected modern
parity cases and all 219 original legacy archives (48 UHA02, 68 UHA03, 103 UHA04).

Final release workspace validation passes 268 tests, with two intentionally ignored
child-process fixtures. The focused completion gate passes 86 tests. Full 731-case
modern parity and full debug workspace remain deferred to campaign acceptance. Valid
original UHA03 method-78/79 fixture acquisition remains deferred.

The final binary must match the measured stride123 executable exactly. Validation runs
after saving the implementation and full pre-validation checkpoints; source-bound
completion logs retain the complete focused test output, including the core tests
omitted by the task-done wrapper tail. Formatting and all-target/all-feature Clippy are
required before publication. Task 21 is committed separately; the user authorized
pushing positive results, which also publishes the task-20 rejection record in its
ancestor commit.

All 239 Rust/Cargo files are audited; 237 remain unchanged. Removing only the new
guarded forward dispatch arms and helpers reproduces the baseline multimedia source. The
author checked prefix composition, incoming state, stride-three rotation, bounded
block/tail accesses and unchanged inverse behavior. No unresolved correctness or scope
issue was found. No independent or delegated review was performed.

The audit verifies 12,980 artifact identities, source-bound logs, input/binary hashes,
complete outputs, all samples and medians, reference limitations and final executable
identity. Initial, implementation and pre-validation snapshots plus resumable
per-case/per-pair records remain under `build/legacy-neon-21/`. Prior task artifacts are
preserved; `RESUME.md` records the final checkpoint. Actions remain disabled.

## Reproduction

The [structured evidence](legacy-neon-21.json) embeds scripts, source variants,
assembly, raw observations and identities. `common.py` supplies the pinned offline Cargo
environment. `prepare.py`, `profile-run.py` and `profile-extra.py` reproduce the initial
profiles and the additional LZ78 coverage. `kernel-prepare.py` verifies the independent
oracle and builds the screening probes; `kernel-run.py` records them. Restore
implementation snapshots with fresh source mtimes, then run `validate-stage.py STAGE`
and `benchmark.py STAGE LABEL`. `prepare-patterns.py` supplies the added adverse inputs.
Preserve prior attempts and samples; reuse requires matching source/binary/log hashes.

Task 21 ends here. Task 22 has not started.
