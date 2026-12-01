# Task 26 — Fax bit transposition

Date: 2026-12-01. Native Apple M3 Max ARM64; ordinary Rust 1.98.1/LLVM 22.1.8 release
builds with thin LTO and one codegen unit. No native flags, PGO, dependencies, unsafe
code, architecture dispatch or public API changes.

Retain the sixteen-tile batched transpose. Its final-source kernels use 74.17–74.38%
less CPU on valid-sized inputs. Complete original fax archives confirm smaller
end-to-end gains: LZP extraction uses 2.78–5.15% less CPU and LZ78 1.88–3.25% less
across initial and repeat runs. PPM improvements remain small or inconclusive. The
unchanged UHA03 zero-filled control costs 0.95–1.49% more CPU; that tradeoff is retained
explicitly. The accepted code is portable scalar machine code on this host, not a new
NEON gain.

This is limited to legacy 1728-by-2376 monochrome fax restoration. It is not evidence of
general codec acceleration. [Structured evidence](legacy-neon-26.json) preserves
executable/source identities, all samples, output trees, input provenance, disassembly,
scripts and checkpoints.

## Mechanism and independent validation

The exact 513216-byte guard, zeroed output allocation, allocation error and final copy
remain unchanged. An input byte contains eight vertical pixels, most significant bit
first. The word candidate transposes an 8×8 tile using three masked u64 exchanges at
distances 7, 14 and 28, then stores its eight row bytes. A separate candidate batches
sixteen words and writes contiguous pieces of each output row, with an eight-tile tail.
Explicit big-endian conversion preserves bit order on other architectures.

The original loop already uses NEON gather/mask instructions. The word candidate also
vectorizes; its complete production function contains NEON shifts, XORs and masks. The
explicitly batched candidate remains scalar in both the probe and production executable.
The source name does not determine whether the generated machine code is scalar. These
comparisons evaluate the complete transpose rewrites; they do not isolate a SIMD-only
speedup.

Two new tests ran on the unchanged baseline before integration. Sixty-four one-hot tile
images exercise every one of the 4,105,728 bit positions; eight sparse image-edge
patterns distinguish spatial boundaries. Five complete inputs, including a pinned C
fixture, match a separate coordinate-scatter oracle. Canary bytes surround an
exact-sized slice, and eight wrong sizes remain unchanged. The same tests run on every
integrated variant. Six original UHA03/UHA04 archives additionally preserve every
extracted file and path, including the companion 513215-byte image that must bypass fax
restoration.

Profiles cover six active fax originals and five unchanged controls. Restoration
executes once per active archive and takes about 0.4–0.8 ms in these diagnostic runs.
Separate captures recover the same pre-restoration buffer from all six originals, whose
restored image has SHA-256
`b8550591e2ea4345217d2885a8bf87b95e4b5fde83f87a0618842f8fdf32fd87`. Capture I/O is
excluded from the profile spans. These profiles locate the work; the uninstrumented
archive measurements decide retention.

## Kernel results

Standalone probes include the actual restoration source with a minimal error type and
matching allocation body; production assembly is inspected separately. Each process runs
512 restorations with input reset and the unchanged allocation/copy. Startup and exact
output checks are included. Nine inputs cover the pinned fixture, captured original
image, noise, zeros, ones, checkerboard, spatial ramp and two wrong sizes. One warmup is
excluded; each row uses eight alternating pairs. Negative changes mean less time.

