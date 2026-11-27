# Legacy/NEON task 29 — Pre-merge acceptance after tasks 1–4

Date: 2026-11-26. The accepted task-4 executable is unchanged. This checkpoint
runs the final comparison and documentation gates early at the user's request;
**tasks 5–28 remain pending**. No further codec experiment, commit, merge or push
is part of this checkpoint. GitHub Actions remain disabled.

## Acceptance and scope

- **741 frozen artifacts audited; 731/731 modern parity cases passed.** Only
  creation time and its dependent header checksum are normalized. Payload bytes
  remain exact. Every case tests and extracts reference and candidate archives:
  1,462 archive tests and 1,462 independent extracted-tree checks.
- **219/219 original legacy archives passed `t` and `x`** with the final binary:
  48 UHA02, 68 UHA03, 103 UHA04. Six existing task-3 derived run controls also
  passed, separately; they do not increase original-produced fixture coverage.
- **223 debug and 223 release workspace tests passed**, with all features and
  locked dependencies. Formatting, all-target/all-feature Clippy with warnings
  denied, and whitespace checks passed.
- Cargo manifests/lockfile, workflows, platform safety boundaries and all
  unrelated production sources are unchanged from this campaign's start. The
  core still forbids unsafe code. Tasks 1–4 add no dependencies, FFI, mutable
  globals, profiling instrumentation or explicit SIMD/runtime dispatch.
  Independent frozen scalar/model oracles run in both test profiles; there is
  no new accelerated/fallback dispatch pair requiring separate execution.

All production sources also match the accepted task-4 manifest. This acceptance
required no production fixes. Original UHA03 methods 78/79 remain without valid
independent fixtures; method 80/SFX derived checks do not close that gap. Native
runtime/performance acceptance covers macOS ARM64 only. Other platform backends,
large raw output-slice limits and format limits remain as previously documented.

## Executables, host and source identity

Native Apple M3 Max, macOS 27.2.1 ARM64; Rust 1.98.1 / LLVM 22.1.8. Ordinary portable
release, thin LTO, one codegen unit; no native-CPU flags or PGO. Frozen C is the
C-stage commit 4170fe74aac125a89a0fbc55846a04c774248175, Apple Clang 21.0.0,
`-O3 -fno-strict-aliasing`. Newer C is independently pinned upstream
`dde87c26501855069580ea44359b00519f9e4eaf`, also Apple Clang 21.0.0,
`-O3 -std=c99 -fno-strict-aliasing
-DNDEBUG`; all 134 retained source hashes were checked again. Neither C binary
was modified. Both are native ARM64; this is not a Windows/Rosetta comparison.

The campaign-start Rust binary is the previous codec campaign's final build,
which already supports all 219 legacy originals. It is **not** that earlier
campaign's initial Rust executable. Git HEAD alone cannot identify this dirty
checkout: full source manifests, patch/index snapshots and binary hashes are
retained in the [structured evidence](legacy-neon-29.json) and local checkpoint.

