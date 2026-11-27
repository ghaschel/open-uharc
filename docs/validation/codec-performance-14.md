# Codec performance task 14 — Build tuning

Date: 2026-11-25. Host: macOS ARM64; LLVM native CPU `apple-m3`.

The portable release remains thin LTO with one codegen unit. Production source,
Cargo settings and the ordinary `target/release/uharc` executable are unchanged.
PGO and native CPU tuning were evaluated separately. Neither is enabled for
packages or GitHub Actions. Task 15 final campaign acceptance remains pending.

Neither experiment justified adoption. PGO repeated a 37–38% ALZ extraction
penalty on held-out medical/structured data. Native tuning repeated a 6.4% PPM
text extraction penalty, with mostly small or mixed changes elsewhere. Keep
the optional recipes for future experiments; keep the current portable build.

[Raw evidence](codec-performance-14.json) contains every measured sample,
command, input/binary/source hash, compiler warning, parity case and reproduction
script. [Build recipe](../../bench/profiling.md#isolated-compiler-experiments).

## Builds and training

Rust 1.98.1 (Homebrew), LLVM 22.1.8; matching Homebrew `llvm-profdata` 22.1.8.
All builds use an explicit `aarch64-apple-darwin` target and separate empty
target directories. Build costs below are single observations with cached Cargo
dependencies, not repeated build-speed benchmarks. CPU includes child processes;
RSS is the peak reported by `wait4`, not summed concurrent compiler memory.

| Build | Executable bytes | Build wall / CPU seconds | Build peak RSS MiB |
| --- | ---: | ---: | ---: |
| portable | 1,418,144 | 9.37 / 16.19 | 341.9 |
| generate | 1,928,944 | 9.38 / 17.20 | 358.7 |
| pgo | 1,399,664 | 10.13 / 16.52 | 355.8 |
| native | 1,425,440 | 8.85 / 15.78 | 343.9 |

The 32 instrumented training jobs additionally took 5.76 seconds
wall / 4.82 seconds CPU in total. PGO also needs the generation
build and profile merge; merge/verification orchestration was not timed.
The PGO-use build row alone is not the total cost of producing a new profile.

The preceding ordinary release is pinned separately. The isolated portable
binary has a different identity because its target/build context differs; all
candidate timings use this same freshly built portable baseline. The original
release remains intact. Exact binary SHA-256 values are in the evidence.

Training used 512-KiB prefixes of Dickens, NCI and OpenOffice, a deterministic
512-KiB PCM waveform, and deterministic short/long runs. Each of the eight modes
encoded and extracted the same set twice: 32 verified operations, 32 raw
profiles. No held-out source file was used in training. Equal jobs/bytes per mode
do not mean equal CPU or profile-counter weight per mode. This is one limited
training distribution, not a release-quality universal profile.

Merged profile: `90683ec5cb3e866aa9e272235b51a2bd0f31df9d4747fbcf8e8e3d4dcd2b5b73`.
The PGO use build recorded 40 missing-function-profile warnings; the complete
log is retained. There were no stale-profile/hash-mismatch diagnostics. Training
covered modern encode/decode operations; legacy and exceptional paths were not
trained. They are checked independently below.

Held-out groups:

- Text: Reymont and Webster, 1 MiB each (2 MiB total).
- Binary: Mozilla and Samba, 2 MiB each (4 MiB total).
- Data: MR, X-ray, SAO and OSDB at 256 KiB each, plus XML at 512 KiB (1.5 MiB).
- Large: full Mozilla, ALZ best, 32-MiB dictionary/block settings.

These vary source files, types and archive sizes. The two Mozilla evaluations
share a source file with each other, but neither overlaps training. Every input
and original corpus file is hashed. Training-source reproduction and synthetic
generation are embedded in the evidence.

## Paired timing results

Each of four comparisons has 25 cases, two operations, one excluded warmup
per executable/operation, then eight alternating measured pairs. All archives
match after creation-time/header-checksum normalization; every extraction
matches independent input hashes. Verification is outside timing. Runs are
sequential with no concurrent builds, tests or profiles. The native/C run was
interrupted by a workspace disconnection after 21 complete cases. Those cases
were preserved; the interrupted case and remaining cases were run afresh, each
with its own warmup and eight pairs. Partial samples were not pooled across the
interruption. Source, compiler, executable and input identities were rechecked.
OS caches are warm; there is no affinity pinning, cache flush or fsync measurement. Small STORE/RLE
jobs are particularly sensitive to process-startup and scheduling noise.

C comparisons reflect the entire current Rust implementation, including prior
codec improvements; only comparisons against portable Rust isolate these build
settings. Do not attribute the entire Rust-versus-C difference to PGO/native.

Mode suffixes: m0 STORE, mr RLE, mw LZ78, mz LZP, mx PPM, and m1/m2/m3
ALZ fast/normal/best.

Negative percentages mean less time. CPU deltas are reported independently
from wall time. RSS columns show candidate encoding/extraction peaks; they
include the process, not just codec allocations. Raw evidence retains baseline
RSS, min/max values, archive sizes and every sample.

### PGO versus portable

| Held-out case | Wall change encode / extract | CPU change encode / extract | Candidate peak RSS MiB encode / extract |
| --- | ---: | ---: | ---: |
| text-m0 | +1.8% / +5.7% | +1.0% / +8.0% | 12.0 / 8.0 |
| text-mr | +2.0% / -1.0% | +2.3% / +0.9% | 10.6 / 8.6 |
| text-mw | -5.5% / +0.3% | -5.8% / +0.3% | 10.2 / 6.6 |
| text-mz | -9.8% / -6.9% | -10.1% / -7.4% | 14.6 / 12.5 |
| text-mx | -6.0% / -3.6% | -6.1% / -3.6% | 37.4 / 31.7 |
| text-m1 | -1.6% / -19.1% | -1.6% / -19.9% | 48.9 / 10.6 |
| text-m2 | -0.1% / -17.4% | +0.0% / -18.4% | 48.8 / 10.6 |
| text-m3 | +0.8% / -18.9% | +0.7% / -20.0% | 46.8 / 10.5 |
| binary-m0 | +5.1% / +2.7% | +5.2% / +5.7% | 14.0 / 10.0 |
| binary-mr | -0.9% / +0.2% | +0.0% / -0.4% | 17.8 / 13.7 |
| binary-mw | -8.5% / -3.5% | -9.0% / -3.8% | 16.6 / 12.5 |
| binary-mz | -12.8% / -1.0% | -13.8% / -1.3% | 22.7 / 16.1 |
| binary-mx | -9.0% / -5.3% | -8.9% / -5.4% | 48.3 / 37.3 |
| binary-m1 | -0.6% / -8.6% | -0.7% / -8.5% | 58.2 / 16.1 |
| binary-m2 | -3.9% / -6.9% | -3.9% / -7.2% | 58.2 / 16.1 |
| binary-m3 | -3.9% / -5.4% | -3.7% / -6.0% | 54.1 / 16.1 |
| data-m0 | -0.5% / +3.6% | -0.0% / +0.2% | 9.0 / 7.5 |
| data-mr | +2.7% / -6.2% | +2.1% / -6.8% | 10.5 / 7.4 |
| data-mw | -5.3% / -1.9% | -5.5% / -2.6% | 8.3 / 6.8 |
| data-mz | -15.4% / -1.3% | -15.9% / -2.3% | 12.1 / 10.5 |
| data-mx | +2.3% / +6.5% | +1.8% / +5.1% | 35.4 / 28.8 |
| data-m1 | -3.4% / +37.3% | -2.5% / +38.9% | 29.2 / 8.0 |
| data-m2 | -1.2% / +34.3% | -0.8% / +35.1% | 29.3 / 8.1 |
| data-m3 | -1.6% / +39.0% | -1.4% / +42.0% | 29.5 / 8.1 |
| large-m3 | -1.5% / +9.2% | -1.5% / +9.2% | 408.4 / 100.8 |

### PGO versus c

| Held-out case | Wall change encode / extract | CPU change encode / extract | Candidate peak RSS MiB encode / extract |
| --- | ---: | ---: | ---: |
| text-m0 | +1.3% / +6.4% | +3.0% / +4.9% | 12.0 / 8.0 |
| text-mr | -36.9% / -6.0% | -43.9% / -9.0% | 10.6 / 8.6 |
| text-mw | -19.3% / -4.4% | -19.9% / -4.5% | 10.2 / 6.6 |
| text-mz | -17.2% / -4.9% | -17.8% / -3.5% | 14.6 / 12.5 |
| text-mx | -43.9% / +7.2% | -43.9% / +7.8% | 37.6 / 31.7 |
| text-m1 | -10.2% / -3.1% | -10.2% / -3.8% | 48.9 / 10.6 |
| text-m2 | -4.8% / -2.8% | -4.8% / -3.0% | 48.8 / 10.6 |
| text-m3 | -7.0% / -2.2% | -6.9% / -2.4% | 46.8 / 10.5 |
| binary-m0 | -4.5% / +4.1% | -3.8% / +2.2% | 14.0 / 10.0 |
| binary-mr | -43.8% / -15.3% | -49.5% / -18.3% | 17.8 / 13.7 |
| binary-mw | -24.0% / -1.7% | -24.5% / -2.0% | 16.6 / 12.5 |
| binary-mz | -51.8% / -3.8% | -52.4% / -3.8% | 22.7 / 16.1 |
| binary-mx | -51.6% / -17.1% | -51.7% / -17.1% | 48.3 / 37.3 |
| binary-m1 | -14.0% / -38.5% | -14.1% / -38.9% | 58.2 / 16.1 |
| binary-m2 | -11.1% / -39.5% | -11.2% / -40.1% | 58.2 / 16.2 |
| binary-m3 | -11.3% / -40.1% | -11.4% / -41.1% | 54.1 / 16.1 |
| data-m0 | -6.4% / +2.4% | -2.9% / +7.1% | 9.0 / 7.5 |
| data-mr | -29.0% / +3.4% | -34.1% / +0.7% | 10.5 / 7.4 |
| data-mw | -50.5% / -0.6% | -52.6% / -0.7% | 8.3 / 6.7 |
| data-mz | -56.8% / -0.2% | -58.2% / +0.4% | 12.1 / 10.5 |
| data-mx | -51.2% / -2.2% | -51.4% / -1.9% | 33.0 / 28.8 |
| data-m1 | -20.5% / +18.2% | -20.7% / +18.7% | 29.2 / 8.0 |
| data-m2 | -18.1% / +15.8% | -18.2% / +16.3% | 29.2 / 8.0 |
| data-m3 | -16.8% / +20.2% | -16.9% / +20.9% | 27.7 / 8.0 |
| large-m3 | -0.7% / -2.7% | -0.9% / -2.8% | 408.7 / 100.8 |

### NATIVE versus portable

| Held-out case | Wall change encode / extract | CPU change encode / extract | Candidate peak RSS MiB encode / extract |
| --- | ---: | ---: | ---: |
| text-m0 | +3.7% / -0.6% | +2.1% / +2.4% | 12.0 / 7.9 |
| text-mr | -2.5% / -2.5% | -1.2% / -4.3% | 10.6 / 8.5 |
| text-mw | -1.0% / -1.0% | -1.3% / -0.5% | 10.2 / 6.6 |
| text-mz | +0.1% / -0.1% | -0.1% / -0.3% | 14.6 / 12.4 |
| text-mx | -0.9% / +9.9% | -0.9% / +10.5% | 37.5 / 31.6 |
| text-m1 | +4.4% / -0.1% | +4.5% / -0.7% | 48.9 / 10.5 |
| text-m2 | -1.5% / -0.3% | -1.5% / -0.4% | 48.8 / 10.5 |
| text-m3 | +0.7% / +0.8% | +0.6% / +0.2% | 46.8 / 10.5 |
| binary-m0 | +0.1% / +0.4% | +0.3% / +0.8% | 14.0 / 9.9 |
| binary-mr | +2.5% / +0.3% | +3.4% / -1.1% | 17.8 / 13.7 |
| binary-mw | +0.0% / +0.8% | -0.0% / +0.7% | 16.6 / 12.5 |
| binary-mz | +0.7% / +1.9% | +0.6% / +2.0% | 22.7 / 16.0 |
| binary-mx | -1.1% / +2.6% | -0.9% / +2.8% | 48.4 / 37.2 |
| binary-m1 | -3.2% / +1.1% | -3.0% / +1.4% | 58.2 / 16.1 |
| binary-m2 | -1.9% / -0.6% | -1.8% / -0.7% | 58.2 / 16.1 |
| binary-m3 | -1.1% / -0.1% | -0.9% / -0.2% | 54.1 / 16.1 |
| data-m0 | -1.8% / -2.4% | +3.3% / +1.9% | 9.0 / 7.4 |
| data-mr | +0.4% / -1.8% | -0.2% / -2.1% | 10.6 / 7.3 |
| data-mw | +0.5% / -0.6% | +0.4% / -0.5% | 8.3 / 6.7 |
| data-mz | -0.9% / -0.6% | -0.9% / -0.6% | 12.1 / 10.5 |
| data-mx | +4.8% / +4.1% | +4.8% / +4.2% | 33.1 / 28.7 |
| data-m1 | +2.3% / -0.5% | +2.4% / -0.5% | 29.2 / 8.0 |
| data-m2 | +3.2% / -1.4% | +2.7% / -0.5% | 29.2 / 8.0 |
| data-m3 | +0.9% / -1.4% | +1.0% / -1.2% | 27.7 / 8.0 |
| large-m3 | -1.7% / -1.8% | -1.6% / -1.7% | 408.6 / 100.8 |

### NATIVE versus c

| Held-out case | Wall change encode / extract | CPU change encode / extract | Candidate peak RSS MiB encode / extract |
| --- | ---: | ---: | ---: |
| text-m0 | +3.9% / +6.1% | +0.6% / +3.6% | 12.0 / 7.9 |
| text-mr | -35.0% / -7.0% | -42.0% / -11.7% | 10.6 / 8.5 |
| text-mw | -14.4% / -0.1% | -15.1% / -0.3% | 10.2 / 6.6 |
| text-mz | -11.2% / +1.1% | -11.3% / +1.1% | 15.7 / 12.4 |
| text-mx | -40.3% / +27.1% | -40.4% / +27.5% | 37.5 / 31.7 |
| text-m1 | -11.5% / +20.0% | -11.5% / +20.7% | 48.9 / 10.5 |
| text-m2 | -8.0% / +19.4% | -7.9% / +20.7% | 50.0 / 10.5 |
| text-m3 | -2.9% / +21.6% | -3.0% / +22.5% | 47.8 / 10.5 |
| binary-m0 | +2.0% / -0.5% | +1.4% / -0.2% | 14.0 / 9.9 |
| binary-mr | -41.4% / -12.0% | -47.4% / -16.4% | 17.8 / 13.7 |
| binary-mw | -18.6% / +2.8% | -17.9% / +3.1% | 16.8 / 12.5 |
| binary-mz | -45.0% / +1.9% | -45.3% / +1.9% | 22.7 / 16.1 |
| binary-mx | -49.8% / -7.2% | -49.8% / -7.2% | 48.8 / 37.2 |
| binary-m1 | -10.2% / -34.1% | -10.4% / -34.5% | 58.2 / 16.1 |
| binary-m2 | -8.1% / -37.3% | -8.3% / -37.6% | 58.2 / 16.1 |
| binary-m3 | -7.8% / -36.2% | -7.9% / -36.6% | 54.6 / 16.0 |
| data-m0 | +3.9% / +7.6% | +4.9% / +8.3% | 9.0 / 7.4 |
| data-mr | -27.8% / +2.7% | -34.0% / +0.3% | 10.5 / 7.4 |
| data-mw | -46.1% / +0.1% | -48.1% / +1.6% | 8.3 / 6.7 |
| data-mz | -49.5% / +2.2% | -50.7% / +2.4% | 12.1 / 10.5 |
| data-mx | -50.9% / -5.1% | -51.1% / -5.2% | 33.1 / 28.7 |
| data-m1 | -18.7% / -14.8% | -18.9% / -15.0% | 29.2 / 8.0 |
| data-m2 | -16.2% / -14.0% | -16.1% / -14.2% | 29.2 / 8.0 |
| data-m3 | -14.3% / -12.7% | -14.4% / -13.2% | 29.5 / 8.0 |
| large-m3 | -2.6% / -12.9% | -2.6% / -12.8% | 408.3 / 100.8 |

## Regression confirmations

A separate eight-pair repeat selected up to three largest regressions per
variant where both wall and CPU increased by over 3% and the portable operation
lasted over 25 ms. Selection is explicit; all original results above remain
visible. No retraining or binary changes occurred between comparisons.

| Variant / case / operation | Repeat wall change | Repeat CPU change |
| --- | ---: | ---: |
| pgo / data-m3 / extract | +36.8% | +37.2% |
| pgo / data-m1 / extract | +37.1% | +37.8% |
| pgo / data-m2 / extract | +38.4% | +39.2% |
| native / text-mx / extract | +6.4% | +6.2% |
| native / data-mx / compress | -0.3% | -0.3% |
| native / text-m1 / compress | +2.7% | +2.8% |

## Legacy controls

These are CLI integrity-test (`t`) timings, not filesystem extraction timings.
Each row uses a separate eight-pair comparison with an excluded warmup. The
frozen campaign C executable handles UHA04; UHA02/03 use the separately pinned
task-13 legacy C executable. Their provenance and binary hashes remain distinct.
All three inputs are held out from PGO training.

| Variant | Reference | Legacy case | Wall change | CPU change |
| --- | --- | --- | ---: | ---: |
| pgo | portable | 02-combined3 | +10.4% | +11.3% |
| pgo | portable | 03-ppm | +6.2% | +6.5% |
| pgo | portable | 04-ppm | +2.8% | +2.7% |
| pgo | c | 02-combined3 | +41.3% | +42.9% |
| pgo | c | 03-ppm | -76.7% | -77.2% |
| pgo | c | 04-ppm | +9.9% | +10.1% |
| native | portable | 02-combined3 | +0.2% | +0.3% |
| native | portable | 03-ppm | +2.2% | +2.1% |
| native | portable | 04-ppm | +2.7% | +2.6% |
| native | c | 02-combined3 | +28.2% | +30.0% |
| native | c | 03-ppm | -78.4% | -78.8% |
| native | c | 04-ppm | +7.3% | +7.4% |

## Correctness and scope

- Each exact portable, PGO and native executable passes all 731 modern parity
  cases against the unchanged 741-artifact frozen C bundle, including both
  decoder checks per case. The three reports are kept separately. Correctness
  replays ran in parallel only after timing finished; each has isolated staged
  inputs/artifacts. The serial validation driver stopped at its existing-output
  guard during that handoff; the checkpoint-aware driver then completed the
  remaining checks. This was orchestration, not a parity/test failure.
- Each exact executable extracts all 219 original legacy archives to the
  independent expected trees: 48 UHA02, 68 UHA03 and 103 UHA04.
- Release workspace tests: 200 with PGO and 200 with native tuning.
- Formatting and whitespace checks pass. No production Rust source, dependency,
  core safety rule, workflow or frozen reference changed.
- Original valid methods 78/79 fixtures remain the previously documented gap;
  the user deferred it. These build experiments do not close that gap.
- Only macOS ARM64 was exercised. Native tuning is host-specific. Neither a
  different CPU nor combined PGO/native settings have been measured.

## Decision

Reject this PGO profile for a general release: text/binary wins coexist with
substantial, repeatable held-out ALZ extraction regressions. That is evidence of
sensitivity to the training distribution; the timings alone do not locate the
responsible compiler decision. Preserve the recipe and evidence for a future
broader-training experiment, without recommending this profile as a faster
replacement for every workload.

Do not adopt native CPU tuning on this evidence. Most changes are small or
mixed, and PPM text extraction remained 6.4% slower in the repeat (initially
9.9%). The initial 4.8% data-PPM creation regression disappeared on repeat
(-0.3%); that result is inconclusive. ALZ-fast text creation changed from +4.4%
to +2.7%. The small large-Mozilla creation gain does not justify a general
speed claim or dropping portability. Keep the recipe for optional host-specific
retesting, with no production default or packaged experiment binary.

The three repeated PGO ALZ data extraction penalties were 36.8%, 37.1% and
38.4%, covering best, fast and normal levels respectively. Selective LZP
creation gains do not offset those regressions for a general-use build.

Keep portable thin LTO / one codegen unit as the default. Fat LTO, a combined
PGO/native build, other compilers and cross-platform tuning were not part of
these trials. Task 15 will produce the final portable campaign comparison;
this task does not claim the entire performance campaign is finished.
