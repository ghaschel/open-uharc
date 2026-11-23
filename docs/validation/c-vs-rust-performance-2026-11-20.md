# C versus Rust performance — 2026-11-20

These measurements compare the frozen native C executable with the accepted Rust release executable on the same macOS ARM64 machine. This is a comparison of these builds and workloads, not a general C/Rust language benchmark. Production source and binaries were not changed.

Compression ratios are identical in every case. ALZ compression is approximately tied on the 12 MiB sample; Rust extraction takes about 4–5% less time. RLE is substantially slower in Rust. PPM medians favor C, although this short run has considerable variation. On the larger 32 MiB-dictionary case, Rust compression takes about 4% more time and extraction about 3% less. Small differences remain provisional.

## Method

- Six measured repetitions per binary, operation and case, after one excluded warm-up per binary and operation. Runs are sequential; the C/Rust execution order alternates each repetition.
- Wall-clock time includes CLI startup, input scanning, codec work and file output. Per-child CPU time and peak RSS come from `wait4`; macOS RSS bytes are converted to MiB. Hashing, archive comparison, input preparation and output cleanup are outside the timed intervals.
- No CPU pinning, thermal control, disk cache eviction or forced disk flush. Filesystem measurements are cache-warm; this was not an isolated laboratory machine.
- First 1 MiB from each of the twelve pinned Silesia files, archived together as a 12 MiB solid workload, across all eight modes. The separate large case uses the complete 51,220,480-byte `mozilla` input (48.84765625 MiB).
- Compression: `a -y -d0 --metadata=off -p-`, then the mode flags. Extraction: `x -y -d0 --metadata=off`; both decoders read the same C-generated archive into a fresh directory. Remaining settings use the binaries’ defaults.
- The large case adds `-m3 -md32768 -b32768`. This matches the earlier dictionary/block settings; it does not reproduce the app bundle, metadata extension or encryption workload.
- All 126 archive creations matched after normalizing only creation time and its dependent header checksum. All 126 extractions matched the original file SHA-256 hashes. The twelve source hashes matched the pinned Silesia manifest.

## Wall-clock results

Times are medians in seconds; lower is better. Rust time change is `(Rust / C - 1) × 100`, so a negative percentage means less elapsed time.

| Mode / workload | C compress | Rust compress | Rust time change | C extract | Rust extract | Rust time change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `m0` — Store | 0.0186 | 0.0185 | -0.8% | 0.0146 | 0.0156 | +6.8% |
| `mr` — RLE | 0.0416 | 0.0652 | +56.8% | 0.0217 | 0.0406 | +87.1% |
| `mw` — LZ78 | 0.3194 | 0.3152 | -1.3% | 0.1214 | 0.1230 | +1.3% |
| `mz` — LZP | 0.5155 | 0.5353 | +3.8% | 0.4999 | 0.5027 | +0.6% |
| `mx` — PPM | 5.3698 | 5.6670 | +5.5% | 2.2881 | 2.4896 | +8.8% |
| `m1` — ALZ level 1 | 2.1418 | 2.1638 | +1.0% | 0.3993 | 0.3800 | -4.8% |
| `m2` — ALZ level 2 | 2.4705 | 2.4719 | +0.1% | 0.3931 | 0.3761 | -4.3% |
| `m3` — ALZ level 3 | 2.6435 | 2.6631 | +0.7% | 0.3857 | 0.3654 | -5.3% |
| `m3-32m-mozilla` — ALZ level 3, 32 MiB, full Mozilla | 17.7077 | 18.3945 | +3.9% | 1.3486 | 1.3016 | -3.5% |

The final row uses the larger input and different settings, so its absolute times are not comparable with the other rows.

## Archive sizes and process memory

Archive sizes include container overhead and are equal between builds. Memory figures are the median of per-process peak resident memory, not an allocation limit or combined system memory.

| Mode / workload | Archive MiB, both | Input retained | Compression RSS MiB, C / Rust | Extraction RSS MiB, C / Rust |
| --- | ---: | ---: | ---: | ---: |
| `m0` | 12.0002 | 100.00% | 42.16 / 42.03 | 29.61 / 29.52 |
| `mr` | 11.4336 | 95.28% | 53.03 / 52.94 | 29.03 / 28.94 |
| `mw` | 5.3886 | 44.91% | 40.98 / 40.88 | 23.00 / 22.97 |
| `mz` | 4.3482 | 36.23% | 46.66 / 46.92 | 25.98 / 25.98 |
| `mx` | 3.5501 | 29.58% | 98.46 / 99.40 | 54.47 / 54.50 |
| `m1` | 3.9712 | 33.09% | 140.50 / 139.09 | 25.70 / 25.77 |
| `m2` | 3.9239 | 32.70% | 140.40 / 139.41 | 25.66 / 25.72 |
| `m3` | 3.8997 | 32.50% | 128.80 / 126.91 | 25.62 / 25.69 |
| `m3-32m-mozilla` | 13.7971 | 28.25% | 619.60 / 622.48 | 100.39 / 100.44 |

## Timing uncertainty

These are descriptive 95% paired bootstrap intervals for the ratio of median C/Rust wall times. A ratio above 1 favors Rust. Six pairs provide limited coverage, and the intervals do not capture all machine-level systematic variation.

| Mode / workload | Compression C/Rust ratio [interval] | Extraction C/Rust ratio [interval] |
| --- | ---: | ---: |
| `m0` | 1.008 [0.947, 1.075] | 0.936 [0.809, 1.257] |
| `mr` | 0.638 [0.629, 0.658] | 0.534 [0.490, 0.605] |
| `mw` | 1.013 [0.982, 1.019] | 0.987 [0.953, 0.998] |
| `mz` | 0.963 [0.942, 0.993] | 0.994 [0.982, 1.011] |
| `mx` | 0.948 [0.871, 0.978] | 0.919 [0.845, 0.993] |
| `m1` | 0.990 [0.929, 1.038] | 1.051 [1.015, 1.068] |
| `m2` | 0.999 [0.956, 1.066] | 1.045 [1.041, 1.049] |
| `m3` | 0.993 [0.958, 1.086] | 1.056 [1.041, 1.062] |
| `m3-32m-mozilla` | 0.963 [0.882, 0.982] | 1.036 [1.001, 1.060] |

## Reproduction and evidence

[Raw measurements and command lines](c-vs-rust-performance-2026-11-20.json) include all measured and warm-up runs, wall/CPU time, RSS, source hashes, binary hashes and normalized archive hashes. The [benchmark runner](../../bench/compare_native.py) and [benchmark guide](../../bench/README.md) reproduce the procedure using a new output directory.

Platform: `macOS-27.2.1-arm64-arm-64bit`. Python: `3.9.6`.

| Binary | File bytes | SHA-256 |
| --- | ---: | --- |
| c | 763480 | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| rust | 1118752 | `5da55083b03b56182c83cb1a539771654dd5189a477f115ae728e455ce87195e` |

Binary sizes are the actual files as built, without additional stripping. They do not describe resident memory. This benchmark does not include legacy 0.4 decoding, the full app bundle, metadata preservation, Windows/Linux execution, encrypted archives, or all Silesia files at full size.