| Executable | SHA-256 |
| --- | --- |
| Starting Rust | `6bb7c77e4b21380054f969ef29d1fff9d9a5274a6e7a4563a7b43793b5c95597` |
| Frozen C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| Final Rust | `28f77466d11ec29efc81b3469b116b9d4dc190f05d1ac7b5d7af22f0e9a11064` |
| Newer C | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` |

## Measurement contract and reference limitations

One excluded warmup per binary/operation, then eight alternating measured pairs.
All timing runs are serial; no overlapping builds, tests or profilers. CLI startup,
archive I/O and filesystem writes are included. Cleanup and SHA-256 checks happen
outside each timed child. `wait4` records wall, user/system/total CPU and peak RSS
(in bytes on macOS). Caches are warm, with no CPU pinning, cache flush or fsync.
Small differences around 1–2% and noisy tiny cases remain provisional. Min/max
and every raw sample are retained; no global average hides adverse inputs.

**Throughput ratio = reference time / Rust time.** Above 1 favors Rust.
**Time reduction  = 100 × (1−Rust time/reference time).** A 2× throughput ratio means
50% less time, not 100% less time. MiB/s uses uncompressed input bytes. Peak RSS
is whole-process memory, not a codec allocation measurement.

Every timed compressed archive matches its preflight normalized hash and size.
Preflight independently verifies frozen-output expectations, self-test/extraction,
and final-Rust cross-extraction. Every timed extraction matches the independent
path/size/SHA tree (legacy manifests supply independent path/SHA expectations).
Modern extraction uses the same valid frozen-C archive for both executables.
Starting/final Rust match frozen C's normalized bytes on all 33 workloads.

Newer C accepts no `--metadata=off` switch: only that unsupported option is omitted
for it; all codec, path, password and input options remain equivalent. Its valid
outputs have different normalized bytes, with some size differences, so newer-C
encoding is a separate implementation comparison, not a same-bitstream or equal-compression-ratio claim.
Its 8 LZ78 encoder cases round-trip in newer C but fail cross-decoding in accepted
Rust; 7 also fail decoding the frozen interoperable archive. Those 15 directions
receive **no speed claim**. The tiny LZ78 decoder direction alone passes.

The initial unsupported-switch probes and a harness-only omitted-password probe
are preserved. Correcting the runner and rerunning affected preflights resolved
those setup errors; no codec/source change was made. Actual LZ78 failures remain.

| Newer-C workload | Compression gate | Frozen-archive extraction gate |
| --- | --- | --- |
| standard/mw | EXCLUDED | EXCLUDED |
| lz78/mw-dickens | EXCLUDED | EXCLUDED |
| lz78/mw-mozilla | EXCLUDED | EXCLUDED |
| lz78/mw-mr | EXCLUDED | EXCLUDED |
| lz78/mw-x-ray | EXCLUDED | EXCLUDED |
| lz78/mw-tiny | EXCLUDED | pass |
| lz78/mw-prune | EXCLUDED | EXCLUDED |
| transforms/lz78-filtered | EXCLUDED | EXCLUDED |

Newer C also maps paths incorrectly for12 UHA02 EXE/MED originals. Its `t` succeeds
and file-content hash multisets match, but its filesystem trees do not. Exclude
those 12 newer-C `x` comparisons. Separate `t` (decode+CRC without filesystem writes)
comparisons against newer C and starting Rust remain explicitly labeled below.
Frozen C supports UHA04 only among these legacy versions; no UHA02/03 speed claim
uses it. Final Rust preserves the independently correct paths.

The fresh run contains **759 comparisons, 12,144 measured process samples and 1,518 excluded warmups**: 183 modern, 553 original-legacy (529 `x`, 24 `t`), 12 derived-control `x` comparisons, and 11 targeted confirmations (7 modern, 4 legacy).

## Modern modes and controls

The standard mixed workload contains one-MiB prefixes of all 12 Silesia files:
12 MiB total, solid. The larger ALZ-best control uses the full 51,220,480-byte Mozilla
file and a32 MiB dictionary/block. An additional 24 controls cover text, medical,
image and binary input; LZ78 tiny/dictionary pruning; RLE literal/run/escape/short
runs;128 MiB STORE and1,024 small files; plain/multimedia/password/header-encrypted
transforms. Exact flags, input hashes, expected archive hashes and commands are
in the structured evidence. All 33 workloads cover compression and extraction.

### Standard modes versus Starting Rust

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 13.32 → 13.58 | 0.98× | 13.31 → 13.57 | 0.98× |
| `-mr` | 18.19 → 18.36 | 0.99× | 23.96 → 25.20 | 0.95× |
| `-mw` | 200.62 → 200.06 | 1.00× | 123.77 → 123.30 | 1.00× |
| `-mz` | 304.95 → 306.97 | 0.99× | 508.61 → 510.27 | 1.00× |
| `-mx` | 2,636.91 → 2,667.64 | 0.99× | 2,277.08 → 2,379.49 | 0.96× |
| `-m1` | 1,903.32 → 1,892.12 | 1.01× | 373.42 → 364.65 | 1.02× |
| `-m2` | 2,005.93 → 2,016.45 | 0.99× | 351.35 → 347.28 | 1.01× |
| `-m3` | 2,346.95 → 2,346.14 | 1.00× | 347.28 → 347.10 | 1.00× |

### Standard modes versus Frozen C

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 13.55 → 13.06 | 1.04× | 12.67 → 13.08 | 0.97× |
| `-mr` | 39.49 → 18.54 | 2.13× | 23.89 → 19.88 | 1.20× |
| `-mw` | 310.16 → 199.69 | 1.55× | 130.64 → 130.87 | 1.00× |
| `-mz` | 480.99 → 309.25 | 1.56× | 497.94 → 540.08 | 0.92× |
| `-mx` | 5,503.77 → 2,857.78 | 1.93× | 2,268.93 → 2,007.94 | 1.13× |
| `-m1` | 1,944.66 → 1,716.92 | 1.13× | 386.59 → 353.31 | 1.09× |
| `-m2` | 2,258.03 → 2,011.70 | 1.12× | 388.02 → 347.27 | 1.12× |
| `-m3` | 2,636.99 → 2,347.73 | 1.12× | 408.67 → 362.29 | 1.13× |

### Standard modes versus Newer C

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 16.82 → 18.97 | 0.89× | 19.84 → 22.13 | 0.90× |
| `-mr` | 31.36 → 18.97 | 1.65× | 19.73 → 17.00 | 1.16× |
| `-mw` | Excluded: C failed | — | Excluded: C failed | — |
| `-mz` | 473.14 → 305.44 | 1.55× | 489.92 → 500.92 | 0.98× |
| `-mx` | 3,311.45 → 2,851.96 | 1.16× | 2,431.93 → 2,308.51 | 1.05× |
| `-m1` | 1,847.45 → 1,670.73 | 1.11× | 383.74 → 353.15 | 1.09× |
| `-m2` | 2,157.84 → 2,010.85 | 1.07× | 385.28 → 346.13 | 1.11× |
| `-m3` | 2,820.60 → 2,703.99 | 1.04× | 400.29 → 362.17 | 1.11× |

### Every modern workload, with CPU, memory and size

B means the named baseline, R final Rust. Compression archive sizes are B / R.
Extraction rows list the single shared frozen-archive size, not the output of
a different or failed encoder; both commands consume that same archive.
Positive time reductions favor Rust; negative values are regressions. Full
measurement ranges and pairing order are in JSON.

#### Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| standard/m0 | compress | 12,582,912 | 12,583,106 / 12,583,106 | 13.319 / 13.576 | -1.9% | 0.981× | 883.92 | 11.073 / 11.159 | 30.109 / 30.125 |
| standard/m0 | extract | 12,582,912 | 12,583,106 | 13.313 / 13.566 | -1.9% | 0.981× | 884.55 | 11.404 / 11.563 | 18.000 / 18.000 |
| standard/mr | compress | 12,582,912 | 11,989,041 / 11,989,041 | 18.190 / 18.356 | -0.9% | 0.991× | 653.72 | 15.865 / 15.936 | 41.562 / 41.578 |
| standard/mr | extract | 12,582,912 | 11,989,041 | 23.963 / 25.198 | -5.2% | 0.951× | 476.22 | 15.173 / 15.142 | 29.438 / 29.453 |
| standard/mw | compress | 12,582,912 | 5,650,362 / 5,650,362 | 200.618 / 200.063 | +0.3% | 1.003× | 59.98 | 198.392 / 198.002 | 35.609 / 35.625 |
| standard/mw | extract | 12,582,912 | 5,650,362 | 123.767 / 123.300 | +0.4% | 1.004× | 97.32 | 121.832 / 121.294 | 23.422 / 23.422 |
| standard/mz | compress | 12,582,912 | 4,559,392 / 4,559,392 | 304.950 / 306.975 | -0.7% | 0.993× | 39.09 | 302.514 / 304.740 | 41.078 / 41.094 |
| standard/mz | extract | 12,582,912 | 4,559,392 | 508.612 / 510.268 | -0.3% | 0.997× | 23.52 | 506.107 / 505.337 | 26.391 / 26.391 |
| standard/mx | compress | 12,582,912 | 3,722,562 / 3,722,562 | 2636.912 / 2667.639 | -1.2% | 0.988× | 4.50 | 2631.754 / 2662.553 | 83.797 / 82.633 |
| standard/mx | extract | 12,582,912 | 3,722,562 | 2277.081 / 2379.489 | -4.5% | 0.957× | 5.04 | 2272.678 / 2375.099 | 54.930 / 54.898 |
| standard/m1 | compress | 12,582,912 | 4,164,105 / 4,164,105 | 1903.324 / 1892.117 | +0.6% | 1.006× | 6.34 | 1898.100 / 1885.841 | 85.867 / 85.000 |
| standard/m1 | extract | 12,582,912 | 4,164,105 | 373.416 / 364.647 | +2.3% | 1.024× | 32.91 | 370.776 / 362.116 | 26.141 / 26.156 |
| standard/m2 | compress | 12,582,912 | 4,114,519 / 4,114,519 | 2005.931 / 2016.454 | -0.5% | 0.995× | 5.95 | 2003.211 / 2014.063 | 84.922 / 84.953 |
| standard/m2 | extract | 12,582,912 | 4,114,519 | 351.353 / 347.276 | +1.2% | 1.012× | 34.55 | 348.982 / 345.149 | 26.094 / 26.109 |
| standard/m3 | compress | 12,582,912 | 4,089,113 / 4,089,113 | 2346.951 / 2346.144 | +0.0% | 1.000× | 5.11 | 2344.443 / 2343.740 | 75.258 / 72.891 |
| standard/m3 | extract | 12,582,912 | 4,089,113 | 347.276 / 347.098 | +0.1% | 1.001× | 34.57 | 345.237 / 345.130 | 26.062 / 26.078 |
| standard/m3-32m-mozilla | compress | 51,220,480 | 14,467,287 / 14,467,287 | 14992.089 / 14988.419 | +0.0% | 1.000× | 3.26 | 14986.200 / 14979.167 | 408.344 / 408.742 |
| standard/m3-32m-mozilla | extract | 51,220,480 | 14,467,287 | 1167.485 / 1156.775 | +0.9% | 1.009× | 42.23 | 1155.384 / 1151.114 | 100.781 / 100.797 |
| ppm/mx-dickens | compress | 1,048,576 | 243,102 / 243,102 | 167.232 / 167.212 | +0.0% | 1.000× | 5.98 | 165.213 / 164.746 | 26.234 / 26.242 |
| ppm/mx-dickens | extract | 1,048,576 | 243,102 | 154.152 / 154.537 | -0.2% | 0.998× | 6.47 | 152.317 / 152.554 | 23.469 / 23.469 |
| ppm/mx-mozilla | compress | 1,048,576 | 637,318 / 637,318 | 250.919 / 250.356 | +0.2% | 1.002× | 3.99 | 248.699 / 248.261 | 34.055 / 34.047 |
| ppm/mx-mozilla | extract | 1,048,576 | 637,318 | 180.898 / 180.985 | -0.0% | 1.000× | 5.53 | 178.806 / 178.897 | 28.016 / 28.000 |
| ppm/mx-mr | compress | 1,048,576 | 206,021 / 206,021 | 219.834 / 220.865 | -0.5% | 0.995× | 4.53 | 217.581 / 218.780 | 30.578 / 30.578 |
| ppm/mx-mr | extract | 1,048,576 | 206,021 | 167.494 / 168.008 | -0.3% | 0.997× | 5.95 | 165.440 / 165.856 | 27.484 / 27.469 |
| ppm/mx-x-ray | compress | 1,048,576 | 468,310 / 468,310 | 312.660 / 311.332 | +0.4% | 1.004× | 3.21 | 310.424 / 309.212 | 30.562 / 30.578 |
| ppm/mx-x-ray | extract | 1,048,576 | 468,310 | 250.047 / 251.382 | -0.5% | 0.995× | 3.98 | 247.936 / 249.112 | 27.750 / 27.734 |
| lz78/mw-dickens | compress | 1,048,576 | 398,644 / 398,644 | 21.833 / 21.944 | -0.5% | 0.995× | 45.57 | 20.259 / 20.326 | 8.422 / 8.422 |
| lz78/mw-dickens | extract | 1,048,576 | 398,644 | 14.662 / 14.670 | -0.1% | 0.999× | 68.16 | 13.053 / 13.080 | 6.336 / 6.344 |
| lz78/mw-mozilla | compress | 1,048,576 | 766,912 / 766,912 | 15.209 / 15.149 | +0.4% | 1.004× | 66.01 | 13.556 / 13.549 | 8.266 / 8.266 |
| lz78/mw-mozilla | extract | 1,048,576 | 766,912 | 11.398 / 11.398 | -0.0% | 1.000× | 87.73 | 9.623 / 9.681 | 6.703 / 6.703 |
| lz78/mw-mr | compress | 1,048,576 | 334,230 / 334,230 | 18.517 / 18.353 | +0.9% | 1.009× | 54.49 | 16.945 / 16.817 | 8.359 / 8.359 |
| lz78/mw-mr | extract | 1,048,576 | 334,230 | 10.624 / 10.393 | +2.2% | 1.022× | 96.22 | 8.765 / 8.728 | 6.266 / 6.281 |
| lz78/mw-x-ray | compress | 1,048,576 | 782,618 / 782,618 | 29.069 / 29.089 | -0.1% | 0.999× | 34.38 | 27.336 / 27.157 | 8.281 / 8.281 |
| lz78/mw-x-ray | extract | 1,048,576 | 782,618 | 13.215 / 13.372 | -1.2% | 0.988× | 74.78 | 11.678 / 11.745 | 6.711 / 6.719 |
| lz78/mw-tiny | compress | 1 | 73 / 73 | 3.834 / 3.833 | +0.0% | 1.000× | 0.00 | 2.385 / 2.409 | 5.953 / 5.969 |
| lz78/mw-tiny | extract | 1 | 73 | 3.879 / 3.916 | -1.0% | 0.991× | 0.00 | 2.454 / 2.393 | 5.938 / 5.953 |
| lz78/mw-prune | compress | 1,048,576 | 424,743 / 424,743 | 21.520 / 21.536 | -0.1% | 0.999× | 46.43 | 19.833 / 19.891 | 8.438 / 8.438 |
| lz78/mw-prune | extract | 1,048,576 | 424,743 | 10.766 / 10.697 | +0.6% | 1.006× | 93.48 | 9.269 / 9.201 | 6.344 / 6.359 |
| rle/mr-dickens | compress | 1,048,576 | 1,048,347 / 1,048,347 | 4.753 / 4.726 | +0.6% | 1.006× | 211.59 | 3.183 / 3.134 | 8.531 / 8.547 |
| rle/mr-dickens | extract | 1,048,576 | 1,048,347 | 4.555 / 4.545 | +0.2% | 1.002× | 220.04 | 3.017 / 2.971 | 6.922 / 6.953 |
| rle/mr-mozilla | compress | 1,048,576 | 928,594 / 928,594 | 5.017 / 5.063 | -0.9% | 0.991× | 197.51 | 3.464 / 3.477 | 8.422 / 8.438 |
| rle/mr-mozilla | extract | 1,048,576 | 928,594 | 4.928 / 4.830 | +2.0% | 1.020× | 207.06 | 3.309 / 3.193 | 6.812 / 6.844 |
| rle/mr-literals | compress | 16,777,216 | 16,777,291 / 16,777,291 | 17.832 / 17.958 | -0.7% | 0.993× | 890.97 | 15.065 / 15.047 | 53.984 / 54.000 |
| rle/mr-literals | extract | 16,777,216 | 16,777,291 | 18.928 / 19.264 | -1.8% | 0.983× | 830.55 | 13.313 / 13.371 | 37.953 / 37.984 |
| rle/mr-runs | compress | 16,777,216 | 1,356 / 1,356 | 18.797 / 19.529 | -3.9% | 0.962× | 819.27 | 16.723 / 17.408 | 37.984 / 38.000 |
| rle/mr-runs | extract | 16,777,216 | 1,356 | 12.712 / 16.547 | -30.2% | 0.768× | 966.92 | 9.554 / 9.635 | 21.938 / 21.969 |
| rle/mr-escapes | compress | 16,777,216 | 33,554,506 / 33,554,506 | 78.717 / 73.364 | +6.8% | 1.073× | 218.09 | 55.046 / 55.140 | 69.984 / 70.000 |
| rle/mr-escapes | extract | 16,777,216 | 33,554,506 | 35.441 / 35.510 | -0.2% | 0.998× | 450.57 | 32.798 / 32.812 | 53.953 / 53.984 |
| rle/mr-short-runs | compress | 16,777,216 | 12,582,989 / 12,582,989 | 29.528 / 30.658 | -3.8% | 0.963× | 521.88 | 26.910 / 27.409 | 49.984 / 50.000 |
| rle/mr-short-runs | extract | 16,777,216 | 12,582,989 | 28.191 / 28.177 | +0.0% | 1.000× | 567.84 | 25.582 / 25.642 | 33.953 / 33.984 |
| store/m0-large | compress | 134,217,728 | 134,217,801 / 134,217,801 | 92.818 / 93.351 | -0.6% | 0.994× | 1371.17 | 84.959 / 84.985 | 261.953 / 261.969 |
| store/m0-large | extract | 134,217,728 | 134,217,801 | 82.436 / 83.082 | -0.8% | 0.992× | 1540.64 | 76.252 / 76.009 | 133.938 / 133.953 |
| store/m0-many | compress | 4,194,304 | 4,199,535 / 4,199,535 | 120.524 / 120.225 | +0.2% | 1.002× | 33.27 | 117.942 / 117.929 | 15.391 / 15.406 |
| store/m0-many | extract | 4,194,304 | 4,199,535 | 267.578 / 268.419 | -0.3% | 0.997× | 14.90 | 264.572 / 263.079 | 10.266 / 10.305 |
| transforms/plain | compress | 10,485,775 | 174,434 / 174,434 | 40.375 / 39.795 | +1.4% | 1.015× | 251.29 | 38.164 / 37.645 | 30.734 / 30.734 |
| transforms/plain | extract | 10,485,775 | 174,434 | 45.756 / 45.350 | +0.9% | 1.009× | 220.51 | 43.690 / 43.489 | 20.156 / 20.172 |
| transforms/filtered | compress | 10,485,775 | 199,905 / 199,905 | 49.079 / 49.060 | +0.0% | 1.000× | 203.83 | 46.967 / 46.855 | 30.766 / 30.766 |
| transforms/filtered | extract | 10,485,775 | 199,905 | 54.490 / 54.412 | +0.1% | 1.001× | 183.78 | 52.407 / 52.523 | 20.188 / 20.203 |
| transforms/payload | compress | 10,485,775 | 199,905 / 199,905 | 49.099 / 49.089 | +0.0% | 1.000× | 203.71 | 46.876 / 46.876 | 30.766 / 30.766 |
| transforms/payload | extract | 10,485,775 | 199,905 | 54.585 / 54.432 | +0.3% | 1.003× | 183.72 | 52.507 / 52.436 | 20.188 / 20.203 |
| transforms/headers | compress | 10,485,775 | 199,905 / 199,905 | 49.445 / 50.233 | -1.6% | 0.984× | 199.07 | 47.188 / 47.861 | 30.750 / 30.766 |
| transforms/headers | extract | 10,485,775 | 199,905 | 54.316 / 54.485 | -0.3% | 0.997× | 183.54 | 52.297 / 52.384 | 20.188 / 20.203 |
| transforms/ppm-filtered | compress | 10,485,775 | 111,787 / 111,787 | 328.120 / 327.546 | +0.2% | 1.002× | 30.53 | 325.490 / 325.088 | 69.461 / 69.453 |
| transforms/ppm-filtered | extract | 10,485,775 | 111,787 | 186.534 / 186.264 | +0.1% | 1.001× | 53.69 | 183.972 / 183.903 | 47.422 / 47.422 |
| transforms/lz78-filtered | compress | 10,485,775 | 11,142,338 / 11,142,338 | 140.440 / 141.682 | -0.9% | 0.991× | 70.58 | 137.490 / 138.833 | 36.906 / 36.906 |
| transforms/lz78-filtered | extract | 10,485,775 | 11,142,338 | 91.367 / 91.553 | -0.2% | 0.998× | 109.23 | 89.096 / 89.376 | 26.641 / 26.656 |

#### Frozen C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| standard/m0 | compress | 12,582,912 | 12,583,106 / 12,583,106 | 13.548 / 13.064 | +3.6% | 1.037× | 918.56 | 11.119 / 10.660 | 42.172 / 30.125 |
| standard/m0 | extract | 12,582,912 | 12,583,106 | 12.671 / 13.081 | -3.2% | 0.969× | 917.38 | 10.704 / 11.156 | 29.625 / 18.000 |
| standard/mr | compress | 12,582,912 | 11,989,041 / 11,989,041 | 39.490 / 18.539 | +53.1% | 2.130× | 647.30 | 35.574 / 16.020 | 53.047 / 41.578 |
| standard/mr | extract | 12,582,912 | 11,989,041 | 23.887 / 19.879 | +16.8% | 1.202× | 603.66 | 18.122 / 14.777 | 29.047 / 29.453 |
| standard/mw | compress | 12,582,912 | 5,650,362 / 5,650,362 | 310.162 / 199.688 | +35.6% | 1.553× | 60.09 | 307.712 / 197.562 | 41.000 / 35.625 |
| standard/mw | extract | 12,582,912 | 5,650,362 | 130.638 / 130.866 | -0.2% | 0.998× | 91.70 | 126.931 / 127.171 | 23.078 / 23.445 |
| standard/mz | compress | 12,582,912 | 4,559,392 / 4,559,392 | 480.989 / 309.250 | +35.7% | 1.555× | 38.80 | 478.736 / 306.661 | 45.039 / 41.094 |
| standard/mz | extract | 12,582,912 | 4,559,392 | 497.935 / 540.079 | -8.5% | 0.922× | 22.22 | 495.220 / 535.882 | 26.000 / 26.438 |
| standard/mx | compress | 12,582,912 | 3,722,562 / 3,722,562 | 5503.773 / 2857.784 | +48.1% | 1.926× | 4.20 | 5490.735 / 2853.088 | 98.008 / 82.281 |
| standard/mx | extract | 12,582,912 | 3,722,562 | 2268.933 / 2007.944 | +11.5% | 1.130× | 5.98 | 2263.267 / 2005.651 | 54.469 / 54.906 |
| standard/m1 | compress | 12,582,912 | 4,164,105 / 4,164,105 | 1944.665 / 1716.923 | +11.7% | 1.133× | 6.99 | 1940.371 / 1711.048 | 139.250 / 85.000 |
| standard/m1 | extract | 12,582,912 | 4,164,105 | 386.588 / 353.313 | +8.6% | 1.094× | 33.96 | 384.339 / 351.352 | 25.719 / 26.156 |
| standard/m2 | compress | 12,582,912 | 4,114,519 / 4,114,519 | 2258.031 / 2011.696 | +10.9% | 1.122× | 5.97 | 2253.578 / 2009.061 | 138.922 / 84.953 |
| standard/m2 | extract | 12,582,912 | 4,114,519 | 388.016 / 347.269 | +10.5% | 1.117× | 34.56 | 385.664 / 345.096 | 25.672 / 26.109 |
| standard/m3 | compress | 12,582,912 | 4,089,113 / 4,089,113 | 2636.985 / 2347.730 | +11.0% | 1.123× | 5.11 | 2633.859 / 2345.502 | 127.859 / 72.922 |
| standard/m3 | extract | 12,582,912 | 4,089,113 | 408.667 / 362.286 | +11.3% | 1.128× | 33.12 | 405.109 / 359.532 | 25.703 / 26.094 |
| standard/m3-32m-mozilla | compress | 51,220,480 | 14,467,287 / 14,467,287 | 17865.579 / 17765.916 | +0.6% | 1.006× | 2.75 | 17848.441 / 17719.949 | 621.602 / 409.047 |
| standard/m3-32m-mozilla | extract | 51,220,480 | 14,467,287 | 1300.607 / 1155.409 | +11.2% | 1.126× | 42.28 | 1295.312 / 1150.988 | 100.391 / 100.797 |
| ppm/mx-dickens | compress | 1,048,576 | 243,102 / 243,102 | 279.146 / 166.917 | +40.2% | 1.672× | 5.99 | 277.161 / 164.876 | 25.875 / 26.234 |
| ppm/mx-dickens | extract | 1,048,576 | 243,102 | 137.593 / 155.349 | -12.9% | 0.886× | 6.44 | 135.724 / 153.429 | 21.797 / 23.469 |
| ppm/mx-mozilla | compress | 1,048,576 | 637,318 / 637,318 | 549.714 / 250.338 | +54.5% | 2.196× | 3.99 | 547.371 / 248.055 | 32.430 / 34.047 |
| ppm/mx-mozilla | extract | 1,048,576 | 637,318 | 240.221 / 182.083 | +24.2% | 1.319× | 5.49 | 238.275 / 179.855 | 25.219 / 28.000 |
| ppm/mx-mr | compress | 1,048,576 | 206,021 / 206,021 | 367.754 / 218.600 | +40.6% | 1.682× | 4.57 | 365.705 / 216.546 | 31.875 / 30.578 |
| ppm/mx-mr | extract | 1,048,576 | 206,021 | 159.416 / 167.256 | -4.9% | 0.953× | 5.98 | 157.531 / 165.202 | 24.672 / 27.469 |
| ppm/mx-x-ray | compress | 1,048,576 | 468,310 / 468,310 | 612.426 / 312.484 | +49.0% | 1.960× | 3.20 | 610.074 / 310.287 | 31.859 / 30.562 |
| ppm/mx-x-ray | extract | 1,048,576 | 468,310 | 275.211 / 249.715 | +9.3% | 1.102× | 4.00 | 273.267 / 247.661 | 23.969 / 27.734 |
| lz78/mw-dickens | compress | 1,048,576 | 398,644 / 398,644 | 25.261 / 21.843 | +13.5% | 1.156× | 45.78 | 23.618 / 20.242 | 7.984 / 8.422 |
| lz78/mw-dickens | extract | 1,048,576 | 398,644 | 14.821 / 14.628 | +1.3% | 1.013× | 68.36 | 13.212 / 12.972 | 5.969 / 6.344 |
| lz78/mw-mozilla | compress | 1,048,576 | 766,912 / 766,912 | 17.262 / 15.522 | +10.1% | 1.112× | 64.42 | 15.538 / 13.674 | 7.812 / 8.266 |
| lz78/mw-mozilla | extract | 1,048,576 | 766,912 | 10.486 / 11.549 | -10.1% | 0.908× | 86.59 | 8.809 / 9.696 | 6.328 / 6.703 |
| lz78/mw-mr | compress | 1,048,576 | 334,230 / 334,230 | 27.429 / 18.463 | +32.7% | 1.486× | 54.16 | 25.823 / 16.945 | 7.922 / 8.359 |
| lz78/mw-mr | extract | 1,048,576 | 334,230 | 10.683 / 11.156 | -4.4% | 0.958× | 89.64 | 9.073 / 9.094 | 5.906 / 6.281 |
| lz78/mw-x-ray | compress | 1,048,576 | 782,618 / 782,618 | 47.187 / 28.475 | +39.7% | 1.657× | 35.12 | 45.540 / 26.782 | 7.828 / 8.281 |
| lz78/mw-x-ray | extract | 1,048,576 | 782,618 | 13.274 / 13.335 | -0.5% | 0.995× | 74.99 | 11.636 / 11.744 | 6.344 / 6.719 |
| lz78/mw-tiny | compress | 1 | 73 / 73 | 3.857 / 3.920 | -1.6% | 0.984× | 0.00 | 2.406 / 2.415 | 5.984 / 5.969 |
| lz78/mw-tiny | extract | 1 | 73 | 3.926 / 3.945 | -0.5% | 0.995× | 0.00 | 2.421 / 2.478 | 5.578 / 5.953 |
| lz78/mw-prune | compress | 1,048,576 | 424,743 / 424,743 | 23.938 / 21.513 | +10.1% | 1.113× | 46.48 | 22.309 / 19.854 | 8.000 / 8.438 |
| lz78/mw-prune | extract | 1,048,576 | 424,743 | 10.817 / 10.694 | +1.1% | 1.011× | 93.51 | 9.261 / 9.166 | 5.984 / 6.359 |
| rle/mr-dickens | compress | 1,048,576 | 1,048,347 / 1,048,347 | 6.597 / 4.788 | +27.4% | 1.378× | 208.83 | 4.994 / 3.141 | 9.594 / 8.547 |
| rle/mr-dickens | extract | 1,048,576 | 1,048,347 | 5.024 / 4.671 | +7.0% | 1.076× | 214.11 | 3.436 / 3.069 | 6.578 / 6.953 |
| rle/mr-mozilla | compress | 1,048,576 | 928,594 / 928,594 | 6.482 / 5.106 | +21.2% | 1.269× | 195.83 | 4.828 / 3.498 | 8.484 / 8.438 |
| rle/mr-mozilla | extract | 1,048,576 | 928,594 | 5.233 / 4.931 | +5.8% | 1.061× | 202.80 | 3.546 / 3.255 | 6.469 / 6.844 |
| rle/mr-literals | compress | 16,777,216 | 16,777,291 / 16,777,291 | 68.610 / 47.595 | +30.6% | 1.442× | 336.17 | 44.405 / 15.317 | 70.047 / 54.000 |
| rle/mr-literals | extract | 16,777,216 | 16,777,291 | 22.705 / 15.520 | +31.6% | 1.463× | 1030.96 | 19.992 / 12.870 | 37.609 / 37.984 |
| rle/mr-runs | compress | 16,777,216 | 1,356 / 1,356 | 18.053 / 18.468 | -2.3% | 0.978× | 866.38 | 16.008 / 16.393 | 38.047 / 38.000 |
| rle/mr-runs | extract | 16,777,216 | 1,356 | 14.884 / 12.430 | +16.5% | 1.197× | 1287.21 | 9.563 / 9.709 | 21.578 / 21.969 |
| rle/mr-escapes | compress | 16,777,216 | 33,554,506 / 33,554,506 | 75.262 / 80.189 | -6.5% | 0.939× | 199.53 | 50.332 / 55.508 | 102.047 / 70.000 |
| rle/mr-escapes | extract | 16,777,216 | 33,554,506 | 28.790 / 35.503 | -23.3% | 0.811× | 450.66 | 26.106 / 32.825 | 53.609 / 53.984 |
| rle/mr-short-runs | compress | 16,777,216 | 12,582,989 / 12,582,989 | 29.813 / 30.407 | -2.0% | 0.980× | 526.20 | 26.973 / 27.819 | 62.047 / 50.000 |
| rle/mr-short-runs | extract | 16,777,216 | 12,582,989 | 28.228 / 28.392 | -0.6% | 0.994× | 563.54 | 25.284 / 25.676 | 33.609 / 33.984 |
| store/m0-large | compress | 134,217,728 | 134,217,801 / 134,217,801 | 91.637 / 92.545 | -1.0% | 0.990× | 1383.11 | 81.736 / 84.285 | 390.031 / 261.969 |
| store/m0-large | extract | 134,217,728 | 134,217,801 | 81.750 / 81.726 | +0.0% | 1.000× | 1566.21 | 73.958 / 75.273 | 261.609 / 133.953 |
| store/m0-many | compress | 4,194,304 | 4,199,535 / 4,199,535 | 121.950 / 120.602 | +1.1% | 1.011× | 33.17 | 119.491 / 118.388 | 18.773 / 15.422 |
| store/m0-many | extract | 4,194,304 | 4,199,535 | 202.471 / 269.869 | -33.3% | 0.750× | 14.82 | 194.331 / 265.426 | 13.750 / 10.305 |
| transforms/plain | compress | 10,485,775 | 174,434 / 174,434 | 67.378 / 39.699 | +41.1% | 1.697× | 251.89 | 65.167 / 37.525 | 30.297 / 30.734 |
| transforms/plain | extract | 10,485,775 | 174,434 | 58.413 / 45.392 | +22.3% | 1.287× | 220.30 | 56.387 / 43.214 | 19.812 / 20.172 |
| transforms/filtered | compress | 10,485,775 | 199,905 / 199,905 | 82.651 / 48.919 | +40.8% | 1.690× | 204.42 | 80.442 / 46.727 | 30.328 / 30.766 |
| transforms/filtered | extract | 10,485,775 | 199,905 | 71.044 / 54.660 | +23.1% | 1.300× | 182.95 | 69.017 / 52.472 | 19.844 / 20.203 |
| transforms/payload | compress | 10,485,775 | 199,905 / 199,905 | 82.296 / 48.929 | +40.5% | 1.682× | 204.38 | 80.167 / 46.892 | 30.344 / 30.766 |
| transforms/payload | extract | 10,485,775 | 199,905 | 71.234 / 54.660 | +23.3% | 1.303× | 182.95 | 69.174 / 52.641 | 19.844 / 20.203 |
| transforms/headers | compress | 10,485,775 | 199,905 / 199,905 | 82.396 / 48.975 | +40.6% | 1.682× | 204.19 | 80.063 / 46.849 | 30.328 / 30.766 |
| transforms/headers | extract | 10,485,775 | 199,905 | 70.905 / 54.352 | +23.3% | 1.305× | 183.98 | 69.124 / 52.286 | 19.844 / 20.203 |
| transforms/ppm-filtered | compress | 10,485,775 | 111,787 / 111,787 | 644.724 / 327.900 | +49.1% | 1.966× | 30.50 | 641.188 / 325.457 | 79.578 / 69.461 |
| transforms/ppm-filtered | extract | 10,485,775 | 111,787 | 243.387 / 187.083 | +23.1% | 1.301× | 53.45 | 241.020 / 184.787 | 45.391 / 47.422 |
| transforms/lz78-filtered | compress | 10,485,775 | 11,142,338 / 11,142,338 | 149.256 / 140.957 | +5.6% | 1.059× | 70.94 | 146.271 / 138.028 | 47.570 / 36.906 |
| transforms/lz78-filtered | extract | 10,485,775 | 11,142,338 | 87.000 / 91.208 | -4.8% | 0.954× | 109.64 | 84.728 / 89.046 | 26.281 / 26.656 |

#### Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| standard/m0 | compress | 12,582,912 | 12,583,106 / 12,583,106 | 16.820 / 18.971 | -12.8% | 0.887× | 632.55 | 9.852 / 10.907 | 42.062 / 30.125 |
| standard/m0 | extract | 12,582,912 | 12,583,106 | 19.843 / 22.135 | -11.5% | 0.896× | 542.14 | 10.410 / 11.638 | 29.562 / 18.000 |
| standard/mr | compress | 12,582,912 | 11,989,041 / 11,989,041 | 31.360 / 18.974 | +39.5% | 1.653× | 632.46 | 28.898 / 16.572 | 52.938 / 41.578 |
| standard/mr | extract | 12,582,912 | 11,989,041 | 19.727 / 16.998 | +13.8% | 1.161× | 705.96 | 17.625 / 14.985 | 28.984 / 29.453 |
| standard/mz | compress | 12,582,912 | 4,559,327 / 4,559,392 | 473.136 / 305.439 | +35.4% | 1.549× | 39.29 | 470.704 / 303.497 | 56.906 / 41.094 |
| standard/mz | extract | 12,582,912 | 4,559,392 | 489.916 / 500.923 | -2.2% | 0.978× | 23.96 | 487.623 / 497.772 | 25.953 / 26.391 |
| standard/mx | compress | 12,582,912 | 3,721,613 / 3,722,562 | 3311.453 / 2851.959 | +13.9% | 1.161× | 4.21 | 3302.130 / 2846.836 | 98.039 / 82.625 |
| standard/mx | extract | 12,582,912 | 3,722,562 | 2431.929 / 2308.509 | +5.1% | 1.053× | 5.20 | 2425.813 / 2301.262 | 54.469 / 54.906 |
| standard/m1 | compress | 12,582,912 | 4,164,105 / 4,164,105 | 1847.449 / 1670.733 | +9.6% | 1.106× | 7.18 | 1844.437 / 1667.900 | 138.891 / 85.000 |
| standard/m1 | extract | 12,582,912 | 4,164,105 | 383.738 / 353.153 | +8.0% | 1.087× | 33.98 | 381.837 / 351.010 | 25.719 / 26.156 |
| standard/m2 | compress | 12,582,912 | 4,114,519 / 4,114,519 | 2157.837 / 2010.849 | +6.8% | 1.073× | 5.97 | 2154.775 / 2008.226 | 140.773 / 84.953 |
| standard/m2 | extract | 12,582,912 | 4,114,519 | 385.278 / 346.130 | +10.2% | 1.113× | 34.67 | 382.879 / 344.176 | 25.672 / 26.109 |
| standard/m3 | compress | 12,582,912 | 4,089,113 / 4,089,113 | 2820.603 / 2703.993 | +4.1% | 1.043× | 4.44 | 2814.514 / 2699.620 | 127.195 / 72.938 |
| standard/m3 | extract | 12,582,912 | 4,089,113 | 400.295 / 362.171 | +9.5% | 1.105× | 33.13 | 397.539 / 359.684 | 25.641 / 26.078 |
| standard/m3-32m-mozilla | compress | 51,220,480 | 14,467,287 / 14,467,287 | 14769.056 / 14428.320 | +2.3% | 1.024× | 3.39 | 14760.538 / 14421.432 | 619.844 / 408.359 |
| standard/m3-32m-mozilla | extract | 51,220,480 | 14,467,287 | 1291.156 / 1159.995 | +10.2% | 1.113× | 42.11 | 1286.759 / 1155.883 | 100.406 / 100.797 |
| ppm/mx-dickens | compress | 1,048,576 | 243,102 / 243,102 | 145.717 / 166.619 | -14.3% | 0.875× | 6.00 | 143.651 / 164.605 | 23.594 / 26.242 |
| ppm/mx-dickens | extract | 1,048,576 | 243,102 | 140.194 / 154.387 | -10.1% | 0.908× | 6.48 | 138.159 / 152.537 | 21.812 / 23.469 |
| ppm/mx-mozilla | compress | 1,048,576 | 637,282 / 637,318 | 324.127 / 250.088 | +22.8% | 1.296× | 4.00 | 321.707 / 247.733 | 27.656 / 34.047 |
| ppm/mx-mozilla | extract | 1,048,576 | 637,318 | 243.943 / 182.989 | +25.0% | 1.333× | 5.46 | 241.591 / 180.110 | 25.250 / 28.000 |
| ppm/mx-mr | compress | 1,048,576 | 206,021 / 206,021 | 215.777 / 219.869 | -1.9% | 0.981× | 4.55 | 213.604 / 217.709 | 29.469 / 30.578 |
| ppm/mx-mr | extract | 1,048,576 | 206,021 | 160.322 / 168.159 | -4.9% | 0.953× | 5.95 | 158.107 / 166.140 | 24.703 / 27.469 |
| ppm/mx-x-ray | compress | 1,048,576 | 468,310 / 468,310 | 348.226 / 314.279 | +9.7% | 1.108× | 3.18 | 346.156 / 312.016 | 28.516 / 30.562 |
| ppm/mx-x-ray | extract | 1,048,576 | 468,310 | 275.015 / 250.645 | +8.9% | 1.097× | 3.99 | 272.840 / 248.496 | 24.000 / 27.734 |
| lz78/mw-tiny | extract | 1 | 73 | 3.750 / 3.949 | -5.3% | 0.949× | 0.00 | 2.223 / 2.423 | 5.578 / 5.953 |
| rle/mr-dickens | compress | 1,048,576 | 1,048,347 / 1,048,347 | 5.831 / 4.800 | +17.7% | 1.215× | 208.34 | 4.181 / 3.140 | 9.594 / 8.547 |
| rle/mr-dickens | extract | 1,048,576 | 1,048,347 | 4.773 / 4.679 | +2.0% | 1.020× | 213.73 | 3.212 / 3.089 | 6.531 / 6.953 |
| rle/mr-mozilla | compress | 1,048,576 | 928,594 / 928,594 | 5.689 / 5.385 | +5.3% | 1.056× | 185.70 | 4.064 / 3.463 | 8.484 / 8.438 |
| rle/mr-mozilla | extract | 1,048,576 | 928,594 | 4.935 / 4.912 | +0.5% | 1.005× | 203.58 | 3.331 / 3.295 | 6.422 / 6.844 |
| rle/mr-literals | compress | 16,777,216 | 16,777,291 / 16,777,291 | 64.811 / 43.833 | +32.4% | 1.479× | 365.02 | 35.189 / 15.401 | 70.047 / 54.000 |
| rle/mr-literals | extract | 16,777,216 | 16,777,291 | 22.873 / 16.038 | +29.9% | 1.426× | 997.63 | 20.108 / 13.157 | 37.562 / 37.984 |
| rle/mr-runs | compress | 16,777,216 | 1,356 / 1,356 | 15.245 / 18.429 | -20.9% | 0.827× | 868.18 | 13.145 / 16.357 | 38.031 / 38.000 |
| rle/mr-runs | extract | 16,777,216 | 1,356 | 13.055 / 12.508 | +4.2% | 1.044× | 1279.14 | 9.180 / 9.720 | 21.531 / 21.969 |
| rle/mr-escapes | compress | 16,777,216 | 33,554,506 / 33,554,506 | 53.075 / 58.561 | -10.3% | 0.906× | 273.22 | 49.182 / 54.946 | 102.062 / 70.000 |
| rle/mr-escapes | extract | 16,777,216 | 33,554,506 | 29.416 / 37.205 | -26.5% | 0.791× | 430.05 | 26.246 / 32.926 | 53.562 / 53.984 |
| rle/mr-short-runs | compress | 16,777,216 | 12,582,989 / 12,582,989 | 25.768 / 29.834 | -15.8% | 0.864× | 536.29 | 22.916 / 27.053 | 62.047 / 50.000 |
| rle/mr-short-runs | extract | 16,777,216 | 12,582,989 | 26.926 / 27.637 | -2.6% | 0.974× | 578.94 | 24.327 / 25.155 | 33.562 / 33.984 |
| store/m0-large | compress | 134,217,728 | 134,217,801 / 134,217,801 | 89.163 / 93.351 | -4.7% | 0.955× | 1371.16 | 79.126 / 84.889 | 390.031 / 261.969 |
| store/m0-large | extract | 134,217,728 | 134,217,801 | 79.977 / 82.371 | -3.0% | 0.971× | 1553.94 | 72.637 / 75.509 | 261.562 / 133.953 |
| store/m0-many | compress | 4,194,304 | 4,199,535 / 4,199,535 | 27.313 / 119.566 | -337.8% | 0.228× | 33.45 | 25.276 / 117.337 | 18.336 / 15.398 |
| store/m0-many | extract | 4,194,304 | 4,199,535 | 165.353 / 268.656 | -62.5% | 0.615× | 14.89 | 162.193 / 266.378 | 13.664 / 10.289 |
| transforms/plain | compress | 10,485,775 | 174,434 / 174,434 | 67.728 / 39.812 | +41.2% | 1.701× | 251.18 | 65.433 / 37.616 | 42.281 / 30.734 |
| transforms/plain | extract | 10,485,775 | 174,434 | 57.951 / 45.181 | +22.0% | 1.283× | 221.33 | 55.938 / 43.250 | 19.766 / 20.172 |
| transforms/filtered | compress | 10,485,775 | 199,892 / 199,905 | 82.965 / 49.096 | +40.8% | 1.690× | 203.68 | 80.671 / 46.935 | 42.312 / 30.766 |
| transforms/filtered | extract | 10,485,775 | 199,905 | 70.673 / 54.520 | +22.9% | 1.296× | 183.42 | 68.580 / 52.455 | 19.797 / 20.203 |
| transforms/payload | compress | 10,485,775 | 199,892 / 199,905 | 82.652 / 48.923 | +40.8% | 1.689× | 204.40 | 80.563 / 46.849 | 42.312 / 30.766 |
| transforms/payload | extract | 10,485,775 | 199,905 | 70.834 / 54.555 | +23.0% | 1.298× | 183.30 | 68.838 / 52.540 | 19.797 / 20.203 |
| transforms/headers | compress | 10,485,775 | 199,892 / 199,905 | 82.581 / 48.902 | +40.8% | 1.689× | 204.49 | 80.303 / 46.782 | 42.312 / 30.766 |
| transforms/headers | extract | 10,485,775 | 199,905 | 70.699 / 54.632 | +22.7% | 1.294× | 183.04 | 68.757 / 52.559 | 19.797 / 20.203 |
| transforms/ppm-filtered | compress | 10,485,775 | 111,784 / 111,787 | 427.643 / 328.235 | +23.2% | 1.303× | 30.47 | 424.951 / 325.639 | 73.625 / 69.461 |
| transforms/ppm-filtered | extract | 10,485,775 | 111,787 | 243.663 / 186.573 | +23.4% | 1.306× | 53.60 | 241.317 / 184.059 | 45.391 / 47.422 |

## Legacy family extraction

These tables use filesystem extraction (`x`), unlike the earlier campaign's
representative decode+CRC (`t`) table. Each entry is **case count; geometric mean
throughput ratio** across all eligible originals in that family. This unweighted
summary includes tiny startup-dominated archives; it does not predict a large-file
workload and never replaces the individual results below. Newer-C UHA02 excludes
its 12 path failures, so its family membership differs from starting Rust.

### UHA02

| Family | Starting Rust: n; ratio | Newer C: n; ratio |
| --- | --- | --- |
| STORE | 8; 0.99× | 6; 0.91× |
| RLE | 8; 1.00× | 6; 0.92× |
| LZ78 | 8; 1.01× | 6; 0.94× |
| COMBINED1 | 8; 1.02× | 6; 0.90× |
| COMBINED2 | 8; 1.02× | 6; 0.90× |
| COMBINED3 | 8; 1.02× | 6; 0.90× |

### UHA03

| Family | Starting Rust: n; ratio | Newer C: n; ratio |
| --- | --- | --- |
| STORE | 4; 0.97× | 4; 0.91× |
| RLE | 3; 1.00× | 3; 0.88× |
| LZ78 | 5; 1.01× | 5; 0.92× |
| LZP | 10; 1.00× | 10; 0.96× |
| PPM | 10; 0.99× | 10; 2.92× |
| COMBINED1 | 7; 1.00× | 7; 1.14× |
| COMBINED2 | 23; 0.99× | 23; 1.08× |
| COMBINED3 | 6; 1.00× | 6; 1.04× |

### UHA04

| Family | Starting Rust: n; ratio | Newer C: n; ratio | Frozen C: n; ratio |
| --- | --- | --- | --- |
| STORE | 8; 0.98× | 8; 0.88× | 8; 0.93× |
| RLE | 5; 1.01× | 5; 0.88× | 5; 0.99× |
| LZ78 | 12; 0.99× | 12; 0.97× | 12; 1.01× |
| LZP | 15; 1.05× | 15; 0.93× | 15; 1.08× |
| PPM | 18; 1.13× | 18; 1.21× | 18; 1.21× |
| COMBINED1 | 9; 1.00× | 9; 0.97× | 9; 1.05× |
| COMBINED2 | 26; 1.00× | 26; 0.97× | 26; 1.04× |
| COMBINED3 | 10; 1.00× | 10; 0.99× | 10; 1.08× |

### Every original archive

All 219 originals are included, with appropriate references. Each legacy archive
is identical for both decoders, so its size is listed once; there is no legacy
encoding comparison. Every individual
archive's timing, CPU, RSS, size and throughput is retained here. Repeated
reference series have their own interleaved Rust measurements; use the Rust
measurement from the same pair rather than mixing series.

#### UHA02 extraction versus Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R02EXE0.UHA | x | 1,754,079 | 1,754,350 | 7.010 / 7.084 | -1.0% | 0.990× | 236.14 | 5.471 / 5.573 | 5.914 / 5.922 |
| R02EXE1.UHA | x | 1,754,079 | 541,818 | 44.367 / 40.706 | +8.3% | 1.090× | 41.09 | 42.473 / 39.168 | 6.977 / 6.984 |
| R02EXE2.UHA | x | 1,754,079 | 540,683 | 43.386 / 40.561 | +6.5% | 1.070× | 41.24 | 41.756 / 38.995 | 6.977 / 6.992 |
| R02EXE3.UHA | x | 1,754,079 | 538,749 | 43.033 / 40.635 | +5.6% | 1.059× | 41.17 | 41.397 / 39.066 | 6.953 / 6.977 |
| R02EXE4.UHA | x | 1,754,079 | 1,689,375 | 9.283 / 9.259 | +0.3% | 1.003× | 180.67 | 7.673 / 7.653 | 5.844 / 5.875 |
| R02EXE5.UHA | x | 1,754,079 | 1,237,408 | 18.056 / 18.340 | -1.6% | 0.985× | 91.21 | 16.361 / 16.634 | 5.547 / 5.555 |
| R02IMAG0.UHA | x | 90,054 | 90,129 | 3.405 / 3.489 | -2.5% | 0.976× | 24.61 | 2.089 / 2.172 | 2.703 / 2.734 |
| R02IMAG1.UHA | x | 90,054 | 3,710 | 4.806 / 4.885 | -1.6% | 0.984× | 17.58 | 3.441 / 3.480 | 2.945 / 2.953 |
| R02IMAG2.UHA | x | 90,054 | 3,710 | 5.276 / 5.429 | -2.9% | 0.972× | 15.82 | 3.756 / 3.915 | 2.945 / 2.953 |
| R02IMAG3.UHA | x | 90,054 | 3,710 | 4.835 / 4.893 | -1.2% | 0.988× | 17.55 | 3.462 / 3.541 | 2.953 / 2.953 |
| R02IMAG4.UHA | x | 90,054 | 90,446 | 3.437 / 3.460 | -0.7% | 0.993× | 24.82 | 2.130 / 2.145 | 2.719 / 2.734 |
| R02IMAG5.UHA | x | 90,054 | 96,203 | 3.935 / 3.904 | +0.8% | 1.008× | 22.00 | 2.593 / 2.482 | 2.805 / 2.828 |
| R02MED0.UHA | x | 519,917 | 520,179 | 6.199 / 6.213 | -0.2% | 0.998× | 79.81 | 4.691 / 4.702 | 3.531 / 3.547 |
| R02MED1.UHA | x | 519,917 | 311,369 | 20.934 / 20.034 | +4.3% | 1.045× | 24.75 | 19.419 / 18.491 | 4.062 / 4.055 |
| R02MED2.UHA | x | 519,917 | 311,357 | 22.742 / 21.774 | +4.3% | 1.044× | 22.77 | 20.754 / 19.832 | 4.047 / 4.055 |
| R02MED3.UHA | x | 519,917 | 311,365 | 21.423 / 20.527 | +4.2% | 1.044× | 24.15 | 19.874 / 18.828 | 4.055 / 4.047 |
| R02MED4.UHA | x | 519,917 | 521,011 | 6.365 / 6.294 | +1.1% | 1.011× | 78.78 | 4.833 / 4.785 | 3.539 / 3.547 |
| R02MED5.UHA | x | 519,917 | 531,669 | 8.965 / 8.833 | +1.5% | 1.015× | 56.14 | 7.444 / 7.328 | 3.688 / 3.688 |
| R02ONE0.UHA | x | 1 | 73 | 3.476 / 3.486 | -0.3% | 0.997× | 0.00 | 2.128 / 2.077 | 2.617 / 2.641 |
| R02ONE1.UHA | x | 1 | 77 | 3.508 / 3.480 | +0.8% | 1.008× | 0.00 | 2.094 / 2.094 | 2.695 / 2.703 |
| R02ONE2.UHA | x | 1 | 77 | 3.468 / 3.344 | +3.6% | 1.037× | 0.00 | 2.087 / 2.048 | 2.688 / 2.703 |
| R02ONE3.UHA | x | 1 | 77 | 3.856 / 3.874 | -0.5% | 0.995× | 0.00 | 2.378 / 2.346 | 2.703 / 2.703 |
| R02ONE4.UHA | x | 1 | 73 | 3.716 / 3.696 | +0.5% | 1.006× | 0.00 | 2.245 / 2.233 | 2.625 / 2.641 |
| R02ONE5.UHA | x | 1 | 73 | 3.703 / 3.725 | -0.6% | 0.994× | 0.00 | 2.208 / 2.235 | 2.641 / 2.656 |
| R02RAND0.UHA | x | 50,000 | 50,076 | 3.643 / 3.645 | -0.1% | 0.999× | 13.08 | 2.173 / 2.191 | 2.688 / 2.703 |
| R02RAND1.UHA | x | 50,000 | 50,100 | 4.914 / 4.986 | -1.5% | 0.986× | 9.56 | 3.383 / 3.502 | 2.891 / 2.891 |
| R02RAND2.UHA | x | 50,000 | 50,104 | 4.865 / 5.111 | -5.1% | 0.952× | 9.33 | 3.354 / 3.572 | 2.883 / 2.891 |
| R02RAND3.UHA | x | 50,000 | 50,104 | 4.524 / 4.620 | -2.1% | 0.979× | 10.32 | 3.107 / 3.240 | 2.875 / 2.891 |
| R02RAND4.UHA | x | 50,000 | 50,459 | 3.654 / 3.533 | +3.3% | 1.034× | 13.50 | 2.192 / 2.142 | 2.672 / 2.703 |
| R02RAND5.UHA | x | 50,000 | 53,371 | 3.799 / 3.802 | -0.1% | 0.999× | 12.54 | 2.378 / 2.422 | 2.734 / 2.766 |
| R02SOUN0.UHA | x | 160,044 | 160,119 | 3.553 / 3.510 | +1.2% | 1.012× | 43.49 | 2.197 / 2.164 | 2.805 / 2.828 |
| R02SOUN1.UHA | x | 160,044 | 100,743 | 8.478 / 8.080 | +4.7% | 1.049× | 18.89 | 7.093 / 6.627 | 3.203 / 3.219 |
| R02SOUN2.UHA | x | 160,044 | 100,743 | 9.166 / 8.747 | +4.6% | 1.048× | 17.45 | 7.554 / 7.093 | 3.219 / 3.219 |
| R02SOUN3.UHA | x | 160,044 | 100,743 | 8.589 / 8.122 | +5.4% | 1.057× | 18.79 | 7.085 / 6.684 | 3.203 / 3.219 |
| R02SOUN4.UHA | x | 160,044 | 160,922 | 3.544 / 3.612 | -1.9% | 0.981× | 42.25 | 2.237 / 2.200 | 2.812 / 2.828 |
| R02SOUN5.UHA | x | 160,044 | 170,165 | 4.525 / 4.474 | +1.1% | 1.011× | 34.12 | 3.053 / 3.042 | 2.945 / 2.969 |
| R02TEXT0.UHA | x | 246,461 | 246,535 | 3.585 / 3.733 | -4.1% | 0.960× | 62.96 | 2.236 / 2.287 | 3.000 / 3.016 |
| R02TEXT1.UHA | x | 246,461 | 40,760 | 7.323 / 7.289 | +0.5% | 1.005× | 32.25 | 5.864 / 5.827 | 3.242 / 3.250 |
| R02TEXT2.UHA | x | 246,461 | 35,688 | 6.405 / 6.329 | +1.2% | 1.012× | 37.14 | 4.941 / 4.857 | 3.250 / 3.250 |
| R02TEXT3.UHA | x | 246,461 | 31,207 | 6.269 / 6.244 | +0.4% | 1.004× | 37.64 | 4.736 / 4.718 | 3.234 / 3.234 |
| R02TEXT4.UHA | x | 246,461 | 246,535 | 3.684 / 3.750 | -1.8% | 0.983× | 62.69 | 2.209 / 2.295 | 2.984 / 3.016 |
| R02TEXT5.UHA | x | 246,461 | 38,007 | 4.441 / 4.448 | -0.2% | 0.998× | 52.84 | 3.043 / 3.024 | 2.906 / 2.938 |
| R02ZERO0.UHA | x | 100,000 | 100,075 | 3.626 / 3.548 | +2.2% | 1.022× | 26.88 | 2.148 / 2.136 | 2.734 / 2.750 |
| R02ZERO1.UHA | x | 100,000 | 85 | 3.550 / 3.611 | -1.7% | 0.983× | 26.41 | 2.099 / 2.141 | 2.938 / 2.938 |
| R02ZERO2.UHA | x | 100,000 | 85 | 3.507 / 3.486 | +0.6% | 1.006× | 27.35 | 2.079 / 2.093 | 2.922 / 2.938 |
| R02ZERO3.UHA | x | 100,000 | 85 | 3.658 / 3.667 | -0.2% | 0.998× | 26.01 | 2.166 / 2.205 | 2.930 / 2.938 |
| R02ZERO4.UHA | x | 100,000 | 85 | 3.594 / 3.604 | -0.3% | 0.997× | 26.46 | 2.089 / 2.147 | 2.625 / 2.641 |
| R02ZERO5.UHA | x | 100,000 | 87 | 3.786 / 3.639 | +3.9% | 1.041× | 26.21 | 2.268 / 2.308 | 2.719 / 2.750 |

#### UHA02 extraction versus Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R02IMAG0.UHA | x | 90,054 | 90,129 | 3.268 / 3.597 | -10.1% | 0.908× | 23.87 | 1.837 / 2.188 | 2.375 / 2.734 |
| R02IMAG1.UHA | x | 90,054 | 3,710 | 5.269 / 5.926 | -12.5% | 0.889× | 14.49 | 3.585 / 4.191 | 2.672 / 2.953 |
| R02IMAG2.UHA | x | 90,054 | 3,710 | 4.574 / 5.047 | -10.3% | 0.906× | 17.02 | 3.143 / 3.680 | 2.664 / 2.953 |
| R02IMAG3.UHA | x | 90,054 | 3,710 | 4.379 / 4.951 | -13.1% | 0.884× | 17.35 | 3.015 / 3.560 | 2.672 / 2.953 |
| R02IMAG4.UHA | x | 90,054 | 90,446 | 3.216 / 3.722 | -15.7% | 0.864× | 23.07 | 1.868 / 2.296 | 2.375 / 2.734 |
| R02IMAG5.UHA | x | 90,054 | 96,203 | 3.890 / 3.973 | -2.1% | 0.979× | 21.62 | 2.518 / 2.607 | 2.547 / 2.828 |
| R02ONE0.UHA | x | 1 | 73 | 3.159 / 3.410 | -8.0% | 0.926× | 0.00 | 1.742 / 2.059 | 2.266 / 2.641 |
| R02ONE1.UHA | x | 1 | 77 | 3.387 / 3.732 | -10.2% | 0.908× | 0.00 | 1.874 / 2.179 | 2.375 / 2.703 |
| R02ONE2.UHA | x | 1 | 77 | 3.714 / 4.036 | -8.7% | 0.920× | 0.00 | 2.110 / 2.483 | 2.375 / 2.703 |
| R02ONE3.UHA | x | 1 | 77 | 3.650 / 3.959 | -8.5% | 0.922× | 0.00 | 2.065 / 2.422 | 2.375 / 2.703 |
| R02ONE4.UHA | x | 1 | 73 | 3.327 / 3.688 | -10.8% | 0.902× | 0.00 | 1.910 / 2.227 | 2.266 / 2.641 |
| R02ONE5.UHA | x | 1 | 73 | 3.278 / 3.697 | -12.8% | 0.887× | 0.00 | 1.857 / 2.260 | 2.266 / 2.656 |
| R02RAND0.UHA | x | 50,000 | 50,076 | 3.343 / 3.830 | -14.6% | 0.873× | 12.45 | 1.854 / 2.286 | 2.328 / 2.703 |
| R02RAND1.UHA | x | 50,000 | 50,100 | 4.541 / 5.046 | -11.1% | 0.900× | 9.45 | 3.015 / 3.527 | 2.594 / 2.891 |
| R02RAND2.UHA | x | 50,000 | 50,104 | 4.208 / 4.644 | -10.4% | 0.906× | 10.27 | 2.806 / 3.261 | 2.594 / 2.891 |
| R02RAND3.UHA | x | 50,000 | 50,104 | 4.158 / 4.636 | -11.5% | 0.897× | 10.29 | 2.764 / 3.262 | 2.594 / 2.891 |
| R02RAND4.UHA | x | 50,000 | 50,459 | 3.221 / 3.535 | -9.7% | 0.911× | 13.49 | 1.813 / 2.156 | 2.328 / 2.703 |
| R02RAND5.UHA | x | 50,000 | 53,371 | 3.631 / 3.884 | -7.0% | 0.935× | 12.28 | 2.209 / 2.459 | 2.484 / 2.766 |
| R02SOUN0.UHA | x | 160,044 | 160,119 | 3.279 / 3.565 | -8.7% | 0.920× | 42.82 | 1.830 / 2.168 | 2.484 / 2.828 |
| R02SOUN1.UHA | x | 160,044 | 100,743 | 7.337 / 8.047 | -9.7% | 0.912× | 18.97 | 5.860 / 6.651 | 2.891 / 3.219 |
| R02SOUN2.UHA | x | 160,044 | 100,743 | 7.370 / 8.296 | -12.6% | 0.888× | 18.40 | 5.891 / 6.793 | 2.891 / 3.219 |
| R02SOUN3.UHA | x | 160,044 | 100,743 | 7.455 / 8.259 | -10.8% | 0.903× | 18.48 | 5.931 / 6.748 | 2.891 / 3.219 |
| R02SOUN4.UHA | x | 160,044 | 160,922 | 3.406 / 3.720 | -9.2% | 0.915× | 41.03 | 1.964 / 2.236 | 2.484 / 2.828 |
| R02SOUN5.UHA | x | 160,044 | 170,165 | 4.529 / 4.526 | +0.1% | 1.001× | 33.72 | 3.129 / 3.079 | 2.688 / 2.969 |
| R02TEXT0.UHA | x | 246,461 | 246,535 | 3.524 / 3.862 | -9.6% | 0.913× | 60.87 | 2.030 / 2.384 | 2.672 / 3.016 |
| R02TEXT1.UHA | x | 246,461 | 40,760 | 6.374 / 7.358 | -15.4% | 0.866× | 31.95 | 4.883 / 5.912 | 3.016 / 3.250 |
| R02TEXT2.UHA | x | 246,461 | 35,688 | 5.569 / 6.419 | -15.3% | 0.868× | 36.62 | 4.073 / 4.905 | 3.016 / 3.250 |
| R02TEXT3.UHA | x | 246,461 | 31,207 | 5.420 / 6.208 | -14.6% | 0.873× | 37.86 | 3.895 / 4.696 | 3.000 / 3.234 |
| R02TEXT4.UHA | x | 246,461 | 246,535 | 3.528 / 3.677 | -4.2% | 0.959× | 63.92 | 2.053 / 2.279 | 2.672 / 3.016 |
| R02TEXT5.UHA | x | 246,461 | 38,007 | 4.212 / 4.508 | -7.0% | 0.934× | 52.14 | 2.746 / 3.091 | 2.641 / 2.938 |
| R02ZERO0.UHA | x | 100,000 | 100,075 | 3.306 / 3.603 | -9.0% | 0.918× | 26.47 | 1.839 / 2.157 | 2.406 / 2.750 |
| R02ZERO1.UHA | x | 100,000 | 85 | 3.284 / 3.642 | -10.9% | 0.902× | 26.18 | 1.847 / 2.185 | 2.484 / 2.938 |
| R02ZERO2.UHA | x | 100,000 | 85 | 3.328 / 3.626 | -9.0% | 0.918× | 26.30 | 1.857 / 2.212 | 2.484 / 2.938 |
| R02ZERO3.UHA | x | 100,000 | 85 | 3.329 / 3.711 | -11.5% | 0.897× | 25.70 | 1.897 / 2.201 | 2.484 / 2.938 |
| R02ZERO4.UHA | x | 100,000 | 85 | 3.814 / 4.002 | -4.9% | 0.953× | 23.83 | 2.127 / 2.354 | 2.297 / 2.641 |
| R02ZERO5.UHA | x | 100,000 | 87 | 3.616 / 3.943 | -9.1% | 0.917× | 24.18 | 2.025 / 2.317 | 2.422 / 2.750 |

#### UHA03 extraction versus Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz_mm_b24_wav.uha | x | 30,044 | 27,205 | 4.987 / 5.208 | -4.4% | 0.958× | 5.50 | 3.546 / 3.652 | 6.062 / 6.078 |
| alz_mm_c32_bmp.uha | x | 108,054 | 14,624 | 5.845 / 5.843 | +0.0% | 1.000× | 17.64 | 4.358 / 4.341 | 6.000 / 6.016 |
| alz_mm_c3_wav.uha | x | 60,044 | 60,153 | 5.321 / 5.303 | +0.3% | 1.003× | 10.80 | 3.875 / 3.847 | 6.047 / 6.062 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,050 | 5.418 / 5.558 | -2.6% | 0.975× | 13.19 | 3.970 / 4.016 | 6.000 / 6.016 |
| alz_mm_g8_bmp.uha | x | 61,078 | 30,809 | 5.554 / 5.624 | -1.3% | 0.988× | 10.36 | 4.065 / 4.062 | 6.008 / 6.031 |
| alz_mm_m16_wav.uha | x | 60,044 | 47,865 | 5.867 / 5.847 | +0.3% | 1.003× | 9.79 | 4.418 / 4.393 | 6.031 / 6.047 |
| alz_mm_m16b_wav.uha | x | 60,044 | 42,518 | 5.780 / 5.750 | +0.5% | 1.005× | 9.96 | 4.284 / 4.255 | 6.031 / 6.047 |
| alz_mm_m8_wav.uha | x | 40,044 | 16,641 | 4.999 / 4.917 | +1.6% | 1.017× | 7.77 | 3.472 / 3.468 | 6.000 / 6.016 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 14,080 | 5.602 / 5.668 | -1.2% | 0.988× | 14.76 | 4.160 / 4.164 | 6.000 / 6.016 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 303 | 4.184 / 4.159 | +0.6% | 1.006× | 4.83 | 2.709 / 2.710 | 6.047 / 6.062 |
| alz_mm_s8_wav.uha | x | 60,044 | 32,684 | 5.616 / 5.689 | -1.3% | 0.987× | 10.06 | 4.172 / 4.188 | 6.016 / 6.031 |
| alz_mm_small_wav.uha | x | 844 | 891 | 4.020 / 3.872 | +3.7% | 1.038× | 0.21 | 2.588 / 2.558 | 6.000 / 6.016 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,704 | 5.234 / 5.135 | +1.9% | 1.019× | 7.44 | 3.659 / 3.655 | 6.016 / 6.031 |
| alz_mm_sound_wav.uha | x | 160,044 | 100,753 | 8.438 / 8.708 | -3.2% | 0.969× | 17.53 | 7.110 / 7.175 | 6.094 / 6.109 |
| alz_mm_st8_wav.uha | x | 60,044 | 26,763 | 5.579 / 5.518 | +1.1% | 1.011× | 10.38 | 4.122 / 4.136 | 6.016 / 6.031 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.165 / 8.204 | -0.5% | 0.995× | 119.32 | 6.622 / 6.625 | 6.016 / 6.031 |
| filt_fax_mx.uha | x | 1,026,431 | 59,373 | 40.379 / 40.783 | -1.0% | 0.990× | 24.00 | 38.627 / 38.907 | 23.031 / 23.047 |
| filt_fax_mz.uha | x | 1,026,431 | 67,017 | 12.936 / 12.879 | +0.4% | 1.004× | 76.01 | 11.308 / 11.357 | 7.508 / 7.516 |
| lzp_md1.uha | x | 246,461 | 34,358 | 9.020 / 9.148 | -1.4% | 0.986× | 25.69 | 7.549 / 7.536 | 5.969 / 5.984 |
| lzp_small.uha | x | 279,651 | 44,357 | 17.905 / 17.273 | +3.5% | 1.037× | 15.44 | 16.194 / 15.540 | 6.375 / 6.391 |
| lzp_small_md1.uha | x | 279,651 | 52,428 | 19.338 / 19.469 | -0.7% | 0.993× | 13.70 | 17.731 / 17.820 | 6.125 / 6.125 |
| md1_m1.uha | x | 246,461 | 36,338 | 8.567 / 8.526 | +0.5% | 1.005× | 27.57 | 6.909 / 6.900 | 6.031 / 6.047 |
| ppm_kennedy.uha | x | 1,029,744 | 22,296 | 77.686 / 78.102 | -0.5% | 0.995× | 12.57 | 75.737 / 76.183 | 22.969 / 23.000 |
| ppm_md1.uha | x | 546,559 | 139,547 | 104.518 / 106.525 | -1.9% | 0.981× | 4.89 | 102.544 / 104.520 | 21.641 / 21.672 |
| pw_m2.uha | x | 246,462 | 36,191 | 8.559 / 8.526 | +0.4% | 1.004× | 27.57 | 7.126 / 7.150 | 6.031 / 6.047 |
| pwph_m2.uha | x | 246,462 | 36,191 | 8.600 / 8.618 | -0.2% | 0.998× | 27.27 | 7.097 / 7.146 | 6.016 / 6.047 |
| pwph_mx.uha | x | 406,505 | 86,467 | 64.396 / 64.401 | -0.0% | 1.000× | 6.02 | 62.499 / 62.560 | 21.945 / 21.969 |
| single_image_m0.uha | x | 90,054 | 90,129 | 3.651 / 3.907 | -7.0% | 0.935× | 21.98 | 2.363 / 2.377 | 6.000 / 6.016 |
| single_image_m1.uha | x | 90,054 | 3,869 | 5.130 / 5.141 | -0.2% | 0.998× | 16.71 | 3.685 / 3.658 | 6.008 / 6.031 |
| single_image_m2.uha | x | 90,054 | 3,869 | 5.067 / 5.162 | -1.9% | 0.982× | 16.64 | 3.639 / 3.648 | 6.008 / 6.031 |
| single_image_m3.uha | x | 90,054 | 3,869 | 5.110 / 5.221 | -2.2% | 0.979× | 16.45 | 3.696 / 3.718 | 6.008 / 6.031 |
| single_image_mx.uha | x | 90,054 | 3,473 | 25.118 / 25.127 | -0.0% | 1.000× | 3.42 | 23.231 / 23.337 | 21.172 / 21.203 |
| single_image_mz.uha | x | 90,054 | 860 | 4.408 / 4.449 | -0.9% | 0.991× | 19.30 | 2.845 / 2.849 | 5.945 / 5.953 |
| single_one_m0.uha | x | 1 | 73 | 3.766 / 3.790 | -0.6% | 0.994× | 0.00 | 2.331 / 2.343 | 5.875 / 5.906 |
| single_one_m1.uha | x | 1 | 80 | 3.875 / 3.787 | +2.3% | 1.023× | 0.00 | 2.343 / 2.355 | 5.984 / 6.000 |
| single_one_m2.uha | x | 1 | 80 | 3.800 / 3.870 | -1.8% | 0.982× | 0.00 | 2.352 / 2.351 | 5.984 / 6.000 |
| single_one_m3.uha | x | 1 | 80 | 3.726 / 3.802 | -2.0% | 0.980× | 0.00 | 2.302 / 2.345 | 5.984 / 6.000 |
| single_one_mr.uha | x | 1 | 73 | 3.937 / 3.908 | +0.7% | 1.007× | 0.00 | 2.369 / 2.392 | 5.883 / 5.922 |
| single_one_mw.uha | x | 1 | 73 | 3.930 / 3.908 | +0.6% | 1.006× | 0.00 | 2.376 / 2.376 | 5.922 / 5.938 |
| single_one_mx.uha | x | 1 | 78 | 4.833 / 4.864 | -0.6% | 0.994× | 0.00 | 3.308 / 3.313 | 20.891 / 20.922 |
| single_one_mz.uha | x | 1 | 78 | 3.920 / 3.774 | +3.7% | 1.039× | 0.00 | 2.430 / 2.364 | 5.898 / 5.922 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.849 / 3.827 | +0.6% | 1.006× | 12.46 | 2.337 / 2.372 | 5.938 / 5.969 |
| single_random_m1.uha | x | 50,000 | 50,102 | 4.981 / 4.963 | +0.4% | 1.004× | 9.61 | 3.425 / 3.424 | 6.047 / 6.062 |
| single_random_m2.uha | x | 50,000 | 50,102 | 4.835 / 4.803 | +0.7% | 1.007× | 9.93 | 3.450 / 3.412 | 6.047 / 6.062 |
| single_random_m3.uha | x | 50,000 | 50,108 | 5.065 / 5.021 | +0.9% | 1.009× | 9.50 | 3.464 / 3.496 | 6.047 / 6.062 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.742 / 3.854 | -3.0% | 0.971× | 12.37 | 2.353 / 2.393 | 5.945 / 5.984 |
| single_random_mw.uha | x | 50,000 | 53,371 | 4.035 / 4.169 | -3.3% | 0.968× | 11.44 | 2.672 / 2.661 | 5.969 / 5.984 |
| single_random_mx.uha | x | 50,000 | 50,086 | 25.109 / 25.388 | -1.1% | 0.989× | 1.88 | 23.471 / 23.714 | 21.117 / 21.125 |
| single_random_mz.uha | x | 50,000 | 52,572 | 17.832 / 17.593 | +1.3% | 1.014× | 2.71 | 16.148 / 15.992 | 5.984 / 6.000 |
| single_sound_m1.uha | x | 160,044 | 100,742 | 8.474 / 8.448 | +0.3% | 1.003× | 18.07 | 6.982 / 6.953 | 6.094 / 6.109 |
| single_sound_m2.uha | x | 160,044 | 100,742 | 8.448 / 8.403 | +0.5% | 1.005× | 18.16 | 6.905 / 6.891 | 6.094 / 6.109 |
| single_sound_m3.uha | x | 160,044 | 100,742 | 8.549 / 8.461 | +1.0% | 1.010× | 18.04 | 6.968 / 6.889 | 6.094 / 6.109 |
| single_sound_mx.uha | x | 160,044 | 66,369 | 46.665 / 46.729 | -0.1% | 0.999× | 3.27 | 44.822 / 44.971 | 21.445 / 21.469 |
| single_sound_mz.uha | x | 160,044 | 96,207 | 11.980 / 12.015 | -0.3% | 0.997× | 12.70 | 10.553 / 10.620 | 6.031 / 6.031 |
| single_text_m1.uha | x | 246,461 | 36,427 | 8.499 / 8.445 | +0.6% | 1.006× | 27.83 | 6.800 / 6.834 | 6.016 / 6.047 |
| single_text_m2.uha | x | 246,461 | 36,168 | 8.374 / 8.469 | -1.1% | 0.989× | 27.75 | 6.868 / 6.881 | 6.031 / 6.047 |
| single_text_m3.uha | x | 246,461 | 31,235 | 6.482 / 6.426 | +0.9% | 1.009× | 36.58 | 4.960 / 4.955 | 6.016 / 6.031 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.794 / 4.707 | +1.8% | 1.019× | 49.94 | 3.293 / 3.269 | 5.969 / 5.984 |
| single_text_mx.uha | x | 246,461 | 20,174 | 21.450 / 21.233 | +1.0% | 1.010× | 11.07 | 19.762 / 19.688 | 21.477 / 21.500 |
| single_text_mz.uha | x | 246,461 | 26,726 | 7.496 / 7.438 | +0.8% | 1.008× | 31.60 | 5.937 / 5.912 | 5.969 / 5.969 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.842 / 4.030 | -4.9% | 0.953× | 23.67 | 2.396 / 2.468 | 5.984 / 6.016 |
| single_zeros_m1.uha | x | 100,000 | 90 | 3.765 / 3.849 | -2.2% | 0.978× | 24.78 | 2.392 / 2.415 | 5.969 / 6.000 |
| single_zeros_m2.uha | x | 100,000 | 90 | 3.705 / 3.907 | -5.5% | 0.948× | 24.41 | 2.377 / 2.406 | 5.984 / 6.000 |
| single_zeros_m3.uha | x | 100,000 | 90 | 4.123 / 3.978 | +3.5% | 1.036× | 23.97 | 2.522 / 2.593 | 5.984 / 6.000 |
| single_zeros_mr.uha | x | 100,000 | 86 | 3.833 / 3.771 | +1.6% | 1.016× | 25.29 | 2.353 / 2.368 | 5.875 / 5.922 |
| single_zeros_mw.uha | x | 100,000 | 88 | 4.022 / 3.704 | +7.9% | 1.086× | 25.75 | 2.442 / 2.379 | 5.898 / 5.922 |
| single_zeros_mx.uha | x | 100,000 | 102 | 5.435 / 5.554 | -2.2% | 0.979× | 17.17 | 3.885 / 4.016 | 21.156 / 21.172 |
| single_zeros_mz.uha | x | 100,000 | 117 | 4.198 / 4.307 | -2.6% | 0.975× | 22.14 | 2.650 / 2.721 | 5.914 / 5.938 |

#### UHA03 extraction versus Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz_mm_b24_wav.uha | x | 30,044 | 27,205 | 5.034 / 5.096 | -1.2% | 0.988× | 5.62 | 3.514 / 3.625 | 5.312 / 6.078 |
| alz_mm_c32_bmp.uha | x | 108,054 | 14,624 | 7.548 / 6.258 | +17.1% | 1.206× | 16.47 | 5.923 / 4.671 | 5.266 / 6.016 |
| alz_mm_c3_wav.uha | x | 60,044 | 60,153 | 5.079 / 5.360 | -5.5% | 0.948× | 10.68 | 3.598 / 3.920 | 5.312 / 6.062 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,050 | 6.215 / 5.262 | +15.3% | 1.181× | 13.93 | 4.743 / 3.933 | 5.266 / 6.016 |
| alz_mm_g8_bmp.uha | x | 61,078 | 30,809 | 6.007 / 5.559 | +7.5% | 1.081× | 10.48 | 4.462 / 4.018 | 5.281 / 6.031 |
| alz_mm_m16_wav.uha | x | 60,044 | 47,865 | 6.108 / 6.007 | +1.6% | 1.017× | 9.53 | 4.571 / 4.496 | 5.297 / 6.047 |
| alz_mm_m16b_wav.uha | x | 60,044 | 42,518 | 6.161 / 5.762 | +6.5% | 1.069× | 9.94 | 4.599 / 4.338 | 5.297 / 6.047 |
| alz_mm_m8_wav.uha | x | 40,044 | 16,641 | 5.215 / 5.094 | +2.3% | 1.024× | 7.50 | 3.697 / 3.561 | 5.281 / 6.016 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 14,080 | 6.669 / 5.708 | +14.4% | 1.168× | 14.66 | 5.132 / 4.188 | 5.266 / 6.016 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 303 | 3.825 / 4.227 | -10.5% | 0.905× | 4.76 | 2.389 / 2.685 | 5.281 / 6.062 |
| alz_mm_s8_wav.uha | x | 60,044 | 32,684 | 5.956 / 5.547 | +6.9% | 1.074× | 10.32 | 4.443 / 4.145 | 5.281 / 6.031 |
| alz_mm_small_wav.uha | x | 844 | 891 | 3.809 / 4.192 | -10.1% | 0.909× | 0.19 | 2.245 / 2.633 | 5.219 / 6.016 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,704 | 5.265 / 5.353 | -1.7% | 0.983× | 7.13 | 3.760 / 3.739 | 5.281 / 6.031 |
| alz_mm_sound_wav.uha | x | 160,044 | 100,753 | 9.674 / 8.518 | +11.9% | 1.136× | 17.92 | 8.171 / 7.123 | 5.359 / 6.109 |
| alz_mm_st8_wav.uha | x | 60,044 | 26,763 | 5.807 / 5.652 | +2.7% | 1.028× | 10.13 | 4.348 / 4.136 | 5.281 / 6.031 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 7.974 / 8.116 | -1.8% | 0.983× | 120.61 | 6.425 / 6.586 | 5.234 / 6.031 |
| filt_fax_mx.uha | x | 1,026,431 | 59,373 | 171.221 / 40.659 | +76.3% | 4.211× | 24.08 | 169.140 / 38.802 | 24.906 / 23.047 |
| filt_fax_mz.uha | x | 1,026,431 | 67,017 | 13.007 / 12.942 | +0.5% | 1.005× | 75.63 | 11.344 / 11.341 | 7.281 / 7.516 |
| lzp_md1.uha | x | 246,461 | 34,358 | 8.770 / 9.053 | -3.2% | 0.969× | 25.96 | 7.170 / 7.562 | 5.656 / 5.984 |
| lzp_small.uha | x | 279,651 | 44,357 | 13.553 / 17.515 | -29.2% | 0.774× | 15.23 | 11.960 / 15.911 | 6.016 / 6.383 |
| lzp_small_md1.uha | x | 279,651 | 52,428 | 16.252 / 19.747 | -21.5% | 0.823× | 13.51 | 14.423 / 18.038 | 5.672 / 6.117 |
| md1_m1.uha | x | 246,461 | 36,338 | 12.372 / 8.586 | +30.6% | 1.441× | 27.38 | 10.752 / 7.061 | 5.297 / 6.047 |
| ppm_kennedy.uha | x | 1,029,744 | 22,296 | 358.344 / 77.971 | +78.2% | 4.596× | 12.59 | 355.982 / 76.060 | 24.750 / 23.000 |
| ppm_md1.uha | x | 546,559 | 139,547 | 404.210 / 104.699 | +74.1% | 3.861× | 4.98 | 401.976 / 102.786 | 24.031 / 21.672 |
| pw_m2.uha | x | 246,462 | 36,191 | 12.365 / 8.845 | +28.5% | 1.398× | 26.57 | 10.776 / 7.222 | 5.297 / 6.047 |
| pwph_m2.uha | x | 246,462 | 36,191 | 12.138 / 8.792 | +27.6% | 1.381× | 26.73 | 10.757 / 7.213 | 5.297 / 6.047 |
| pwph_mx.uha | x | 406,505 | 86,467 | 238.103 / 65.821 | +72.4% | 3.617× | 5.89 | 235.745 / 63.722 | 24.422 / 21.969 |
| single_image_m0.uha | x | 90,054 | 90,129 | 3.513 / 3.862 | -9.9% | 0.910× | 22.24 | 1.998 / 2.401 | 5.203 / 6.016 |
| single_image_m1.uha | x | 90,054 | 3,869 | 5.890 / 5.268 | +10.6% | 1.118× | 16.30 | 4.362 / 3.683 | 5.266 / 6.031 |
| single_image_m2.uha | x | 90,054 | 3,869 | 5.916 / 5.251 | +11.2% | 1.127× | 16.36 | 4.394 / 3.759 | 5.242 / 6.031 |
| single_image_m3.uha | x | 90,054 | 3,869 | 5.931 / 5.133 | +13.4% | 1.155× | 16.73 | 4.453 / 3.743 | 5.266 / 6.031 |
| single_image_mx.uha | x | 90,054 | 3,473 | 104.725 / 25.370 | +75.8% | 4.128× | 3.39 | 102.758 / 23.444 | 23.844 / 21.203 |
| single_image_mz.uha | x | 90,054 | 860 | 4.132 / 4.407 | -6.6% | 0.938× | 19.49 | 2.478 / 2.873 | 5.578 / 5.953 |
| single_one_m0.uha | x | 1 | 73 | 3.470 / 3.873 | -11.6% | 0.896× | 0.00 | 1.956 / 2.382 | 5.109 / 5.906 |
| single_one_m1.uha | x | 1 | 80 | 3.528 / 3.784 | -7.3% | 0.932× | 0.00 | 2.057 / 2.366 | 5.234 / 6.000 |
| single_one_m2.uha | x | 1 | 80 | 3.615 / 3.883 | -7.4% | 0.931× | 0.00 | 2.072 / 2.361 | 5.234 / 6.000 |
| single_one_m3.uha | x | 1 | 80 | 3.507 / 3.868 | -10.3% | 0.907× | 0.00 | 2.069 / 2.419 | 5.234 / 6.000 |
| single_one_mr.uha | x | 1 | 73 | 3.476 / 3.839 | -10.4% | 0.905× | 0.00 | 1.994 / 2.399 | 5.109 / 5.922 |
| single_one_mw.uha | x | 1 | 73 | 3.518 / 3.876 | -10.2% | 0.908× | 0.00 | 2.000 / 2.362 | 5.109 / 5.938 |
| single_one_mx.uha | x | 1 | 78 | 4.804 / 4.999 | -4.1% | 0.961× | 0.00 | 3.297 / 3.314 | 23.641 / 20.922 |
| single_one_mz.uha | x | 1 | 78 | 3.546 / 3.936 | -11.0% | 0.901× | 0.00 | 2.058 / 2.424 | 5.469 / 5.922 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.518 / 3.736 | -6.2% | 0.941× | 12.76 | 2.040 / 2.408 | 5.172 / 5.969 |
| single_random_m1.uha | x | 50,000 | 50,102 | 4.817 / 4.956 | -2.9% | 0.972× | 9.62 | 3.268 / 3.416 | 5.312 / 6.062 |
| single_random_m2.uha | x | 50,000 | 50,102 | 4.831 / 4.836 | -0.1% | 0.999× | 9.86 | 3.291 / 3.399 | 5.312 / 6.062 |
| single_random_m3.uha | x | 50,000 | 50,108 | 4.725 / 5.083 | -7.6% | 0.930× | 9.38 | 3.281 / 3.529 | 5.312 / 6.062 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.454 / 3.983 | -15.3% | 0.867× | 11.97 | 2.044 / 2.430 | 5.172 / 5.984 |
| single_random_mw.uha | x | 50,000 | 53,371 | 4.024 / 4.276 | -6.3% | 0.941× | 11.15 | 2.425 / 2.736 | 5.188 / 5.984 |
| single_random_mx.uha | x | 50,000 | 50,086 | 69.117 / 25.459 | +63.2% | 2.715× | 1.87 | 67.154 / 23.624 | 23.875 / 21.125 |
| single_random_mz.uha | x | 50,000 | 52,572 | 25.331 / 17.716 | +30.1% | 1.430× | 2.69 | 23.863 / 16.180 | 5.672 / 6.000 |
| single_sound_m1.uha | x | 160,044 | 100,742 | 9.708 / 8.262 | +14.9% | 1.175× | 18.47 | 8.165 / 6.916 | 5.359 / 6.109 |
| single_sound_m2.uha | x | 160,044 | 100,742 | 9.566 / 8.433 | +11.8% | 1.134× | 18.10 | 8.164 / 6.965 | 5.359 / 6.109 |
| single_sound_m3.uha | x | 160,044 | 100,742 | 9.723 / 8.424 | +13.4% | 1.154× | 18.12 | 8.240 / 6.961 | 5.359 / 6.109 |
| single_sound_mx.uha | x | 160,044 | 66,369 | 166.880 / 47.298 | +71.7% | 3.528× | 3.23 | 164.700 / 45.339 | 24.141 / 21.469 |
| single_sound_mz.uha | x | 160,044 | 96,207 | 12.578 / 12.238 | +2.7% | 1.028× | 12.47 | 11.034 / 10.743 | 5.625 / 6.031 |
| single_text_m1.uha | x | 246,461 | 36,427 | 11.706 / 8.239 | +29.6% | 1.421× | 28.53 | 10.332 / 6.817 | 5.297 / 6.047 |
| single_text_m2.uha | x | 246,461 | 36,168 | 12.314 / 8.788 | +28.6% | 1.401× | 26.75 | 10.696 / 7.104 | 5.297 / 6.047 |
| single_text_m3.uha | x | 246,461 | 31,235 | 6.748 / 6.468 | +4.2% | 1.043× | 36.34 | 5.224 / 4.967 | 5.281 / 6.031 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.252 / 4.792 | -12.7% | 0.887× | 49.05 | 2.882 / 3.284 | 5.172 / 5.984 |
| single_text_mx.uha | x | 246,461 | 20,174 | 69.008 / 21.370 | +69.0% | 3.229× | 11.00 | 67.424 / 19.769 | 24.000 / 21.500 |
| single_text_mz.uha | x | 246,461 | 26,726 | 6.996 / 7.541 | -7.8% | 0.928× | 31.17 | 5.447 / 5.981 | 5.703 / 5.969 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.531 / 3.938 | -11.5% | 0.897× | 24.22 | 2.037 / 2.412 | 5.219 / 6.016 |
| single_zeros_m1.uha | x | 100,000 | 90 | 3.919 / 3.776 | +3.6% | 1.038× | 25.26 | 2.471 / 2.419 | 5.250 / 6.000 |
| single_zeros_m2.uha | x | 100,000 | 90 | 4.422 / 4.236 | +4.2% | 1.044× | 22.51 | 2.733 / 2.618 | 5.250 / 6.000 |
| single_zeros_m3.uha | x | 100,000 | 90 | 3.990 / 3.726 | +6.6% | 1.071× | 25.59 | 2.517 / 2.414 | 5.250 / 6.000 |
| single_zeros_mr.uha | x | 100,000 | 86 | 3.368 / 3.860 | -14.6% | 0.872× | 24.71 | 1.971 / 2.400 | 5.109 / 5.922 |
| single_zeros_mw.uha | x | 100,000 | 88 | 3.517 / 3.927 | -11.6% | 0.896× | 24.28 | 1.985 / 2.406 | 5.125 / 5.922 |
| single_zeros_mx.uha | x | 100,000 | 102 | 7.663 / 5.549 | +27.6% | 1.381× | 17.19 | 5.978 / 3.901 | 23.828 / 21.172 |
| single_zeros_mz.uha | x | 100,000 | 117 | 3.695 / 3.798 | -2.8% | 0.973× | 25.11 | 2.216 / 2.482 | 5.594 / 5.938 |

#### UHA04 extraction versus Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz2_md64.uha | x | 742,589 | 221,765 | 22.845 / 22.687 | +0.7% | 1.007× | 31.22 | 21.195 / 21.120 | 6.234 / 6.062 |
| alz_mm_all.uha | x | 1,292,594 | 449,214 | 67.144 / 66.503 | +1.0% | 1.010× | 18.54 | 65.348 / 64.529 | 9.031 / 9.016 |
| alz_mm_b24_wav.uha | x | 30,044 | 26,852 | 6.857 / 6.912 | -0.8% | 0.992× | 4.15 | 5.292 / 5.377 | 6.094 / 5.922 |
| alz_mm_c32_bmp.uha | x | 108,054 | 8,689 | 8.148 / 8.057 | +1.1% | 1.011× | 12.79 | 6.699 / 6.717 | 6.031 / 5.859 |
| alz_mm_c3_wav.uha | x | 60,044 | 59,949 | 8.468 / 8.229 | +2.8% | 1.029× | 6.96 | 6.864 / 6.888 | 6.070 / 5.906 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,076 | 6.473 / 6.654 | -2.8% | 0.973× | 11.02 | 5.021 / 5.110 | 6.000 / 5.828 |
| alz_mm_g8_bmp.uha | x | 61,078 | 28,834 | 8.548 / 8.333 | +2.5% | 1.026× | 6.99 | 6.782 / 6.796 | 6.047 / 5.875 |
| alz_mm_m16_wav.uha | x | 60,044 | 46,398 | 8.718 / 8.797 | -0.9% | 0.991× | 6.51 | 7.324 / 7.319 | 6.062 / 5.891 |
| alz_mm_m16b_wav.uha | x | 60,044 | 41,235 | 7.637 / 7.820 | -2.4% | 0.977× | 7.32 | 6.212 / 6.255 | 6.062 / 5.891 |
| alz_mm_m8_wav.uha | x | 40,044 | 15,994 | 6.396 / 6.516 | -1.9% | 0.982× | 5.86 | 4.906 / 4.957 | 6.031 / 5.859 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 18,764 | 7.136 / 6.981 | +2.2% | 1.022× | 11.99 | 5.733 / 5.683 | 6.016 / 5.844 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 231 | 4.251 / 4.219 | +0.8% | 1.008× | 4.76 | 2.744 / 2.724 | 6.062 / 5.898 |
| alz_mm_s8_wav.uha | x | 60,044 | 31,761 | 7.956 / 7.901 | +0.7% | 1.007× | 7.25 | 6.308 / 6.280 | 6.047 / 5.875 |
| alz_mm_small_wav.uha | x | 844 | 877 | 4.051 / 4.115 | -1.6% | 0.984× | 0.20 | 2.696 / 2.704 | 6.000 / 5.828 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,905 | 6.666 / 6.986 | -4.8% | 0.954× | 5.46 | 5.323 / 5.387 | 6.047 / 5.875 |
| alz_mm_sound_wav.uha | x | 160,044 | 68,250 | 12.576 / 12.601 | -0.2% | 0.998× | 12.11 | 10.999 / 11.043 | 6.094 / 5.922 |
| alz_mm_st8_wav.uha | x | 60,044 | 24,101 | 7.491 / 7.491 | +0.0% | 1.000× | 7.64 | 5.858 / 5.899 | 6.039 / 5.875 |
| filt_exe_mw.uha | x | 1,871,283 | 1,280,362 | 21.889 / 21.983 | -0.4% | 0.996× | 81.18 | 20.218 / 20.309 | 8.391 / 8.398 |
| filt_exe_mx.uha | x | 1,871,283 | 511,354 | 260.071 / 239.739 | +7.8% | 1.085× | 7.44 | 257.872 / 237.391 | 27.188 / 27.203 |
| filt_exe_mz.uha | x | 1,871,283 | 613,114 | 99.071 / 95.686 | +3.4% | 1.035× | 18.65 | 97.206 / 93.719 | 12.609 / 12.445 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.087 / 8.054 | +0.4% | 1.004× | 121.55 | 6.643 / 6.604 | 5.992 / 5.844 |
| filt_fax_mx.uha | x | 1,026,431 | 58,818 | 39.263 / 39.027 | +0.6% | 1.006× | 25.08 | 37.355 / 37.102 | 24.008 / 24.031 |
| filt_fax_mz.uha | x | 1,026,431 | 66,788 | 13.456 / 13.185 | +2.0% | 1.021× | 74.24 | 11.777 / 11.441 | 9.836 / 9.516 |
| filt_media_mw.uha | x | 519,917 | 372,309 | 9.566 / 9.803 | -2.5% | 0.976× | 50.58 | 8.094 / 8.073 | 6.312 / 6.172 |
| filt_media_mx.uha | x | 519,917 | 276,549 | 177.621 / 142.695 | +19.7% | 1.245× | 3.47 | 175.271 / 140.508 | 22.781 / 22.797 |
| filt_media_mz.uha | x | 519,917 | 306,333 | 48.095 / 47.143 | +2.0% | 1.020× | 10.52 | 46.407 / 45.002 | 7.281 / 7.109 |
| full_m0_mmoff.uha | x | 1,262,732 | 1,263,004 | 7.208 / 7.180 | +0.4% | 1.004× | 167.72 | 5.480 / 5.492 | 7.172 / 7.016 |
| full_m0_mmon.uha | x | 1,262,732 | 1,263,004 | 7.075 / 7.067 | +0.1% | 1.001× | 170.41 | 5.595 / 5.492 | 7.164 / 7.016 |
| full_m1_mmoff.uha | x | 1,262,732 | 534,672 | 75.898 / 75.894 | +0.0% | 1.000× | 15.87 | 74.102 / 74.137 | 9.000 / 9.016 |
| full_m1_mmon.uha | x | 1,262,732 | 369,444 | 42.939 / 42.692 | +0.6% | 1.006× | 28.21 | 41.149 / 41.118 | 8.859 / 8.859 |
| full_m2_mmoff.uha | x | 1,262,732 | 530,925 | 75.342 / 75.074 | +0.4% | 1.004× | 16.04 | 73.577 / 73.311 | 9.000 / 9.016 |
| full_m2_mmon.uha | x | 1,262,732 | 365,950 | 42.102 / 41.686 | +1.0% | 1.010× | 28.89 | 40.390 / 40.006 | 8.859 / 8.859 |
| full_m3_mmoff.uha | x | 1,262,732 | 528,266 | 74.883 / 75.087 | -0.3% | 0.997× | 16.04 | 73.148 / 73.207 | 8.984 / 9.016 |
| full_m3_mmon.uha | x | 1,262,732 | 363,338 | 41.625 / 41.424 | +0.5% | 1.005× | 29.07 | 39.912 / 39.799 | 8.859 / 8.867 |
| full_mr.uha | x | 1,262,732 | 1,128,738 | 7.585 / 7.237 | +4.6% | 1.048× | 166.41 | 5.942 / 5.742 | 7.023 / 6.891 |
| full_mw.uha | x | 1,262,732 | 582,222 | 12.693 / 12.783 | -0.7% | 0.993× | 94.21 | 11.136 / 11.260 | 6.516 / 6.359 |
| full_mx_mmoff.uha | x | 1,262,732 | 363,983 | 201.468 / 194.911 | +3.3% | 1.034× | 6.18 | 199.312 / 192.653 | 25.812 / 25.828 |
| full_mx_mmon.uha | x | 1,262,732 | 328,976 | 216.794 / 197.341 | +9.0% | 1.099× | 6.10 | 214.130 / 195.182 | 25.781 / 25.797 |
| full_mz_mmoff.uha | x | 1,262,732 | 582,321 | 92.488 / 89.174 | +3.6% | 1.037× | 13.50 | 90.513 / 87.226 | 10.531 / 10.375 |
| full_mz_mmon.uha | x | 1,262,732 | 436,661 | 67.821 / 64.139 | +5.4% | 1.057× | 18.78 | 66.099 / 62.271 | 10.391 / 10.234 |
| lz78_md1.uha | x | 742,589 | 392,237 | 9.302 / 9.113 | +2.0% | 1.021× | 77.71 | 7.568 / 7.535 | 6.289 / 6.141 |
| lz78_md1024.uha | x | 742,589 | 338,587 | 8.416 / 8.324 | +1.1% | 1.011× | 85.08 | 6.882 / 6.726 | 6.227 / 6.078 |
| lz78_md4.uha | x | 742,589 | 356,594 | 8.671 / 8.713 | -0.5% | 0.995× | 81.28 | 7.044 / 7.101 | 6.281 / 6.125 |
| lz78_md64.uha | x | 742,589 | 338,587 | 8.263 / 8.295 | -0.4% | 0.996× | 85.38 | 6.731 / 6.827 | 6.234 / 6.078 |
| lzp_md1.uha | x | 246,461 | 34,066 | 9.377 / 8.621 | +8.1% | 1.088× | 27.26 | 7.843 / 7.006 | 5.938 / 5.797 |
| lzp_md32m.uha | x | 902,633 | 323,846 | 42.205 / 39.780 | +5.7% | 1.061× | 21.64 | 40.578 / 38.115 | 10.109 / 9.781 |
| lzp_small.uha | x | 279,651 | 43,036 | 18.699 / 16.944 | +9.4% | 1.104× | 15.74 | 16.954 / 15.091 | 6.633 / 6.469 |
| lzp_small_md1.uha | x | 279,651 | 51,937 | 19.596 / 18.445 | +5.9% | 1.062× | 14.46 | 18.062 / 16.721 | 6.156 / 6.000 |
| md1_m1.uha | x | 246,461 | 45,835 | 7.068 / 7.146 | -1.1% | 0.989× | 32.89 | 5.567 / 5.534 | 6.031 / 5.875 |
| md32m_m3.uha | x | 742,589 | 216,716 | 22.506 / 22.491 | +0.1% | 1.001× | 31.49 | 20.818 / 20.875 | 6.672 / 6.672 |
| ppm_cant.uha | x | 2,810,784 | 376,846 | 272.737 / 273.095 | -0.1% | 0.999× | 9.82 | 270.260 / 270.608 | 30.828 / 30.852 |
| ppm_kennedy.uha | x | 1,029,744 | 22,193 | 81.536 / 81.390 | +0.2% | 1.002× | 12.07 | 79.645 / 79.547 | 23.984 / 24.000 |
| ppm_md1.uha | x | 546,559 | 139,422 | 107.309 / 84.890 | +20.9% | 1.264× | 6.14 | 105.166 / 82.943 | 22.188 / 22.203 |
| ppm_md32m.uha | x | 742,589 | 203,740 | 119.904 / 115.202 | +3.9% | 1.041× | 6.15 | 117.576 / 112.942 | 23.617 / 23.641 |
| ppm_md64.uha | x | 742,589 | 204,113 | 119.784 / 115.127 | +3.9% | 1.040× | 6.15 | 117.653 / 112.816 | 22.672 / 22.703 |
| ppm_media.uha | x | 519,917 | 276,549 | 176.261 / 142.455 | +19.2% | 1.237× | 3.48 | 174.018 / 140.267 | 22.789 / 22.797 |
| pw_m2.uha | x | 246,462 | 33,180 | 6.185 / 5.989 | +3.2% | 1.033× | 39.25 | 4.531 / 4.556 | 6.031 / 5.867 |
| pwph_m2.uha | x | 246,462 | 33,180 | 6.080 / 5.835 | +4.0% | 1.042× | 40.28 | 4.519 / 4.458 | 6.031 / 5.875 |
| pwph_mx.uha | x | 406,505 | 86,391 | 67.639 / 60.121 | +11.1% | 1.125× | 6.45 | 65.681 / 58.203 | 22.328 / 22.359 |
| single_image_m0.uha | x | 90,054 | 90,129 | 4.192 / 4.130 | +1.5% | 1.015× | 20.80 | 2.558 / 2.592 | 5.977 / 5.828 |
| single_image_m1.uha | x | 90,054 | 3,488 | 6.677 / 6.635 | +0.6% | 1.006× | 12.94 | 5.182 / 5.216 | 6.000 / 5.828 |
| single_image_m2.uha | x | 90,054 | 3,488 | 6.779 / 6.850 | -1.0% | 0.990× | 12.54 | 5.261 / 5.199 | 6.000 / 5.828 |
| single_image_m3.uha | x | 90,054 | 3,488 | 6.836 / 6.922 | -1.3% | 0.988× | 12.41 | 5.187 / 5.221 | 6.000 / 5.828 |
| single_image_mx.uha | x | 90,054 | 3,475 | 26.141 / 19.194 | +26.6% | 1.362× | 4.47 | 24.015 / 17.355 | 21.266 / 21.297 |
| single_image_mz.uha | x | 90,054 | 181 | 4.278 / 4.174 | +2.4% | 1.025× | 20.57 | 2.609 / 2.603 | 5.898 / 5.750 |
| single_one_m0.uha | x | 1 | 73 | 3.842 / 3.941 | -2.6% | 0.975× | 0.00 | 2.366 / 2.373 | 5.867 / 5.719 |
| single_one_m1.uha | x | 1 | 78 | 3.908 / 3.931 | -0.6% | 0.994× | 0.00 | 2.443 / 2.383 | 5.969 / 5.797 |
| single_one_m2.uha | x | 1 | 78 | 4.112 / 4.061 | +1.2% | 1.012× | 0.00 | 2.449 / 2.458 | 5.969 / 5.797 |
| single_one_m3.uha | x | 1 | 78 | 4.002 / 4.016 | -0.4% | 0.996× | 0.00 | 2.441 / 2.452 | 5.953 / 5.797 |
| single_one_mr.uha | x | 1 | 73 | 4.356 / 4.309 | +1.1% | 1.011× | 0.00 | 2.672 / 2.549 | 5.867 / 5.734 |
| single_one_mw.uha | x | 1 | 73 | 3.799 / 3.978 | -4.7% | 0.955× | 0.00 | 2.303 / 2.339 | 5.906 / 5.750 |
| single_one_mx.uha | x | 1 | 78 | 4.972 / 4.919 | +1.1% | 1.011× | 0.00 | 3.324 / 3.302 | 20.891 / 20.922 |
| single_one_mz.uha | x | 1 | 78 | 4.022 / 3.926 | +2.4% | 1.024× | 0.00 | 2.409 / 2.391 | 5.875 / 5.734 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.980 / 4.125 | -3.7% | 0.965× | 11.56 | 2.427 / 2.443 | 5.938 / 5.781 |
| single_random_m1.uha | x | 50,000 | 50,091 | 6.399 / 6.532 | -2.1% | 0.980× | 7.30 | 4.911 / 4.939 | 6.062 / 5.891 |
| single_random_m2.uha | x | 50,000 | 50,091 | 6.591 / 6.610 | -0.3% | 0.997× | 7.21 | 4.960 / 5.014 | 6.062 / 5.891 |
| single_random_m3.uha | x | 50,000 | 50,091 | 6.624 / 6.569 | +0.8% | 1.008× | 7.26 | 4.985 / 5.034 | 6.062 / 5.891 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.925 / 3.631 | +7.5% | 1.081× | 13.13 | 2.376 / 2.240 | 5.930 / 5.797 |
| single_random_mw.uha | x | 50,000 | 53,371 | 4.129 / 4.194 | -1.6% | 0.984× | 11.37 | 2.651 / 2.702 | 5.938 / 5.797 |
| single_random_mx.uha | x | 50,000 | 50,086 | 26.416 / 14.654 | +44.5% | 1.803× | 3.25 | 24.430 / 12.725 | 21.203 / 21.203 |
| single_random_mz.uha | x | 50,000 | 52,569 | 17.855 / 17.551 | +1.7% | 1.017× | 2.72 | 16.157 / 15.878 | 5.953 / 5.812 |
| single_sound_m0.uha | x | 160,044 | 160,120 | 3.861 / 4.096 | -6.1% | 0.943× | 37.26 | 2.446 / 2.504 | 6.016 / 5.875 |
| single_sound_m1.uha | x | 160,044 | 68,240 | 12.423 / 12.275 | +1.2% | 1.012× | 12.43 | 10.727 / 10.723 | 6.094 / 5.922 |
| single_sound_m2.uha | x | 160,044 | 68,240 | 12.557 / 12.376 | +1.4% | 1.015× | 12.33 | 10.838 / 10.776 | 6.094 / 5.922 |
| single_sound_m3.uha | x | 160,044 | 68,240 | 12.379 / 12.283 | +0.8% | 1.008× | 12.43 | 10.763 / 10.727 | 6.086 / 5.922 |
| single_sound_mx.uha | x | 160,044 | 66,360 | 46.927 / 39.845 | +15.1% | 1.178× | 3.83 | 44.872 / 37.871 | 21.594 / 21.625 |
| single_sound_mz.uha | x | 160,044 | 96,184 | 12.670 / 12.163 | +4.0% | 1.042× | 12.55 | 11.123 / 10.572 | 6.062 / 5.906 |
| single_text_m0.uha | x | 246,461 | 246,534 | 4.011 / 4.134 | -3.1% | 0.970× | 56.86 | 2.565 / 2.513 | 6.125 / 5.984 |
| single_text_m1.uha | x | 246,461 | 34,980 | 5.925 / 5.963 | -0.6% | 0.994× | 39.42 | 4.329 / 4.368 | 6.031 / 5.859 |
| single_text_m2.uha | x | 246,461 | 33,157 | 5.831 / 5.837 | -0.1% | 0.999× | 40.26 | 4.220 / 4.213 | 6.031 / 5.859 |
| single_text_m3.uha | x | 246,461 | 31,119 | 5.789 / 5.763 | +0.4% | 1.005× | 40.79 | 4.134 / 4.125 | 6.016 / 5.844 |
| single_text_mr.uha | x | 246,461 | 246,534 | 4.223 / 4.288 | -1.5% | 0.985× | 54.82 | 2.540 / 2.573 | 6.141 / 6.000 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.867 / 4.845 | +0.4% | 1.004× | 48.51 | 3.293 / 3.258 | 5.938 / 5.797 |
| single_text_mx.uha | x | 246,461 | 20,105 | 24.543 / 24.278 | +1.1% | 1.011× | 9.68 | 22.809 / 22.482 | 21.734 / 21.750 |
| single_text_mz.uha | x | 246,461 | 26,591 | 7.996 / 7.062 | +11.7% | 1.132× | 33.28 | 6.339 / 5.437 | 6.180 / 6.031 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.928 / 4.050 | -3.1% | 0.970× | 23.55 | 2.384 / 2.436 | 5.984 / 5.828 |
| single_zeros_m1.uha | x | 100,000 | 91 | 4.118 / 4.105 | +0.3% | 1.003× | 23.23 | 2.660 / 2.647 | 5.984 / 5.812 |
| single_zeros_m2.uha | x | 100,000 | 91 | 4.082 / 4.224 | -3.5% | 0.966× | 22.58 | 2.652 / 2.664 | 5.977 / 5.812 |
| single_zeros_m3.uha | x | 100,000 | 91 | 4.202 / 4.245 | -1.0% | 0.990× | 22.47 | 2.670 / 2.654 | 5.984 / 5.820 |
| single_zeros_mr.uha | x | 100,000 | 86 | 4.155 / 4.361 | -5.0% | 0.953× | 21.87 | 2.627 / 2.609 | 5.875 / 5.734 |
| single_zeros_mw.uha | x | 100,000 | 88 | 4.084 / 4.098 | -0.4% | 0.996× | 23.27 | 2.467 / 2.418 | 5.875 / 5.734 |
| single_zeros_mx.uha | x | 100,000 | 90 | 5.728 / 5.702 | +0.5% | 1.005× | 16.72 | 3.955 / 3.936 | 21.258 / 21.281 |
| single_zeros_mz.uha | x | 100,000 | 90 | 4.176 / 4.160 | +0.4% | 1.004× | 22.93 | 2.526 / 2.533 | 5.906 / 5.750 |

#### UHA04 extraction versus Frozen C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz2_md64.uha | x | 742,589 | 221,765 | 29.692 / 22.664 | +23.7% | 1.310× | 31.25 | 28.271 / 21.048 | 8.828 / 6.062 |
| alz_mm_all.uha | x | 1,292,594 | 449,214 | 71.693 / 66.509 | +7.2% | 1.078× | 18.53 | 69.938 / 64.725 | 9.516 / 9.031 |
| alz_mm_b24_wav.uha | x | 30,044 | 26,852 | 8.645 / 6.968 | +19.4% | 1.241× | 4.11 | 7.090 / 5.427 | 7.984 / 5.922 |
| alz_mm_c32_bmp.uha | x | 108,054 | 8,689 | 9.180 / 8.157 | +11.2% | 1.125× | 12.63 | 7.593 / 6.718 | 8.062 / 5.859 |
| alz_mm_c3_wav.uha | x | 60,044 | 59,949 | 8.155 / 8.474 | -3.9% | 0.962× | 6.76 | 6.572 / 6.944 | 8.047 / 5.906 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,076 | 7.307 / 6.381 | +12.7% | 1.145× | 11.49 | 5.760 / 5.024 | 8.031 / 5.828 |
| alz_mm_g8_bmp.uha | x | 61,078 | 28,834 | 7.997 / 7.863 | +1.7% | 1.017× | 7.41 | 6.558 / 6.442 | 8.016 / 5.875 |
| alz_mm_m16_wav.uha | x | 60,044 | 46,398 | 8.455 / 9.064 | -7.2% | 0.933× | 6.32 | 7.025 / 7.358 | 8.031 / 5.891 |
| alz_mm_m16b_wav.uha | x | 60,044 | 41,235 | 7.747 / 7.654 | +1.2% | 1.012× | 7.48 | 6.221 / 6.257 | 8.031 / 5.891 |
| alz_mm_m8_wav.uha | x | 40,044 | 15,994 | 6.567 / 6.517 | +0.8% | 1.008× | 5.86 | 5.138 / 4.937 | 7.984 / 5.867 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 18,764 | 8.067 / 7.162 | +11.2% | 1.126× | 11.68 | 6.511 / 5.726 | 8.062 / 5.844 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 231 | 4.161 / 4.289 | -3.1% | 0.970× | 4.69 | 2.569 / 2.767 | 7.953 / 5.891 |
| alz_mm_s8_wav.uha | x | 60,044 | 31,761 | 7.890 / 8.035 | -1.8% | 0.982× | 7.13 | 6.274 / 6.501 | 8.016 / 5.875 |
| alz_mm_small_wav.uha | x | 844 | 877 | 4.376 / 4.733 | -8.2% | 0.925× | 0.17 | 2.865 / 3.033 | 7.859 / 5.828 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,905 | 6.773 / 6.811 | -0.6% | 0.994× | 5.61 | 5.246 / 5.323 | 8.000 / 5.875 |
| alz_mm_sound_wav.uha | x | 160,044 | 68,250 | 13.546 / 12.559 | +7.3% | 1.079× | 12.15 | 11.988 / 11.048 | 8.281 / 5.938 |
| alz_mm_st8_wav.uha | x | 60,044 | 24,101 | 7.398 / 7.302 | +1.3% | 1.013× | 7.84 | 5.940 / 5.874 | 8.016 / 5.875 |
| filt_exe_mw.uha | x | 1,871,283 | 1,280,362 | 22.586 / 22.313 | +1.2% | 1.012× | 79.98 | 20.760 / 20.469 | 9.484 / 8.406 |
| filt_exe_mx.uha | x | 1,871,283 | 511,354 | 270.070 / 241.069 | +10.7% | 1.120× | 7.40 | 267.753 / 238.516 | 27.375 / 27.188 |
| filt_exe_mz.uha | x | 1,871,283 | 613,114 | 113.040 / 95.339 | +15.7% | 1.186× | 18.72 | 111.358 / 93.267 | 11.719 / 12.438 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.036 / 8.170 | -1.7% | 0.984× | 119.82 | 6.592 / 6.575 | 7.984 / 5.844 |
| filt_fax_mx.uha | x | 1,026,431 | 58,818 | 39.423 / 38.887 | +1.4% | 1.014× | 25.17 | 37.512 / 36.954 | 26.000 / 24.031 |
| filt_fax_mz.uha | x | 1,026,431 | 66,788 | 13.381 / 13.220 | +1.2% | 1.012× | 74.05 | 11.737 / 11.589 | 9.547 / 9.516 |
| filt_media_mw.uha | x | 519,917 | 372,309 | 9.576 / 9.770 | -2.0% | 0.980× | 50.75 | 7.898 / 8.151 | 7.781 / 6.156 |
| filt_media_mx.uha | x | 519,917 | 276,549 | 217.676 / 143.133 | +34.2% | 1.521× | 3.46 | 215.624 / 141.018 | 26.391 / 22.797 |
| filt_media_mz.uha | x | 519,917 | 306,333 | 57.206 / 46.859 | +18.1% | 1.221× | 10.58 | 55.526 / 45.163 | 8.812 / 7.109 |
| full_m0_mmoff.uha | x | 1,262,732 | 1,263,004 | 6.160 / 7.340 | -19.2% | 0.839× | 164.06 | 4.662 / 5.564 | 9.094 / 7.016 |
| full_m0_mmon.uha | x | 1,262,732 | 1,263,004 | 6.389 / 7.302 | -14.3% | 0.875× | 164.93 | 4.692 / 5.552 | 9.094 / 7.016 |
| full_m1_mmoff.uha | x | 1,262,732 | 534,672 | 89.638 / 75.219 | +16.1% | 1.192× | 16.01 | 87.626 / 73.472 | 9.578 / 9.008 |
| full_m1_mmon.uha | x | 1,262,732 | 369,444 | 51.663 / 43.580 | +15.6% | 1.185× | 27.63 | 49.748 / 41.617 | 9.422 / 8.867 |
| full_m2_mmoff.uha | x | 1,262,732 | 530,925 | 88.317 / 75.386 | +14.6% | 1.172× | 15.97 | 86.493 / 73.736 | 9.578 / 9.016 |
| full_m2_mmon.uha | x | 1,262,732 | 365,950 | 50.412 / 41.904 | +16.9% | 1.203× | 28.74 | 48.566 / 40.156 | 9.422 / 8.859 |
| full_m3_mmoff.uha | x | 1,262,732 | 528,266 | 88.056 / 75.644 | +14.1% | 1.164× | 15.92 | 86.201 / 73.715 | 9.578 / 9.000 |
| full_m3_mmon.uha | x | 1,262,732 | 363,338 | 50.176 / 41.517 | +17.3% | 1.209× | 29.01 | 48.643 / 39.876 | 9.422 / 8.859 |
| full_mr.uha | x | 1,262,732 | 1,128,738 | 7.232 / 7.638 | -5.6% | 0.947× | 157.66 | 5.651 / 5.969 | 8.953 / 6.891 |
| full_mw.uha | x | 1,262,732 | 582,222 | 13.080 / 12.951 | +1.0% | 1.010× | 92.98 | 11.497 / 11.293 | 8.469 / 6.359 |
| full_mx_mmoff.uha | x | 1,262,732 | 363,983 | 209.481 / 194.510 | +7.1% | 1.077× | 6.19 | 207.211 / 191.759 | 26.734 / 25.828 |
| full_mx_mmon.uha | x | 1,262,732 | 328,976 | 236.812 / 197.345 | +16.7% | 1.200× | 6.10 | 234.575 / 195.053 | 26.719 / 25.797 |
| full_mz_mmoff.uha | x | 1,262,732 | 582,321 | 106.262 / 88.203 | +17.0% | 1.205× | 13.65 | 104.418 / 86.253 | 10.531 / 10.375 |
| full_mz_mmon.uha | x | 1,262,732 | 436,661 | 76.581 / 64.314 | +16.0% | 1.191× | 18.72 | 74.837 / 62.700 | 10.391 / 10.234 |
| lz78_md1.uha | x | 742,589 | 392,237 | 9.755 / 9.266 | +5.0% | 1.053× | 76.43 | 8.118 / 7.604 | 7.859 / 6.141 |
| lz78_md1024.uha | x | 742,589 | 338,587 | 8.743 / 8.475 | +3.1% | 1.032× | 83.56 | 7.167 / 6.880 | 7.875 / 6.078 |
| lz78_md4.uha | x | 742,589 | 356,594 | 9.121 / 8.569 | +6.0% | 1.064× | 82.64 | 7.529 / 7.059 | 7.844 / 6.125 |
| lz78_md64.uha | x | 742,589 | 338,587 | 8.796 / 8.439 | +4.1% | 1.042× | 83.91 | 7.300 / 6.825 | 7.875 / 6.078 |
| lzp_md1.uha | x | 246,461 | 34,066 | 8.969 / 8.488 | +5.4% | 1.057× | 27.69 | 7.484 / 6.994 | 7.953 / 5.797 |
| lzp_md32m.uha | x | 902,633 | 323,846 | 45.761 / 40.431 | +11.6% | 1.132× | 21.29 | 43.849 / 38.575 | 9.578 / 9.781 |
| lzp_small.uha | x | 279,651 | 43,036 | 14.770 / 16.881 | -14.3% | 0.875× | 15.80 | 13.069 / 15.290 | 8.328 / 6.469 |
| lzp_small_md1.uha | x | 279,651 | 51,937 | 16.997 / 18.600 | -9.4% | 0.914× | 14.34 | 15.189 / 16.839 | 7.984 / 6.000 |
| md1_m1.uha | x | 246,461 | 45,835 | 7.709 / 7.499 | +2.7% | 1.028× | 31.34 | 6.075 / 5.849 | 8.125 / 5.875 |
| md32m_m3.uha | x | 742,589 | 216,716 | 29.827 / 22.378 | +25.0% | 1.333× | 31.65 | 28.024 / 20.784 | 9.594 / 6.672 |
| ppm_cant.uha | x | 2,810,784 | 376,846 | 256.016 / 273.451 | -6.8% | 0.936× | 9.80 | 253.605 / 270.979 | 29.609 / 30.836 |
| ppm_kennedy.uha | x | 1,029,744 | 22,193 | 83.401 / 82.127 | +1.5% | 1.016× | 11.96 | 81.409 / 79.912 | 27.156 / 24.000 |
| ppm_md1.uha | x | 546,559 | 139,422 | 136.228 / 85.851 | +37.0% | 1.587× | 6.07 | 134.043 / 83.405 | 25.766 / 22.203 |
| ppm_md32m.uha | x | 742,589 | 203,740 | 119.417 / 115.193 | +3.5% | 1.037× | 6.15 | 117.180 / 113.046 | 27.000 / 23.641 |
| ppm_md64.uha | x | 742,589 | 204,113 | 119.984 / 114.947 | +4.2% | 1.044× | 6.16 | 117.683 / 112.842 | 26.047 / 22.703 |
| ppm_media.uha | x | 519,917 | 276,549 | 216.864 / 142.090 | +34.5% | 1.526× | 3.49 | 214.768 / 139.614 | 26.391 / 22.797 |
| pw_m2.uha | x | 246,462 | 33,180 | 6.371 / 6.516 | -2.3% | 0.978× | 36.07 | 4.729 / 4.866 | 8.328 / 5.859 |
| pwph_m2.uha | x | 246,462 | 33,180 | 5.905 / 6.005 | -1.7% | 0.983× | 39.14 | 4.317 / 4.478 | 8.328 / 5.859 |
| pwph_mx.uha | x | 406,505 | 86,391 | 73.917 / 60.493 | +18.2% | 1.222× | 6.41 | 71.819 / 58.310 | 26.109 / 22.359 |
| single_image_m0.uha | x | 90,054 | 90,129 | 3.847 / 4.027 | -4.7% | 0.955× | 21.33 | 2.333 / 2.398 | 7.500 / 5.828 |
| single_image_m1.uha | x | 90,054 | 3,488 | 7.421 / 6.670 | +10.1% | 1.113× | 12.88 | 5.990 / 5.168 | 8.031 / 5.828 |
| single_image_m2.uha | x | 90,054 | 3,488 | 7.548 / 6.876 | +8.9% | 1.098× | 12.49 | 5.967 / 5.152 | 8.031 / 5.828 |
| single_image_m3.uha | x | 90,054 | 3,488 | 7.419 / 6.755 | +8.9% | 1.098× | 12.71 | 5.954 / 5.201 | 8.031 / 5.844 |
| single_image_mx.uha | x | 90,054 | 3,475 | 39.653 / 19.289 | +51.4% | 2.056× | 4.45 | 37.652 / 17.343 | 25.422 / 21.297 |
| single_image_mz.uha | x | 90,054 | 181 | 4.508 / 4.269 | +5.3% | 1.056× | 20.12 | 2.733 / 2.760 | 7.859 / 5.750 |
| single_one_m0.uha | x | 1 | 73 | 3.730 / 3.878 | -4.0% | 0.962× | 0.00 | 2.225 / 2.356 | 7.406 / 5.719 |
| single_one_m1.uha | x | 1 | 78 | 3.921 / 3.980 | -1.5% | 0.985× | 0.00 | 2.311 / 2.377 | 7.844 / 5.797 |
| single_one_m2.uha | x | 1 | 78 | 3.927 / 4.071 | -3.7% | 0.965× | 0.00 | 2.321 / 2.445 | 7.844 / 5.797 |
| single_one_m3.uha | x | 1 | 78 | 4.493 / 4.790 | -6.6% | 0.938× | 0.00 | 2.692 / 2.783 | 7.844 / 5.797 |
| single_one_mr.uha | x | 1 | 73 | 3.914 / 3.911 | +0.1% | 1.001× | 0.00 | 2.255 / 2.343 | 7.406 / 5.734 |
| single_one_mw.uha | x | 1 | 73 | 3.737 / 3.877 | -3.8% | 0.964× | 0.00 | 2.193 / 2.356 | 7.406 / 5.750 |
| single_one_mx.uha | x | 1 | 78 | 4.722 / 5.172 | -9.5% | 0.913× | 0.00 | 2.956 / 3.397 | 18.172 / 20.922 |
| single_one_mz.uha | x | 1 | 78 | 4.010 / 4.049 | -1.0% | 0.990× | 0.00 | 2.331 / 2.441 | 7.766 / 5.734 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.907 / 3.966 | -1.5% | 0.985× | 12.02 | 2.326 / 2.369 | 7.469 / 5.781 |
| single_random_m1.uha | x | 50,000 | 50,091 | 6.446 / 6.653 | -3.2% | 0.969× | 7.17 | 4.918 / 4.960 | 8.047 / 5.891 |
| single_random_m2.uha | x | 50,000 | 50,091 | 6.481 / 6.636 | -2.4% | 0.977× | 7.19 | 4.907 / 4.983 | 8.047 / 5.891 |
| single_random_m3.uha | x | 50,000 | 50,091 | 6.392 / 6.504 | -1.8% | 0.983× | 7.33 | 4.896 / 4.942 | 8.047 / 5.891 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.859 / 3.701 | +4.1% | 1.043× | 12.88 | 2.289 / 2.364 | 7.469 / 5.797 |
| single_random_mw.uha | x | 50,000 | 53,371 | 4.235 / 4.307 | -1.7% | 0.983× | 11.07 | 2.672 / 2.704 | 7.469 / 5.797 |
| single_random_mx.uha | x | 50,000 | 50,086 | 32.089 / 13.949 | +56.5% | 2.300× | 3.42 | 30.217 / 12.164 | 24.781 / 21.203 |
| single_random_mz.uha | x | 50,000 | 52,569 | 23.745 / 17.609 | +25.8% | 1.348× | 2.71 | 21.976 / 15.882 | 7.969 / 5.812 |
| single_sound_m0.uha | x | 160,044 | 160,120 | 3.765 / 4.092 | -8.7% | 0.920× | 37.30 | 2.331 / 2.444 | 7.562 / 5.875 |
| single_sound_m1.uha | x | 160,044 | 68,240 | 13.411 / 12.318 | +8.2% | 1.089× | 12.39 | 11.838 / 10.723 | 8.281 / 5.922 |
| single_sound_m2.uha | x | 160,044 | 68,240 | 13.513 / 12.347 | +8.6% | 1.094× | 12.36 | 11.792 / 10.733 | 8.281 / 5.922 |
| single_sound_m3.uha | x | 160,044 | 68,240 | 13.409 / 12.190 | +9.1% | 1.100× | 12.52 | 11.787 / 10.730 | 8.281 / 5.922 |
| single_sound_mx.uha | x | 160,044 | 66,360 | 54.882 / 39.896 | +27.3% | 1.376× | 3.83 | 52.802 / 38.060 | 25.688 / 21.625 |
| single_sound_mz.uha | x | 160,044 | 96,184 | 12.899 / 12.415 | +3.7% | 1.039× | 12.29 | 11.229 / 10.658 | 7.922 / 5.906 |
| single_text_m0.uha | x | 246,461 | 246,534 | 4.030 / 4.076 | -1.1% | 0.989× | 57.67 | 2.424 / 2.492 | 7.656 / 5.984 |
| single_text_m1.uha | x | 246,461 | 34,980 | 5.813 / 5.996 | -3.2% | 0.969× | 39.20 | 4.231 / 4.387 | 8.328 / 5.859 |
| single_text_m2.uha | x | 246,461 | 33,157 | 5.773 / 5.875 | -1.8% | 0.983× | 40.00 | 4.137 / 4.306 | 8.328 / 5.859 |
| single_text_m3.uha | x | 246,461 | 31,119 | 5.649 / 5.784 | -2.4% | 0.977× | 40.64 | 3.961 / 4.125 | 8.297 / 5.844 |
| single_text_mr.uha | x | 246,461 | 246,534 | 4.164 / 4.196 | -0.8% | 0.992× | 56.01 | 2.552 / 2.515 | 7.656 / 6.000 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.845 / 4.787 | +1.2% | 1.012× | 49.10 | 3.200 / 3.330 | 7.453 / 5.797 |
| single_text_mx.uha | x | 246,461 | 20,105 | 21.596 / 24.593 | -13.9% | 0.878× | 9.56 | 19.761 / 22.569 | 19.859 / 21.750 |
| single_text_mz.uha | x | 246,461 | 26,591 | 7.396 / 7.019 | +5.1% | 1.054× | 33.49 | 5.770 / 5.399 | 8.000 / 6.031 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.770 / 3.982 | -5.6% | 0.947× | 23.95 | 2.280 / 2.392 | 7.516 / 5.828 |
| single_zeros_m1.uha | x | 100,000 | 91 | 4.052 / 4.196 | -3.5% | 0.966× | 22.73 | 2.523 / 2.698 | 8.047 / 5.812 |
| single_zeros_m2.uha | x | 100,000 | 91 | 4.198 / 4.384 | -4.4% | 0.958× | 21.75 | 2.563 / 2.716 | 8.047 / 5.828 |
| single_zeros_m3.uha | x | 100,000 | 91 | 4.137 / 4.254 | -2.8% | 0.972× | 22.42 | 2.508 / 2.719 | 8.047 / 5.812 |
| single_zeros_mr.uha | x | 100,000 | 86 | 3.948 / 4.016 | -1.7% | 0.983× | 23.75 | 2.290 / 2.364 | 7.406 / 5.734 |
| single_zeros_mw.uha | x | 100,000 | 88 | 3.926 / 4.057 | -3.3% | 0.968× | 23.51 | 2.312 / 2.432 | 7.406 / 5.734 |
| single_zeros_mx.uha | x | 100,000 | 90 | 5.074 / 5.665 | -11.7% | 0.896× | 16.83 | 3.452 / 3.934 | 18.484 / 21.281 |
| single_zeros_mz.uha | x | 100,000 | 90 | 3.994 / 4.047 | -1.3% | 0.987× | 23.57 | 2.452 / 2.562 | 7.875 / 5.750 |

#### UHA04 extraction versus Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz2_md64.uha | x | 742,589 | 221,765 | 28.860 / 22.705 | +21.3% | 1.271× | 31.19 | 27.205 / 21.054 | 5.219 / 6.062 |
| alz_mm_all.uha | x | 1,292,594 | 449,214 | 66.418 / 66.862 | -0.7% | 0.993× | 18.44 | 64.270 / 64.912 | 6.906 / 9.023 |
| alz_mm_b24_wav.uha | x | 30,044 | 26,852 | 8.218 / 6.952 | +15.4% | 1.182× | 4.12 | 6.599 / 5.453 | 5.062 / 5.922 |
| alz_mm_c32_bmp.uha | x | 108,054 | 8,689 | 8.487 / 8.293 | +2.3% | 1.023× | 12.43 | 6.909 / 6.686 | 5.016 / 5.859 |
| alz_mm_c3_wav.uha | x | 60,044 | 59,949 | 7.375 / 8.387 | -13.7% | 0.879× | 6.83 | 5.974 / 6.913 | 5.062 / 5.906 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,076 | 6.630 / 6.436 | +2.9% | 1.030× | 11.39 | 5.276 / 5.023 | 5.016 / 5.828 |
| alz_mm_g8_bmp.uha | x | 61,078 | 28,834 | 7.480 / 8.129 | -8.7% | 0.920× | 7.17 | 5.945 / 6.467 | 5.031 / 5.875 |
| alz_mm_m16_wav.uha | x | 60,044 | 46,398 | 7.932 / 8.886 | -12.0% | 0.893× | 6.44 | 6.363 / 7.338 | 5.047 / 5.891 |
| alz_mm_m16b_wav.uha | x | 60,044 | 41,235 | 6.989 / 7.730 | -10.6% | 0.904× | 7.41 | 5.558 / 6.197 | 5.047 / 5.891 |
| alz_mm_m8_wav.uha | x | 40,044 | 15,994 | 6.046 / 6.474 | -7.1% | 0.934× | 5.90 | 4.495 / 4.925 | 5.016 / 5.859 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 18,764 | 7.473 / 6.931 | +7.2% | 1.078× | 12.07 | 5.912 / 5.692 | 5.031 / 5.844 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 231 | 3.786 / 4.125 | -8.9% | 0.918× | 4.87 | 2.194 / 2.674 | 5.031 / 5.891 |
| alz_mm_s8_wav.uha | x | 60,044 | 31,761 | 7.062 / 8.044 | -13.9% | 0.878× | 7.12 | 5.633 / 6.423 | 5.031 / 5.875 |
| alz_mm_small_wav.uha | x | 844 | 877 | 3.918 / 4.204 | -7.3% | 0.932× | 0.19 | 2.281 / 2.698 | 4.984 / 5.828 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,905 | 6.270 / 6.763 | -7.9% | 0.927× | 5.65 | 4.647 / 5.314 | 5.031 / 5.875 |
| alz_mm_sound_wav.uha | x | 160,044 | 68,250 | 12.450 / 12.463 | -0.1% | 0.999× | 12.25 | 10.882 / 11.006 | 5.078 / 5.922 |
| alz_mm_st8_wav.uha | x | 60,044 | 24,101 | 6.747 / 7.434 | -10.2% | 0.908× | 7.70 | 5.226 / 5.857 | 5.031 / 5.875 |
| filt_exe_mw.uha | x | 1,871,283 | 1,280,362 | 21.324 / 21.850 | -2.5% | 0.976× | 81.67 | 19.561 / 20.302 | 6.188 / 8.406 |
| filt_exe_mx.uha | x | 1,871,283 | 511,354 | 240.731 / 239.594 | +0.5% | 1.005× | 7.45 | 238.321 / 237.320 | 25.484 / 27.188 |
| filt_exe_mz.uha | x | 1,871,283 | 613,114 | 102.753 / 96.125 | +6.5% | 1.069× | 18.57 | 100.919 / 94.359 | 9.375 / 12.453 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 7.967 / 8.139 | -2.2% | 0.979× | 120.27 | 6.361 / 6.556 | 5.047 / 5.844 |
| filt_fax_mx.uha | x | 1,026,431 | 58,818 | 38.067 / 39.513 | -3.8% | 0.963× | 24.77 | 36.000 / 37.390 | 21.969 / 24.031 |
| filt_fax_mz.uha | x | 1,026,431 | 66,788 | 11.236 / 13.029 | -16.0% | 0.862× | 75.13 | 9.551 / 11.523 | 7.000 / 9.516 |
| filt_media_mw.uha | x | 519,917 | 372,309 | 8.656 / 9.711 | -12.2% | 0.891× | 51.06 | 7.045 / 8.120 | 5.297 / 6.156 |
| filt_media_mx.uha | x | 519,917 | 276,549 | 184.988 / 143.408 | +22.5% | 1.290× | 3.46 | 183.014 / 141.265 | 22.438 / 22.797 |
| filt_media_mz.uha | x | 519,917 | 306,333 | 52.186 / 46.784 | +10.4% | 1.115× | 10.60 | 49.817 / 45.093 | 6.219 / 7.109 |
| full_m0_mmoff.uha | x | 1,262,732 | 1,263,004 | 5.563 / 6.892 | -23.9% | 0.807× | 174.72 | 3.903 / 5.464 | 6.156 / 7.016 |
| full_m0_mmon.uha | x | 1,262,732 | 1,263,004 | 5.368 / 7.091 | -32.1% | 0.757× | 169.83 | 3.833 / 5.534 | 6.156 / 7.016 |
| full_m1_mmoff.uha | x | 1,262,732 | 534,672 | 86.447 / 75.870 | +12.2% | 1.139× | 15.87 | 84.845 / 74.161 | 6.953 / 9.000 |
| full_m1_mmon.uha | x | 1,262,732 | 369,444 | 48.178 / 42.922 | +10.9% | 1.122× | 28.06 | 46.245 / 41.213 | 6.797 / 8.875 |
| full_m2_mmoff.uha | x | 1,262,732 | 530,925 | 85.712 / 75.553 | +11.9% | 1.134× | 15.94 | 84.108 / 73.705 | 6.953 / 9.000 |
| full_m2_mmon.uha | x | 1,262,732 | 365,950 | 47.200 / 41.864 | +11.3% | 1.127× | 28.77 | 45.446 / 40.083 | 6.797 / 8.867 |
| full_m3_mmoff.uha | x | 1,262,732 | 528,266 | 86.197 / 76.906 | +10.8% | 1.121× | 15.66 | 84.433 / 74.905 | 6.953 / 9.000 |
| full_m3_mmon.uha | x | 1,262,732 | 363,338 | 46.919 / 41.564 | +11.4% | 1.129× | 28.97 | 45.084 / 39.882 | 6.797 / 8.875 |
| full_mr.uha | x | 1,262,732 | 1,128,738 | 6.517 / 7.787 | -19.5% | 0.837× | 154.64 | 4.792 / 6.177 | 6.016 / 6.891 |
| full_mw.uha | x | 1,262,732 | 582,222 | 12.824 / 12.754 | +0.5% | 1.005× | 94.42 | 11.131 / 11.315 | 5.500 / 6.359 |
| full_mx_mmoff.uha | x | 1,262,732 | 363,983 | 211.123 / 193.525 | +8.3% | 1.091× | 6.22 | 208.889 / 191.006 | 24.766 / 25.828 |
| full_mx_mmon.uha | x | 1,262,732 | 328,976 | 230.626 / 200.425 | +13.1% | 1.151× | 6.01 | 228.375 / 198.012 | 24.734 / 25.797 |
| full_mz_mmoff.uha | x | 1,262,732 | 582,321 | 96.585 / 88.975 | +7.9% | 1.086× | 13.53 | 94.758 / 87.120 | 7.953 / 10.375 |
| full_mz_mmon.uha | x | 1,262,732 | 436,661 | 67.276 / 64.810 | +3.7% | 1.038× | 18.58 | 65.477 / 62.880 | 7.812 / 10.234 |
| lz78_md1.uha | x | 742,589 | 392,237 | 8.856 / 8.599 | +2.9% | 1.030× | 82.36 | 7.329 / 7.027 | 5.312 / 6.141 |
| lz78_md1024.uha | x | 742,589 | 338,587 | 8.454 / 8.309 | +1.7% | 1.017× | 85.23 | 6.902 / 6.821 | 5.266 / 6.078 |
| lz78_md4.uha | x | 742,589 | 356,594 | 8.703 / 8.642 | +0.7% | 1.007× | 81.95 | 7.211 / 7.125 | 5.297 / 6.125 |
| lz78_md64.uha | x | 742,589 | 338,587 | 8.509 / 8.412 | +1.1% | 1.011× | 84.19 | 6.868 / 6.766 | 5.266 / 6.078 |
| lzp_md1.uha | x | 246,461 | 34,066 | 7.361 / 8.578 | -16.5% | 0.858× | 27.40 | 5.810 / 6.967 | 5.391 / 5.797 |
| lzp_md32m.uha | x | 902,633 | 323,846 | 36.987 / 39.853 | -7.7% | 0.928× | 21.60 | 35.354 / 38.035 | 7.000 / 9.781 |
| lzp_small.uha | x | 279,651 | 43,036 | 12.389 / 17.552 | -41.7% | 0.706× | 15.20 | 10.606 / 15.497 | 5.656 / 6.484 |
| lzp_small_md1.uha | x | 279,651 | 51,937 | 14.025 / 18.550 | -32.3% | 0.756× | 14.38 | 12.133 / 16.723 | 5.438 / 6.000 |
| md1_m1.uha | x | 246,461 | 45,835 | 6.784 / 7.128 | -5.1% | 0.952× | 32.97 | 5.210 / 5.570 | 5.047 / 5.875 |
| md32m_m3.uha | x | 742,589 | 216,716 | 28.610 / 22.536 | +21.2% | 1.270× | 31.42 | 26.823 / 20.756 | 5.750 / 6.672 |
| ppm_cant.uha | x | 2,810,784 | 376,846 | 247.313 / 273.883 | -10.7% | 0.903× | 9.79 | 244.760 / 271.570 | 28.266 / 30.852 |
| ppm_kennedy.uha | x | 1,029,744 | 22,193 | 82.273 / 81.466 | +1.0% | 1.010× | 12.05 | 80.312 / 79.557 | 23.188 / 24.000 |
| ppm_md1.uha | x | 546,559 | 139,422 | 133.212 / 84.747 | +36.4% | 1.572× | 6.15 | 131.294 / 82.721 | 21.812 / 22.203 |
| ppm_md32m.uha | x | 742,589 | 203,740 | 132.571 / 116.175 | +12.4% | 1.141× | 6.10 | 130.226 / 114.135 | 23.094 / 23.641 |
| ppm_md64.uha | x | 742,589 | 204,113 | 132.113 / 114.632 | +13.2% | 1.152× | 6.18 | 130.004 / 112.543 | 22.141 / 22.703 |
| ppm_media.uha | x | 519,917 | 276,549 | 184.462 / 142.136 | +22.9% | 1.298× | 3.49 | 182.398 / 139.811 | 22.438 / 22.797 |
| pw_m2.uha | x | 246,462 | 33,180 | 5.536 / 5.990 | -8.2% | 0.924× | 39.24 | 3.926 / 4.485 | 5.047 / 5.859 |
| pwph_m2.uha | x | 246,462 | 33,180 | 5.237 / 6.198 | -18.4% | 0.845× | 37.92 | 3.881 / 4.569 | 5.047 / 5.867 |
| pwph_mx.uha | x | 406,505 | 86,391 | 90.741 / 60.402 | +33.4% | 1.502× | 6.42 | 88.657 / 58.384 | 22.141 / 22.359 |
| single_image_m0.uha | x | 90,054 | 90,129 | 3.755 / 4.273 | -13.8% | 0.879× | 20.10 | 2.203 / 2.669 | 5.016 / 5.828 |
| single_image_m1.uha | x | 90,054 | 3,488 | 6.609 / 6.834 | -3.4% | 0.967× | 12.57 | 4.990 / 5.207 | 5.016 / 5.828 |
| single_image_m2.uha | x | 90,054 | 3,488 | 6.618 / 6.806 | -2.8% | 0.972× | 12.62 | 5.042 / 5.245 | 5.016 / 5.828 |
| single_image_m3.uha | x | 90,054 | 3,488 | 6.590 / 6.897 | -4.7% | 0.955× | 12.45 | 5.167 / 5.213 | 5.016 / 5.828 |
| single_image_mx.uha | x | 90,054 | 3,475 | 28.377 / 19.110 | +32.7% | 1.485× | 4.49 | 26.518 / 17.270 | 21.391 / 21.297 |
| single_image_mz.uha | x | 90,054 | 181 | 3.637 / 4.028 | -10.8% | 0.903× | 21.32 | 2.184 / 2.518 | 5.297 / 5.750 |
| single_one_m0.uha | x | 1 | 73 | 3.531 / 3.735 | -5.8% | 0.945× | 0.00 | 1.968 / 2.340 | 4.906 / 5.719 |
| single_one_m1.uha | x | 1 | 78 | 3.479 / 3.919 | -12.7% | 0.888× | 0.00 | 2.015 / 2.467 | 4.969 / 5.797 |
| single_one_m2.uha | x | 1 | 78 | 3.606 / 4.094 | -13.5% | 0.881× | 0.00 | 2.004 / 2.466 | 4.969 / 5.797 |
| single_one_m3.uha | x | 1 | 78 | 3.544 / 3.967 | -11.9% | 0.893× | 0.00 | 1.984 / 2.417 | 4.969 / 5.797 |
| single_one_mr.uha | x | 1 | 73 | 3.438 / 3.947 | -14.8% | 0.871× | 0.00 | 1.937 / 2.406 | 4.906 / 5.734 |
| single_one_mw.uha | x | 1 | 73 | 3.579 / 3.826 | -6.9% | 0.935× | 0.00 | 1.954 / 2.358 | 4.906 / 5.750 |
| single_one_mx.uha | x | 1 | 78 | 4.250 / 4.924 | -15.9% | 0.863× | 0.00 | 2.540 / 3.344 | 14.141 / 20.922 |
| single_one_mz.uha | x | 1 | 78 | 3.411 / 4.022 | -17.9% | 0.848× | 0.00 | 2.000 / 2.423 | 5.062 / 5.734 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.874 / 4.381 | -13.1% | 0.884× | 10.88 | 2.210 / 2.638 | 4.969 / 5.781 |
| single_random_m1.uha | x | 50,000 | 50,091 | 5.961 / 6.393 | -7.3% | 0.932× | 7.46 | 4.288 / 4.946 | 5.062 / 5.891 |
| single_random_m2.uha | x | 50,000 | 50,091 | 5.936 / 6.391 | -7.7% | 0.929× | 7.46 | 4.326 / 4.968 | 5.062 / 5.891 |
| single_random_m3.uha | x | 50,000 | 50,091 | 5.978 / 6.536 | -9.3% | 0.915× | 7.30 | 4.385 / 4.994 | 5.062 / 5.906 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.520 / 3.927 | -11.5% | 0.896× | 12.14 | 1.988 / 2.389 | 4.969 / 5.797 |
| single_random_mw.uha | x | 50,000 | 53,371 | 3.944 / 4.183 | -6.1% | 0.943× | 11.40 | 2.406 / 2.680 | 4.984 / 5.797 |
| single_random_mx.uha | x | 50,000 | 50,086 | 28.091 / 14.164 | +49.6% | 1.983× | 3.37 | 26.093 / 12.207 | 20.750 / 21.203 |
| single_random_mz.uha | x | 50,000 | 52,569 | 23.059 / 17.585 | +23.7% | 1.311× | 2.71 | 21.314 / 15.909 | 5.297 / 5.812 |
| single_sound_m0.uha | x | 160,044 | 160,120 | 3.546 / 4.010 | -13.1% | 0.884× | 38.06 | 1.999 / 2.393 | 5.062 / 5.875 |
| single_sound_m1.uha | x | 160,044 | 68,240 | 12.348 / 12.411 | -0.5% | 0.995× | 12.30 | 10.758 / 10.763 | 5.078 / 5.930 |
| single_sound_m2.uha | x | 160,044 | 68,240 | 12.315 / 12.389 | -0.6% | 0.994× | 12.32 | 10.697 / 10.761 | 5.078 / 5.922 |
| single_sound_m3.uha | x | 160,044 | 68,240 | 12.292 / 12.473 | -1.5% | 0.985× | 12.24 | 10.794 / 10.812 | 5.078 / 5.922 |
| single_sound_mx.uha | x | 160,044 | 66,360 | 50.562 / 39.924 | +21.0% | 1.266× | 3.82 | 48.608 / 37.959 | 21.641 / 21.625 |
| single_sound_mz.uha | x | 160,044 | 96,184 | 10.572 / 12.354 | -16.9% | 0.856× | 12.35 | 8.774 / 10.622 | 5.422 / 5.906 |
| single_text_m0.uha | x | 246,461 | 246,534 | 3.709 / 4.017 | -8.3% | 0.923× | 58.51 | 2.091 / 2.450 | 5.172 / 5.984 |
| single_text_m1.uha | x | 246,461 | 34,980 | 5.485 / 6.130 | -11.8% | 0.895× | 38.34 | 3.800 / 4.396 | 5.047 / 5.859 |
| single_text_m2.uha | x | 246,461 | 33,157 | 5.343 / 5.869 | -9.9% | 0.910× | 40.05 | 3.733 / 4.260 | 5.047 / 5.867 |
| single_text_m3.uha | x | 246,461 | 31,119 | 5.538 / 6.188 | -11.7% | 0.895× | 37.98 | 3.931 / 4.442 | 5.031 / 5.844 |
| single_text_mr.uha | x | 246,461 | 246,534 | 3.806 / 4.166 | -9.5% | 0.914× | 56.43 | 2.183 / 2.502 | 5.172 / 6.000 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.586 / 4.925 | -7.4% | 0.931× | 47.72 | 2.903 / 3.262 | 4.984 / 5.797 |
| single_text_mx.uha | x | 246,461 | 20,105 | 43.730 / 24.373 | +44.3% | 1.794× | 9.64 | 41.692 / 22.588 | 15.828 / 21.750 |
| single_text_mz.uha | x | 246,461 | 26,591 | 6.056 / 6.959 | -14.9% | 0.870× | 33.77 | 4.535 / 5.369 | 5.453 / 6.031 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.822 / 4.046 | -5.8% | 0.945× | 23.57 | 2.239 / 2.480 | 5.016 / 5.828 |
| single_zeros_m1.uha | x | 100,000 | 91 | 3.846 / 4.255 | -10.6% | 0.904× | 22.42 | 2.231 / 2.740 | 5.000 / 5.812 |
| single_zeros_m2.uha | x | 100,000 | 91 | 3.624 / 4.280 | -18.1% | 0.847× | 22.28 | 2.162 / 2.691 | 5.000 / 5.812 |
| single_zeros_m3.uha | x | 100,000 | 91 | 4.103 / 4.842 | -18.0% | 0.847× | 19.70 | 2.396 / 3.086 | 5.000 / 5.812 |
| single_zeros_mr.uha | x | 100,000 | 86 | 3.516 / 3.967 | -12.8% | 0.886× | 24.04 | 1.991 / 2.437 | 4.906 / 5.734 |
| single_zeros_mw.uha | x | 100,000 | 88 | 3.666 / 3.847 | -4.9% | 0.953× | 24.79 | 2.000 / 2.353 | 4.922 / 5.734 |
| single_zeros_mx.uha | x | 100,000 | 90 | 4.895 / 5.537 | -13.1% | 0.884× | 17.22 | 3.151 / 3.916 | 14.453 / 21.281 |
| single_zeros_mz.uha | x | 100,000 | 90 | 3.750 / 4.133 | -10.2% | 0.908× | 23.08 | 2.163 / 2.575 | 5.328 / 5.750 |

### UHA02 path-limited decoder+CRC controls (`t`)

#### Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R02EXE0.UHA | t | 1,754,079 | 1,754,350 | 3.876 / 3.799 | +2.0% | 1.020× | 440.33 | 2.470 / 2.456 | 5.836 / 5.859 |
| R02EXE1.UHA | t | 1,754,079 | 541,818 | 40.190 / 37.636 | +6.4% | 1.068× | 44.45 | 38.724 / 36.046 | 6.906 / 6.922 |
| R02EXE2.UHA | t | 1,754,079 | 540,683 | 40.323 / 37.466 | +7.1% | 1.076× | 44.65 | 38.821 / 35.905 | 6.906 / 6.922 |
| R02EXE3.UHA | t | 1,754,079 | 538,749 | 40.214 / 37.271 | +7.3% | 1.079× | 44.88 | 38.633 / 35.733 | 6.891 / 6.906 |
| R02EXE4.UHA | t | 1,754,079 | 1,689,375 | 5.409 / 5.424 | -0.3% | 0.997× | 308.41 | 4.107 / 4.098 | 5.773 / 5.797 |
| R02EXE5.UHA | t | 1,754,079 | 1,237,408 | 14.893 / 15.326 | -2.9% | 0.972× | 109.15 | 13.560 / 13.830 | 5.469 / 5.484 |
| R02MED0.UHA | t | 519,917 | 520,179 | 3.353 / 3.370 | -0.5% | 0.995× | 147.12 | 1.968 / 1.956 | 3.461 / 3.484 |
| R02MED1.UHA | t | 519,917 | 311,369 | 18.312 / 17.142 | +6.4% | 1.068× | 28.93 | 16.860 / 15.605 | 3.977 / 3.984 |
| R02MED2.UHA | t | 519,917 | 311,357 | 18.207 / 17.196 | +5.6% | 1.059× | 28.83 | 16.669 / 15.781 | 3.969 / 3.984 |
| R02MED3.UHA | t | 519,917 | 311,365 | 18.173 / 17.078 | +6.0% | 1.064× | 29.03 | 16.767 / 15.761 | 3.969 / 3.984 |
| R02MED4.UHA | t | 519,917 | 521,011 | 3.430 / 3.472 | -1.2% | 0.988× | 142.82 | 2.028 / 2.057 | 3.469 / 3.484 |
| R02MED5.UHA | t | 519,917 | 531,669 | 5.939 / 5.988 | -0.8% | 0.992× | 82.81 | 4.605 / 4.537 | 3.609 / 3.625 |

#### Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R02EXE0.UHA | t | 1,754,079 | 1,754,350 | 3.640 / 3.982 | -9.4% | 0.914× | 420.12 | 2.254 / 2.533 | 5.531 / 5.859 |
| R02EXE1.UHA | t | 1,754,079 | 541,818 | 31.943 / 37.523 | -17.5% | 0.851× | 44.58 | 30.385 / 36.060 | 6.359 / 6.922 |
| R02EXE2.UHA | t | 1,754,079 | 540,683 | 31.410 / 37.290 | -18.7% | 0.842× | 44.86 | 29.944 / 35.797 | 6.359 / 6.922 |
| R02EXE3.UHA | t | 1,754,079 | 538,749 | 31.182 / 37.169 | -19.2% | 0.839× | 45.01 | 29.809 / 35.794 | 6.344 / 6.906 |
| R02EXE4.UHA | t | 1,754,079 | 1,689,375 | 5.819 / 5.507 | +5.4% | 1.057× | 303.75 | 4.362 / 4.104 | 5.469 / 5.797 |
| R02EXE5.UHA | t | 1,754,079 | 1,237,408 | 17.264 / 15.045 | +12.9% | 1.147× | 111.19 | 15.898 / 13.652 | 5.219 / 5.484 |
| R02MED0.UHA | t | 519,917 | 520,179 | 3.081 / 3.364 | -9.2% | 0.916× | 147.37 | 1.734 / 1.992 | 3.156 / 3.484 |
| R02MED1.UHA | t | 519,917 | 311,369 | 14.944 / 16.959 | -13.5% | 0.881× | 29.24 | 13.495 / 15.594 | 3.766 / 3.984 |
| R02MED2.UHA | t | 519,917 | 311,357 | 15.742 / 18.021 | -14.5% | 0.874× | 27.51 | 14.132 / 16.434 | 3.766 / 3.984 |
| R02MED3.UHA | t | 519,917 | 311,365 | 15.007 / 17.187 | -14.5% | 0.873× | 28.85 | 13.545 / 15.725 | 3.766 / 3.984 |
| R02MED4.UHA | t | 519,917 | 521,011 | 3.421 / 3.442 | -0.6% | 0.994× | 144.06 | 2.047 / 2.046 | 3.156 / 3.484 |
| R02MED5.UHA | t | 519,917 | 531,669 | 6.805 / 6.004 | +11.8% | 1.134× | 82.59 | 5.444 / 4.560 | 3.359 / 3.625 |

### Existing derived run controls

These six task-3 fixtures retain the original100,000 zero-byte file and metadata
but split one continuing99,744-byte run and a256-byte terminal run. Stable modes
0/1/5 exercise batching; cycling modes2/3/4 remain scalar. They are derived,
not original-produced archives. The isolated reset microbenchmark from task 4
remains historical explanatory evidence; this checkpoint reports fresh CLI times.

#### Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| run-continuing-mode0.uha | x | 100,000 | 97 | 3.657 / 3.502 | +4.2% | 1.044× | 27.23 | 2.333 / 2.176 | 2.930 / 2.953 |
| run-continuing-mode1.uha | x | 100,000 | 97 | 3.677 / 3.473 | +5.5% | 1.059× | 27.46 | 2.448 / 2.146 | 2.930 / 2.953 |
| run-continuing-mode2.uha | x | 100,000 | 97 | 3.739 / 3.776 | -1.0% | 0.990× | 25.26 | 2.366 / 2.403 | 2.922 / 2.938 |
| run-continuing-mode3.uha | x | 100,000 | 97 | 3.749 / 3.766 | -0.5% | 0.995× | 25.32 | 2.373 / 2.401 | 2.938 / 2.938 |
| run-continuing-mode4.uha | x | 100,000 | 97 | 3.734 / 3.755 | -0.6% | 0.994× | 25.40 | 2.423 / 2.376 | 2.922 / 2.938 |
| run-continuing-mode5.uha | x | 100,000 | 97 | 3.845 / 3.498 | +9.0% | 1.099× | 27.26 | 2.445 / 2.177 | 2.938 / 2.953 |

#### Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| run-continuing-mode0.uha | x | 100,000 | 97 | 3.157 / 3.503 | -11.0% | 0.901× | 27.23 | 1.830 / 2.136 | 2.484 / 2.953 |
| run-continuing-mode1.uha | x | 100,000 | 97 | 3.388 / 3.486 | -2.9% | 0.972× | 27.35 | 2.019 / 2.170 | 2.484 / 2.953 |
| run-continuing-mode2.uha | x | 100,000 | 97 | 3.268 / 3.733 | -14.2% | 0.876× | 25.55 | 2.005 / 2.389 | 2.484 / 2.938 |
| run-continuing-mode3.uha | x | 100,000 | 97 | 3.397 / 3.776 | -11.2% | 0.900× | 25.26 | 1.989 / 2.442 | 2.484 / 2.938 |
| run-continuing-mode4.uha | x | 100,000 | 97 | 3.343 / 3.819 | -14.3% | 0.875× | 24.97 | 1.991 / 2.413 | 2.484 / 2.938 |
| run-continuing-mode5.uha | x | 100,000 | 97 | 3.303 / 3.490 | -5.6% | 0.947× | 27.33 | 1.870 / 2.149 | 2.484 / 2.953 |

## Confirmation of noisy controls

After all primary and derived timing finished, eleven comparisons were repeated:
all six starting-Rust controls with an absolute elapsed difference above 3%, plus
the unusually slow mixed LZP extraction versus frozen C, and all four original-legacy
starting-Rust extraction costs above 5%. No source/binary changes
were made. Each repeat again uses one warmup and eight alternating pairs. Primary
samples/tables are unchanged; these additional results expose uncertainty rather
than replacing an unfavorable round. Long-run RLE's primary elapsed outlier had
near-neutral CPU time, motivating the repeat.

| Workload | Reference | Operation | Primary elapsed change | Repeat elapsed change | Repeat CPU change |
| --- | --- | --- | --- | --- | --- |
| standard/mr | Starting Rust | extract | +5.2% | +0.1% | +1.0% |
| standard/mx | Starting Rust | extract | +4.5% | +0.2% | +0.2% |
| rle/mr-runs | Starting Rust | compress | +3.9% | -0.7% | -0.2% |
| rle/mr-runs | Starting Rust | extract | +30.2% | -0.1% | -0.1% |
| rle/mr-escapes | Starting Rust | compress | -6.8% | +6.5% | +0.2% |
| rle/mr-short-runs | Starting Rust | compress | +3.8% | +8.2% | +1.0% |
| standard/mz | Frozen C | extract | +8.5% | +2.2% | +2.0% |
| legacy02/R02RAND2.UHA | Starting Rust | x | +5.1% | +0.4% | +2.8% |
| legacy03/single_image_m0.uha | Starting Rust | x | +7.0% | +0.7% | +1.3% |
| legacy03/single_zeros_m2.uha | Starting Rust | x | +5.5% | +0.4% | +0.7% |
| legacy04/single_sound_m0.uha | Starting Rust | x | +6.1% | +0.6% | +0.7% |

The long-run RLE extraction outlier falls from +30.2% elapsed to -0.1%, with
-0.1% CPU on repeat. Escape-heavy RLE compression changes sign (-6.8% to +6.5%),
while four-byte-run compression remains slower (+3.8% to +8.2% elapsed) with only
+1.0% CPU on repeat. These elapsed costs remain visible as I/O/scheduling-sensitive
results, not a demonstrated new codec cost. Mixed LZP extraction still favors
frozen C by 2.2% elapsed / 2.0% CPU in the repeat. All four legacy elapsed outliers
fall below 1%; UHA02 RAND2 still has +2.8% CPU, consistent with retaining the
earlier tasks' small-control tradeoff. No primary sample is removed or replaced.

The full repeat metrics follow; all raw samples and ranges are also in JSON.

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| standard/mr | extract | 12,582,912 | 11,989,041 | 17.386 / 17.396 | -0.1% | 0.999× | 689.81 | 15.082 / 15.239 | 29.438 / 29.453 |
| standard/mx | extract | 12,582,912 | 3,722,562 | 1975.113 / 1978.849 | -0.2% | 0.998× | 6.06 | 1972.720 / 1976.364 | 54.906 / 54.891 |
| rle/mr-runs | compress | 16,777,216 | 1,356 / 1,356 | 18.338 / 18.204 | +0.7% | 1.007× | 878.92 | 16.325 / 16.301 | 37.984 / 38.000 |
| rle/mr-runs | extract | 16,777,216 | 1,356 | 11.662 / 11.648 | +0.1% | 1.001× | 1373.65 | 9.434 / 9.422 | 21.938 / 21.969 |
| rle/mr-escapes | compress | 16,777,216 | 33,554,506 / 33,554,506 | 56.952 / 60.658 | -6.5% | 0.939× | 263.77 | 53.497 / 53.623 | 69.984 / 70.000 |
| rle/mr-short-runs | compress | 16,777,216 | 12,582,989 / 12,582,989 | 31.838 / 34.435 | -8.2% | 0.925× | 464.65 | 27.564 / 27.840 | 49.984 / 50.000 |
| standard/mz | extract | 12,582,912 | 4,559,392 | 473.250 / 483.844 | -2.2% | 0.978× | 24.80 | 471.019 / 480.379 | 26.000 / 26.391 |
| legacy02/R02RAND2.UHA | x | 50,000 | 50,104 | 4.501 / 4.520 | -0.4% | 0.996× | 10.55 | 3.075 / 3.162 | 2.875 / 2.891 |
| legacy03/single_image_m0.uha | x | 90,054 | 90,129 | 3.794 / 3.819 | -0.7% | 0.993× | 22.49 | 2.402 / 2.433 | 6.000 / 6.016 |
| legacy03/single_zeros_m2.uha | x | 100,000 | 90 | 3.787 / 3.803 | -0.4% | 0.996× | 25.08 | 2.400 / 2.416 | 5.977 / 6.000 |
| legacy04/single_sound_m0.uha | x | 160,044 | 160,120 | 3.827 / 3.851 | -0.6% | 0.994× | 39.64 | 2.403 / 2.421 | 6.031 / 5.875 |

## Review of retained work and limits

- [Task 1](legacy-neon-01.md): direct excluded-mass calculation only for UHA04 PPM
  cost queries; shared production helper and actual decoder decisions preserved.
  Its own record retains large random/image/small-dictionary gains and neutral text.
- [Task 2](legacy-neon-02.md): bounded UHA02 bit buffering and bulk normalization,
  exact EOF/partial-state behavior. Its retained EXE gain came with a confirmed
  roughly 3.1% small-image cost; both trials and repeats remain available.
- [Task 3](legacy-neon-03.md): stable-context run updates split exactly at rescales,
  with dictionary wrap and terminal-update omissions preserved. Derived gains
  coexist with mostly neutral originals and approximately 3% random-control costs.
  The outlining variant was rejected; neither its source nor timing is hidden.
- [Task 4](legacy-neon-04.md): sixteen UHA04 LZP suffix groups preserve all counts,
  exclusions, zero plateaus and interval order; summary storage falls 158,400 bytes
  (154.7 KiB). The isolated reset improvement and observed RSS are distinct metrics.

Full-state/scalar-oracle tests, independent fixtures and source checks found no
new correctness issue. The accepted source is unchanged throughout acceptance.
These are portable algorithm/layout changes; no explicit NEON speedup is claimed.
Modern throughput gains versus C largely predate tasks 1–4; use the starting-Rust
series to assess this checkpoint and earlier reports for isolated attribution.
Do not add or compound percentages across experiments. Slower cases remain in
all tables, including startup-sensitive small inputs and C-favored PPM/LZP/RLE
or filesystem controls. No universal codec/platform advantage is claimed.

## Reproduction and resumption

Run from the performance checkout. The full initial dirty-source archive/index/
diff snapshot is `build/legacy-neon-29/initial/`; accepted sources/binary identities
and pre-test validation checkpoints remain under `build/legacy-neon-29/`.
`RESUME.md`, per-command statuses, per-sample checkpoints and immutable prior-task
artifacts let another chat continue without restarting completed checks.

```sh
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true \
  python3 build/legacy-neon-29/validate.py
python3 build/legacy-neon-29/modern.py preflight
python3 build/legacy-neon-29/legacy.py preflight
python3 build/legacy-neon-29/benchmark-all.py
python3 build/legacy-neon-29/derived.py
python3 build/legacy-neon-29/confirm.py
python3 build/legacy-neon-29/verify-complete.py
```

Never launch another copy while a stage is active. Successful commands and
samples resume only against the pinned identities. The JSON includes exact
commands/cwds, input/oracle hashes, all raw metrics and reproduction script source.
Local scripts use the preserved task 15 recipe/input directories and task 3 derived
fixtures. The full 731 replay needs the separately retained741-artifact reference
bundle. See the [developer guide](../../tools/uharc-dev/README.md) for preparing
inputs and running a fresh standard benchmark in a new directory on another host.
Keep each historical reference executable intact and label any rebuilt baseline.

Provenance remains credited to the original UHARC binaries and our UPX/Ghidra
analysis, [seb3773's reconstruction](https://github.com/seb3773/uharc), and its
legacy sources; see [Origins and credits](../../README.md#origins-and-credits).
