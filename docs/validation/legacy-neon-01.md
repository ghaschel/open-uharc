# Legacy/NEON task 1 — UHA04 PPM cost calculations

Date: 2026-11-26. **Complete; retain the cost-only optimization.** Tasks 2–30 remain pending.

On Apple M3 Max, native macOS ARM64, extraction takes 42.0% less elapsed time on
the random-data control, 24.3% less on the image control, 20.4% less with the small
dictionary, and 18.1% less on filtered multimedia, compared with the immediately
preceding accepted Rust executable. These are individual workload results, not
an aggregate speedup. Text, repetitive zeros, Kennedy and `ppm_cant` change by
less than 1%; no improvement is claimed for them. `ppm_cant` remains 9.1% slower
than newer C and 4.5% slower than frozen C in their separate comparisons.

[Structured evidence](legacy-neon-01.json) preserves every raw sample, commands,
warmups, CPU time, peak RSS, archive sizes, independent tree verification,
source/compiler/binary identities, logs and reproduction scripts. Raw artifacts
and resumable checkpoints remain under `build/legacy-neon-01/`.

## Change and correctness

`Frequencies::symbol_price` now subtracts `novel_excluded_mass` directly from the
fallback cumulative total, retaining the final `& 65535`. This reuses the modern
PPM helper without constructing and summing a temporary 256-entry row for a
cost-only query. `decode_symbol`, `novel_weights`, and the shared helper's
production implementation are unchanged. No SIMD, architecture flags, new
dependency, allocation policy, public API, frequency update or codec state change.

The helper returns the exact u32 mass of the union of present context symbols
and excluded symbols. Duplicate exclusions count once in that union; the
existing first-interval exclusion subtraction retains its own behavior. Even
the maximum sum, 256 × 65535 = 16776960, fits u32; only the legacy caller narrows
after subtraction. Thus the new expression equals the former total-minus-
eligible expression modulo 65536, including stored totals that already wrapped.

- Two new boundary tests passed before changing production code and after it.
  They cover empty/dense contexts, all symbols excluded, duplicate exclusions,
  zero counts, totals above 65535, wrapped fallback totals, contextual fallback
  escapes and existing invalid-total errors. Hand-derived costs use frozen table
  values. Existing randomized row-versus-mass equivalence tests remain.
- **40 debug and 40 release tests pass:** all 27 core library tests, six legacy
  model tests, the 103-original UHA04 CLI test, and six modern PPM encode/decode
  tests. Frozen cost/interval/consumed-byte traces, reset, truncation, dictionary
  boundaries, multimedia and concurrent instances pass.
- The exact candidate executable independently extracts **219/219 original
  archives**: UHA02 48, UHA03 68, UHA04 103. Expected filenames and content hashes
  come from the existing manifests, including corrected UHA02 directory trees.
- Both C executables and previous Rust independently extract **103/103 UHA04**
  originals correctly. The frozen 741-artifact/731-case oracle bundle audit and
  all 134 pinned newer-C source-file checks pass. This is not a fresh full modern
  731-case parity run; full campaign acceptance remains task 29.
- Formatting, workspace/all-target Clippy with warnings denied, and whitespace
  checks pass. Core `#![forbid(unsafe_code)]`, Cargo files, dependencies, workflows,
  fixtures and all unrelated uncommitted work are preserved.

## Measurement method and profile

Rust 1.98.1, LLVM 22.1.8, macOS 27.2.1; ordinary portable release settings with
thin LTO and one codegen unit. All executables are native ARM64. The newer C
reference remains `dde87c26501855069580ea44359b00519f9e4eaf`; frozen C remains the
historical `4170fe74aac125a89a0fbc55846a04c774248175` reference. Neither was rebuilt
or replaced with a different upstream revision.

The task-15 legacy runner was adapted to measure **`x` filesystem extraction**,
including process startup, decompression, CRC and output writes. Task 15 measured
`t` without filesystem extraction, so its old times are not directly comparable.
Before this edit, eight UHA04 family controls were freshly measured against both
C references. The candidate series covers all 18 PPM originals and seven other
family controls, each against previous Rust, frozen C and newer C separately.
Every comparison has one excluded warmup per executable and eight alternating
measured pairs. All timings run sequentially, after builds/tests/profiling finish.
Directory resets, input hashes and full extracted-tree hashes are outside timing;
every timed extraction is verified. Samples are checkpointed after each process.
Caches are warm; no affinity pinning or fsync is used.