| Source series | Input | Candidate | CPU change | Elapsed change |
| --- | --- | --- | ---: | ---: |
| initial | frozen | words | -71.87% | -71.30% |
| initial | frozen | batched | -74.01% | -73.42% |
| initial | real | words | -71.86% | -71.37% |
| initial | real | batched | -74.20% | -73.74% |
| initial | noise | words | -72.02% | -71.53% |
| initial | noise | batched | -74.27% | -73.81% |
| initial | zeros | words | -71.74% | -71.27% |
| initial | zeros | batched | -74.09% | -73.61% |
| initial | ones | words | -71.96% | -71.46% |
| initial | ones | batched | -74.15% | -73.56% |
| initial | checker | words | -71.95% | -71.46% |
| initial | checker | batched | -74.08% | -73.63% |
| initial | rows | words | -72.12% | -71.71% |
| initial | rows | batched | -74.17% | -73.77% |
| initial | short | words | +0.18% | +1.16% |
| initial | short | batched | -0.75% | -0.41% |
| initial | long | words | +1.13% | +0.33% |
| initial | long | batched | -0.39% | -1.74% |
| final | frozen | words-v2 | -71.98% | -71.57% |
| final | frozen | batched-v2 | -74.29% | -73.84% |
| final | real | words-v2 | -72.08% | -71.55% |
| final | real | batched-v2 | -74.38% | -73.92% |
| final | noise | words-v2 | -71.99% | -71.48% |
| final | noise | batched-v2 | -74.34% | -73.89% |
| final | zeros | words-v2 | -71.59% | -71.14% |
| final | zeros | batched-v2 | -74.17% | -73.69% |
| final | ones | words-v2 | -71.84% | -71.38% |
| final | ones | batched-v2 | -74.30% | -73.85% |
| final | checker | words-v2 | -71.75% | -71.23% |
| final | checker | batched-v2 | -74.33% | -73.86% |
| final | rows | words-v2 | -71.76% | -71.26% |
| final | rows | batched-v2 | -74.33% | -73.86% |
| final | short | words-v2 | -0.20% | -1.42% |
| final | short | batched-v2 | +0.51% | +0.62% |
| final | long | words-v2 | +0.00% | +0.82% |
| final | long | batched-v2 | -0.60% | +0.34% |

Initial candidates used constant `chunks_exact` calls. They passed the focused tests, but Clippy required `as_chunks`; no initial archive timing was started. The revised sources use fixed array chunks and were rebuilt and remeasured under distinct `*-v2` identities. Initial sources, binaries and all 18 initial kernel comparisons remain intact. The final-source series has another 18 comparisons.

## Complete archive extraction

Twenty originals include all six active fax archives plus tiny, noisy, repeated, text,
image, small-dictionary and UHA02 executable controls. Every successful extraction
verifies the full relative-path/hash tree. Each comparison uses one excluded warmup and
eight alternating pairs without concurrent builds, tests or profiling. CPU, elapsed,
throughput, peak RSS, archive size and extracted byte counts are retained per run in
JSON. The fax archives each extract 1,026,431 bytes across two members.

### words-v2 versus preceding accepted Rust

| Original | CPU first | CPU repeat | Elapsed first | Elapsed repeat |
| --- | ---: | ---: | ---: | ---: |
| UHA03 filt_fax_mw.uha | -6.40% | -4.23% | -5.16% | -3.76% |
| UHA03 filt_fax_mx.uha | -0.35% | -0.80% | -0.44% | -0.66% |
| UHA03 filt_fax_mz.uha | -3.12% | -1.84% | -2.50% | -0.51% |
| UHA03 single_text_mx.uha | +0.99% | -0.86% | +0.44% | -0.74% |
| UHA03 ppm_md1.uha | -0.04% | -0.35% | +0.03% | -0.29% |
| UHA04 filt_fax_mw.uha | -4.10% | -4.55% | -2.90% | -2.34% |
| UHA04 filt_fax_mx.uha | -0.99% | -0.89% | -1.10% | -1.05% |
| UHA04 filt_fax_mz.uha | -4.32% | -2.21% | -3.82% | -0.85% |
| UHA04 single_text_mx.uha | -0.25% | +0.13% | -0.56% | -0.12% |
| UHA04 full_mx_mmoff.uha | +0.02% | +0.28% | +0.04% | +0.30% |
| UHA02 R02TEXT1.UHA | +0.37% | -1.12% | +0.96% | -1.48% |
| UHA03 single_one_mx.uha | -0.35% | -0.95% | +2.43% | -2.23% |
| UHA03 single_random_mx.uha | -0.14% | +0.21% | -0.23% | +0.27% |
| UHA03 single_zeros_mx.uha | +2.78% | +1.48% | +3.41% | +1.42% |
| UHA03 alz_mm_pic24_bmp.uha | -0.06% | -0.82% | +0.75% | +0.72% |
| UHA04 single_one_mx.uha | +0.83% | -1.52% | +0.57% | +0.96% |
| UHA04 single_random_mx.uha | -0.56% | +0.09% | -0.05% | -0.41% |
| UHA04 single_zeros_mx.uha | +0.74% | +1.11% | -0.02% | +2.41% |
| UHA04 alz_mm_pic24_bmp.uha | -0.35% | -0.12% | -0.80% | -0.26% |
| UHA02 R02EXE1.UHA | +0.26% | +0.10% | -0.07% | -0.02% |

### batched-v2 versus preceding accepted Rust

| Original | CPU first | CPU repeat | Elapsed first | Elapsed repeat |
| --- | ---: | ---: | ---: | ---: |
| UHA03 filt_fax_mw.uha | -4.87% | -4.50% | -3.01% | -4.39% |
| UHA03 filt_fax_mx.uha | -0.51% | -0.00% | -0.79% | +0.01% |
| UHA03 filt_fax_mz.uha | -2.36% | -1.88% | -1.39% | -1.06% |
| UHA03 single_text_mx.uha | +0.41% | +0.55% | +0.53% | +1.03% |
| UHA03 ppm_md1.uha | -0.06% | -0.01% | -0.06% | +0.01% |
| UHA04 filt_fax_mw.uha | -2.78% | -5.15% | -2.72% | -3.35% |
| UHA04 filt_fax_mx.uha | -0.81% | -1.39% | -1.09% | -1.15% |
| UHA04 filt_fax_mz.uha | -3.25% | -3.21% | -2.55% | -3.10% |
| UHA04 single_text_mx.uha | -0.71% | -0.22% | -0.80% | +0.14% |
| UHA04 full_mx_mmoff.uha | -0.04% | +0.08% | -0.27% | +0.09% |
| UHA02 R02TEXT1.UHA | +0.34% | -1.68% | +0.18% | -1.47% |
| UHA03 single_one_mx.uha | +0.58% | -1.51% | +3.26% | -0.26% |
| UHA03 single_random_mx.uha | -0.15% | +0.44% | +0.34% | +0.57% |
| UHA03 single_zeros_mx.uha | +1.49% | +0.95% | +1.98% | +1.94% |
| UHA03 alz_mm_pic24_bmp.uha | -1.17% | -0.14% | -0.48% | +0.26% |
| UHA04 single_one_mx.uha | +0.44% | +0.67% | +0.07% | +0.32% |
| UHA04 single_random_mx.uha | -0.26% | -1.35% | -0.71% | -0.37% |
| UHA04 single_zeros_mx.uha | +1.07% | +0.25% | -0.82% | -0.47% |
| UHA04 alz_mm_pic24_bmp.uha | +1.14% | -0.43% | +1.01% | -1.46% |
| UHA02 R02EXE1.UHA | +0.06% | -0.50% | +0.20% | -0.80% |

### Direct candidate comparison

These percentages compare the batched candidate to the word candidate. Positive values
mean batching costs more time.