An isolated instrumented copy of the starting source profiled twelve verified
extractions. On random data it recorded 100000 cost queries and 35076 fallback
row calls per extraction; estimated inclusive cost-query time was 14.7 ms and
row time 10.7 ms out of 24.4 ms instrumented CLI time. On `ppm_cant`, cost queries
were about 8.2 ms out of 324 ms; on text, about 0.08 ms out of 20.9 ms. Sampled
spans overlap and instrumentation adds overhead: these explain the opportunity,
but ordinary release extraction measurements below determine retention. No
machine-code SIMD claim is made.

The four highlighted gains are positive in every measured pair: random data
38.6–44.7%, image 24.2–27.6%, small dictionary 18.6–23.0%, filtered multimedia
16.0–20.7% less time. No confirmatory rerun was needed. The seven non-PPM controls
range from −3.1% to +1.4%; the STORE result is startup/filesystem sensitive and
receives no optimization credit. Small differences around 1–2% remain provisional.
Peak RSS is effectively unchanged; no process-memory reduction is claimed.

## Extraction versus previous accepted Rust

Times are median milliseconds; RSS is MiB. Arrows are previous → candidate.
Negative elapsed change means less time. Archive bytes are fixed original inputs;
this decoder-only change does not alter compressed archives.

| Archive | Archive bytes | Wall ms | Change | CPU ms | Peak RSS MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| alz_mm_all.uha | 449,214 | 65.12 → 65.62 | +0.8% | 63.41 → 64.04 | 9.05 → 9.05 |
| filt_exe_mw.uha | 1,280,362 | 20.97 → 21.27 | +1.4% | 19.51 → 19.79 | 8.39 → 8.39 |
| filt_exe_mx.uha | 511,354 | 247.29 → 231.97 | -6.2% | 245.24 → 229.95 | 27.19 → 27.19 |
| filt_exe_mz.uha | 613,114 | 95.11 → 95.02 | -0.1% | 93.42 → 93.37 | 12.61 → 12.60 |
| filt_fax_mx.uha | 58,818 | 38.71 → 38.39 | -0.8% | 37.08 → 36.63 | 24.02 → 24.02 |
| filt_media_mx.uha | 276,549 | 170.85 → 140.00 | -18.1% | 168.87 → 138.07 | 22.80 → 22.78 |
| full_m0_mmoff.uha | 1,263,004 | 7.08 → 6.86 | -3.1% | 5.62 → 5.49 | 7.17 → 7.17 |
| full_m1_mmoff.uha | 534,672 | 73.85 → 73.69 | -0.2% | 72.31 → 72.04 | 9.02 → 9.00 |
| full_m2_mmoff.uha | 530,925 | 73.52 → 73.43 | -0.1% | 72.00 → 71.88 | 9.00 → 9.00 |
| full_mr.uha | 1,128,738 | 7.27 → 7.34 | +0.9% | 5.83 → 5.86 | 7.03 → 7.03 |
| full_mx_mmoff.uha | 363,983 | 198.67 → 192.69 | -3.0% | 196.28 → 190.64 | 25.80 → 25.81 |
| full_mx_mmon.uha | 328,976 | 215.09 → 198.93 | -7.5% | 212.90 → 196.90 | 25.78 → 25.78 |
| ppm_cant.uha | 376,846 | 270.17 → 268.77 | -0.5% | 268.06 → 266.58 | 30.83 → 30.83 |
| ppm_kennedy.uha | 22,193 | 81.40 → 81.71 | +0.4% | 79.56 → 79.77 | 23.98 → 23.98 |
| ppm_md1.uha | 139,422 | 107.76 → 85.75 | -20.4% | 105.89 → 83.86 | 22.19 → 22.19 |
| ppm_md32m.uha | 203,740 | 118.83 → 115.41 | -2.9% | 116.80 → 113.55 | 23.62 → 23.62 |
| ppm_md64.uha | 204,113 | 118.40 → 114.17 | -3.6% | 116.43 → 112.18 | 22.68 → 22.69 |
| ppm_media.uha | 276,549 | 173.74 → 142.18 | -18.2% | 171.77 → 140.10 | 22.79 → 22.79 |
| pwph_mx.uha | 86,391 | 67.78 → 60.52 | -10.7% | 65.97 → 58.65 | 22.34 → 22.34 |
| single_image_mx.uha | 3,475 | 25.56 → 19.34 | -24.3% | 23.83 → 17.56 | 21.27 → 21.28 |
| single_one_mx.uha | 78 | 5.10 → 4.97 | -2.5% | 3.52 → 3.42 | 20.90 → 20.91 |
| single_random_mx.uha | 50,086 | 24.19 → 14.03 | -42.0% | 22.46 → 12.30 | 21.20 → 21.20 |
| single_sound_mx.uha | 66,360 | 46.64 → 39.69 | -14.9% | 44.72 → 37.78 | 21.61 → 21.61 |
| single_text_mx.uha | 20,105 | 24.54 → 24.49 | -0.2% | 22.84 → 22.64 | 21.73 → 21.73 |
| single_zeros_mx.uha | 90 | 5.75 → 5.73 | -0.4% | 4.09 → 4.08 | 21.25 → 21.27 |