| Original | CPU change | Elapsed change |
| --- | ---: | ---: |
| UHA03 filt_fax_mw.uha | +0.01% | -0.80% |
| UHA03 filt_fax_mx.uha | -0.47% | -0.53% |
| UHA03 filt_fax_mz.uha | +2.91% | +4.01% |
| UHA03 single_text_mx.uha | +0.19% | +0.48% |
| UHA03 ppm_md1.uha | -0.83% | -0.60% |
| UHA04 filt_fax_mw.uha | -0.42% | +0.48% |
| UHA04 filt_fax_mx.uha | +0.16% | -0.12% |
| UHA04 filt_fax_mz.uha | +1.01% | +0.58% |
| UHA04 single_text_mx.uha | -0.40% | -0.25% |
| UHA04 full_mx_mmoff.uha | +0.26% | +0.27% |
| UHA02 R02TEXT1.UHA | -0.78% | -0.68% |
| UHA03 single_one_mx.uha | -0.32% | +1.57% |
| UHA03 single_random_mx.uha | +0.22% | +0.29% |
| UHA03 single_zeros_mx.uha | -1.02% | -1.16% |
| UHA03 alz_mm_pic24_bmp.uha | -2.93% | -1.69% |
| UHA04 single_one_mx.uha | -0.62% | -1.18% |
| UHA04 single_random_mx.uha | +0.99% | +0.61% |
| UHA04 single_zeros_mx.uha | -0.63% | -1.82% |
| UHA04 alz_mm_pic24_bmp.uha | -0.30% | -0.68% |
| UHA02 R02EXE1.UHA | +0.42% | +0.72% |

Both source variants reduce the fax work and preserve all results. The retained batched variant repeats its LZP/LZ78 archive improvements and has smaller observed zero-filled-control costs than the unbatched word candidate (which costs 1.48–2.78% more CPU on the UHA03 zero-filled control). Direct comparison still favors the unbatched candidate by 1.01–2.91% CPU on the two LZ78 fax archives; batching is not universally faster. The choice accepts that narrow tradeoff for the retained variant’s repeated gains and lower observed control costs. The retained UHA03 zero-filled cost remains a limitation, not a claimed measurement artifact. Small PPM changes and other near-baseline controls are not promoted to general speedup claims.

### C references

The C comparisons describe the complete executable, including prior campaign work. Task
26’s isolated effect is measured against the preceding accepted Rust. Frozen C and newer
upstream C (`dde87c26501855069580ea44359b00519f9e4eaf`) are preflighted independently.
Their raw valid comparisons remain in JSON.

There are 24 failed preflights across the two candidates, covering 12 distinct
reference/archive combinations. Frozen C reports header errors on the selected
UHA02/UHA03 originals. Newer C returns success for `R02EXE1.UHA`, with matching payload
hashes but three files at the wrong relative paths. Those runs fail the full-tree gate
and are excluded from speed comparisons. They are not counted as Rust failures.

## Final checks and reproduction

Each revised candidate passes 104 focused tests in both debug and release, formatting,
all-target/all-feature Clippy with warnings denied, 102 modern media/solid parity cases
and all 219 original legacy archives. The final release workspace passes **280 tests, 0
failures, 2 ignored**; the final focused gate passes **104**. Full modern acceptance and
the debug workspace are rerun in fresh task 29.

The accepted final executable is
`69ebe382dd3b25cc29b52fac48b3afefa7cd822b13e77bfd6e10258d80ed6986` (1,435,360 bytes).
The previous executable is
`15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37`. All 238 other
Rust/Cargo source files retain their starting hashes. GitHub Actions remains disabled.

Raw artifacts live under `build/legacy-neon-26/`. Start with `RESUME.md` and
`DESIGN.md`; immutable source archives precede long validation/timing runs.
`prepare-kernels-v2.py` and `benchmark-kernels-v2.py` reproduce final-source kernels.
For `words-v2` and `batched-v2`, run `implement-v2.py STAGE`, `validate-stage.py STAGE`,
then `benchmark-archives.py STAGE primary`; saved statuses and parity segments reuse
completed work. `confirm.py` records direct comparison and word confirmation;
`benchmark-archives.py batched-v2 confirm` records its repeat. Use the cached offline
Cargo environment and binary pins in `baseline-identities.json`. `collect-report.py`
verifies every timing pair, checksum, source identity and completion gate before
generating the durable report.

The first diagnostic driver selected nonexistent control names and stopped before
extraction. The original script/log remain in `initial-profile-attempt/`;
manifest-listed replacements reuse the verified profile build. This scaffolding
correction and the later Clippy refinement are separate from the final measured
implementation.

Commit task 26 before proceeding through tasks 27–28, fresh task-29 acceptance and
task-30 README updates. Historical pre-merge benchmark and README reports remain
untouched.