## Separate C comparisons

Each cell gives C → candidate median elapsed milliseconds, then the candidate's
elapsed-time change. Candidate samples differ between independent comparisons.
CPU/RSS min/median/max and every sample for both C series are in the JSON.
Unfavorable results stay visible; tiny one-byte/zero cases are startup dominated.
The remaining text difference versus frozen C is also visible, despite the
large difference against newer C. No inference about newer C encoders is made.

| Archive | Frozen C → candidate ms (change) | Newer C → candidate ms (change) |
| --- | ---: | ---: |
| alz_mm_all.uha | 70.06 → 64.90 (-7.4%) | 63.90 → 64.86 (+1.5%) |
| filt_exe_mw.uha | 21.41 → 21.26 (-0.7%) | 20.53 → 21.46 (+4.5%) |
| filt_exe_mx.uha | 262.94 → 232.80 (-11.5%) | 235.05 → 232.90 (-0.9%) |
| filt_exe_mz.uha | 109.65 → 95.80 (-12.6%) | 99.37 → 95.02 (-4.4%) |
| filt_fax_mx.uha | 39.40 → 38.83 (-1.5%) | 37.80 → 38.31 (+1.4%) |
| filt_media_mx.uha | 215.48 → 145.02 (-32.7%) | 179.74 → 141.74 (-21.1%) |
| full_m0_mmoff.uha | 6.03 → 6.86 (+13.8%) | 5.42 → 6.82 (+25.7%) |
| full_m1_mmoff.uha | 85.66 → 73.50 (-14.2%) | 83.56 → 73.58 (-11.9%) |
| full_m2_mmoff.uha | 85.75 → 73.45 (-14.4%) | 83.92 → 73.72 (-12.2%) |
| full_mr.uha | 6.84 → 7.38 (+7.9%) | 6.03 → 7.38 (+22.4%) |
| full_mx_mmoff.uha | 206.69 → 192.19 (-7.0%) | 210.73 → 194.00 (-7.9%) |
| full_mx_mmon.uha | 234.20 → 197.64 (-15.6%) | 229.79 → 194.74 (-15.3%) |
| ppm_cant.uha | 256.07 → 267.49 (+4.5%) | 246.62 → 269.16 (+9.1%) |
| ppm_kennedy.uha | 83.89 → 81.72 (-2.6%) | 82.92 → 82.41 (-0.6%) |
| ppm_md1.uha | 134.72 → 85.51 (-36.5%) | 133.13 → 85.78 (-35.6%) |
| ppm_md32m.uha | 118.89 → 114.26 (-3.9%) | 131.96 → 113.98 (-13.6%) |
| ppm_md64.uha | 119.29 → 113.73 (-4.7%) | 132.10 → 114.70 (-13.2%) |
| ppm_media.uha | 214.69 → 141.64 (-34.0%) | 181.71 → 142.64 (-21.5%) |
| pwph_mx.uha | 74.03 → 60.44 (-18.4%) | 90.96 → 60.68 (-33.3%) |
| single_image_mx.uha | 39.40 → 19.28 (-51.1%) | 28.43 → 19.32 (-32.0%) |
| single_one_mx.uha | 4.60 → 5.10 (+10.9%) | 4.38 → 5.17 (+18.0%) |
| single_random_mx.uha | 31.39 → 14.04 (-55.3%) | 27.79 → 14.11 (-49.2%) |
| single_sound_mx.uha | 55.03 → 40.13 (-27.1%) | 50.12 → 39.76 (-20.7%) |
| single_text_mx.uha | 22.75 → 25.55 (+12.3%) | 43.07 → 24.43 (-43.3%) |
| single_zeros_mx.uha | 5.28 → 5.71 (+8.0%) | 4.85 → 5.77 (+18.9%) |

Elapsed change is `100*(candidate/reference - 1)`; throughput ratio is
`reference/candidate`. For example, 42.0% less elapsed time is approximately
1.72× throughput, not a 42.0% throughput increase. C comparisons include earlier
Rust work; only previous-Rust comparisons isolate this task.

## Fresh campaign-start C controls

These are the pre-edit `x` measurements, with separate eight-pair series. They
establish current UHA04 C behavior without replacing historical task-15 evidence.

| Archive | Reference | C → starting Rust ms | Rust elapsed change |
| --- | --- | ---: | ---: |
| alz_mm_all.uha | frozen-c | 72.21 → 67.02 | -7.2% |
| alz_mm_all.uha | newer-c | 67.26 → 67.74 | +0.7% |
| filt_exe_mw.uha | frozen-c | 23.46 → 22.95 | -2.2% |
| filt_exe_mw.uha | newer-c | 21.61 → 22.47 | +4.0% |
| filt_exe_mz.uha | frozen-c | 118.09 → 98.33 | -16.7% |
| filt_exe_mz.uha | newer-c | 103.75 → 98.20 | -5.3% |
| full_m0_mmoff.uha | frozen-c | 6.74 → 7.31 | +8.4% |
| full_m0_mmoff.uha | newer-c | 5.69 → 7.52 | +32.2% |
| full_m1_mmoff.uha | frozen-c | 88.83 → 75.34 | -15.2% |
| full_m1_mmoff.uha | newer-c | 85.69 → 75.97 | -11.3% |
| full_m2_mmoff.uha | frozen-c | 88.22 → 75.37 | -14.6% |
| full_m2_mmoff.uha | newer-c | 88.10 → 77.91 | -11.6% |
| full_mr.uha | frozen-c | 7.58 → 8.18 | +7.9% |
| full_mr.uha | newer-c | 6.47 → 7.72 | +19.2% |
| ppm_cant.uha | frozen-c | 267.85 → 283.82 | +6.0% |
| ppm_cant.uha | newer-c | 254.27 → 288.55 | +13.5% |

## Identity, checkpoints and reproduction

| Executable | SHA-256 |
| --- | --- |
| previous-rust | `6bb7c77e4b21380054f969ef29d1fff9d9a5274a6e7a4563a7b43793b5c95597` |
| frozen-c | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| newer-c | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` |
| candidate-rust | `8dcc7b931ca8b017e95b12a81d620e31c001b6b0dcb788f7354d15c7b846fe59` |

All starting production sources match the preceding task-15 final manifest.
`initial/` and `implementation/` each preserve a source archive, SHA-256 manifest,
working diff, index diff and Git status. Pinned executables are in `binaries/`.
`candidate-build.json` binds the exact candidate to its source manifest.
`validation-complete.json` and individual `*-status.json` files record completed
checks and hash-bound logs; timing JSONs preserve complete schedules and samples.
The plan ledger is `.superpowers/sdd/2026-11-26-legacy-neon-performance/progress.md`.
No work needs to be repeated to resume; inspect these checkpoints first.

Commands run from the performance checkout:

```sh
python3 build/legacy-neon-01/validate.py build
python3 build/legacy-neon-01/validate.py validate
python3 build/legacy-neon-01/run.py baseline
python3 build/legacy-neon-01/run.py candidate
python3 build/legacy-neon-01/summarize.py
python3 build/legacy-neon-01/write-report.py
```

Build/test wrappers clean tuning-related environment variables and use
`CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true`. Commands,
original profiling setup, scripts and raw evidence are embedded in the JSON.
Successful existing steps are identity-checked and skipped. For an independent
remeasurement, use a new artifact directory and retain these original results.

Self-review checked the modulo arithmetic, duplicate handling, bounded fixed
arrays, unchanged decoder/helper production text, private caller scope, source
preservation and benchmark attribution. No actionable defect remains. This task
uses baseline-first equivalence rather than inventing a failing correctness test;
its full-modern replay is intentionally deferred to task 29. The risk of missing
an unrelated regression is limited by unchanged shared production code and the
focused frozen-byte and original-tree checks. Checkpoints are deliberately kept
instead of deleting the workspace or making an automatic commit.

GitHub Actions were read as `enabled: false`; no workflow edit, staging, commit,
push, merge or release occurred. Only native macOS ARM64 was executed. Original
fixture counts remain 48/68/103; no new originals were added and valid UHA03
method-78/79 acquisition remains deferred. The previous 731 modern cases remain
intact. No README performance campaign update or later task was started.
