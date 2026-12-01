# Legacy/NEON task 29 — Final acceptance after all experiments

Date: 2026-12-01. Fresh acceptance of tasks 1–28, on source commit
`d1110452ebc5ab576e400d2c5fa87604b7df49d9`, branch `codex/legacy-neon-experiments`.
No production changes were needed for this acceptance. The historical
[pre-merge checkpoint after task 4](legacy-neon-29.md) remains intact.
[Structured evidence](legacy-neon-29-final.json) contains raw samples, commands,
input/source/executable identities, correctness gates and reproduction scripts.

The combined campaign produces repeatable, workload-specific gains. On the 12 MiB mixed
corpus, ALZ fast/normal/best compression takes **8.44% / 6.79% / 6.50% less elapsed time**
than campaign-start Rust; confirmations give **7.82% / 6.58% / 6.38%**. Full-Mozilla
compression improves **3.97%, then 3.90%**. ALZ extraction and mixed PPM/LZ78 remain
essentially unchanged; mixed LZP differences around 1–1.5% remain provisional.

The larger targeted gains also repeat. Against campaign-start Rust, confirmation CPU
reductions are **34.89%** for 16 MiB RLE runs, **30.86%** for 14 MiB repetitive LZP
compression, **34.44% / 33.13%** for long-source / wrapping LZP extraction, and
**28.66% / 32.68%** for stride-3 multimedia LZP compression / extraction. Corresponding
elapsed reductions are **31.07%, 29.20%, 27.48% / 25.22%, and 24.67% / 28.10%**.
These measure combined changes directly; they are not sums of isolated task percentages
or a general NEON speedup. The executable sparse control combines marker scanning and
LZP improvements, so its larger final gain is not attributable to either mechanism alone.

Legacy results differ by family. UHA04 LZP's unweighted original-archive extraction
ratio is **1.34× versus starting Rust**, **1.40× versus frozen C**, and **1.22× versus
newer C**. UHA04 PPM is **1.13×** versus starting Rust. UHA02 executable combined-mode
controls repeat **10.54–11.40%** less elapsed time, but tiny and general original cases
remain mixed. The UHA02 newer-C family summaries exclude its incorrect EXE/MED paths and
therefore use a different set of archives. No broad UHA02 gain over C is claimed.

Memory remains a practical benefit against frozen C: full-Mozilla ALZ compression uses
**408.55 MiB median peak RSS versus 619.59 MiB**, with **8.02% less elapsed time**.
This is whole-process memory, distinct from task 4's fixed 154.7 KiB table-storage reduction.
The final executable is **17,072 bytes larger** than campaign-start Rust; no new dependency
or target-specific dispatch was added.

Costs remain visible. STORE with 1,024 files is essentially unchanged versus starting
Rust, but extraction takes **44.91% more time than frozen C**; versus newer C, compression
and extraction take **340.09% / 94.42% more time**. Dickens PPM compression/extraction
cost **14.73% / 17.73%** versus newer C. Escape-heavy RLE extraction costs **22.15%**
versus frozen C and **28.42%** versus newer C. Mixed LZP extraction costs **2.02–3.03%**
versus C. These are reference-specific results, not regressions introduced by this campaign.

The fresh skewed-LZP extraction regression did not repeat: its confirmation is **0.59%
less elapsed / 0.84% less CPU** than starting Rust. The one-byte UHA03 STORE outlier repeats
at **3.00% more elapsed but 3.83% less CPU** and remains startup/IO-sensitive. The table-heavy
executable control repeats at **2.33% more elapsed / 0.54% more CPU**. All primary samples
remain in the report, including unfavorable results. The isolated task reports preserve
additional measured tradeoffs; final campaign totals do not erase those observations.

## Acceptance and scope

- All **741 frozen artifacts** passed their audit; **731/731 modern parity cases**
  passed using the exact final executable. Only archive creation time and its
  dependent header checksum are normalized; payloads and compression choices remain exact.
- All **219 original legacy archives** passed test and filesystem extraction:
  48 UHA02, 68 UHA03 and 103 UHA04. Six existing task-3 derived run controls passed
  separately; they do not increase original-produced fixture coverage.
- **284 workspace tests passed in debug and release**, with two existing ignored
  tests per profile. The **14 developer timing/probe tests** passed separately in
  both profiles, exercising portable and bounded vector formulations independently.
  Formatting, all-target/all-feature Clippy with warnings denied, and whitespace checks passed.
- Cargo manifests, lockfile and workflows match the campaign-start checkpoint.
  Core still forbids unsafe code. There are no new dependencies, FFI, mutable globals,
  production profiling switches or architecture dispatch. Safe bounded paths and their
  scalar short-input/tail paths are covered by frozen output/state tests in both profiles.
- The author reviewed all 28 experiment decisions and the final production diff.
  This was an author review, without delegated review. Retained and rejected mechanisms
  are listed below; no whole-campaign gain is computed by adding task percentages.

Independent valid original UHA03 method-78/79 fixtures remain deferred. Derived
method-80/SFX checks do not fill that gap. Native execution/performance acceptance
covers macOS ARM64; it makes no x86, Windows or Linux performance claim. Existing
large-output-slice and format limits remain as documented in the repository.
GitHub Actions remain disabled, as checked through the repository permission API.

## Executables and measurement contract

Apple M3 Max, native macOS ARM64. Rust 1.98.1 / LLVM 22.1.8; ordinary portable
release with thin LTO and one codegen unit, without native CPU flags or PGO.
Frozen C is C-stage commit `4170fe74aac125a89a0fbc55846a04c774248175`, Apple Clang
21.0.0, `-O3 -fno-strict-aliasing`. Newer C is upstream
`dde87c26501855069580ea44359b00519f9e4eaf`, Apple Clang 21.0.0,
`-O3 -std=c99 -fno-strict-aliasing -DNDEBUG`; all 134 retained upstream source hashes
were verified again. Both C executables are unchanged native ARM64 binaries.
They are separate implementations, not the original proprietary Windows executable.

Campaign-start Rust is the preceding codec campaign's final executable. It already
supports all 219 originals and includes the earlier performance work. The exact dirty
starting source is pinned by the original campaign manifest and patch, not just a Git
commit. This comparison spans tasks 1–28; it does not use the task-4 merge as its start.

| Executable | Bytes | SHA-256 |
| --- | --- | --- |
| Starting Rust | 1,418,288 | `6bb7c77e4b21380054f969ef29d1fff9d9a5274a6e7a4563a7b43793b5c95597` |
| Frozen C | 763,480 | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| Final Rust | 1,435,360 | `7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42` |
| Newer C | 1,107,304 | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` |

One excluded warmup per binary/operation precedes **eight alternating measured
pairs**. All measured runs are serial, without overlapping builds, tests or profiling.
CLI startup, archive I/O and filesystem writes are included. Cleanup and output hashing
occur outside the timed child. `wait4` records wall, user/system/total CPU time and peak
RSS (bytes on macOS). Caches are warm; there is no CPU pinning, cache flush or fsync.
Small differences around 1–2%, tiny processes and high-scatter results remain provisional.
Every raw sample, min/max range and paired binary identity is retained.

**Throughput ratio = reference time / Rust time.** Above 1 favors Rust.
**Time reduction = 100 × (1 − Rust time / reference time).** A 2× throughput ratio means
50% less elapsed time. MiB/s uses uncompressed bytes; peak RSS is whole-process memory.
Each reference has its own interleaved Rust samples; do not mix runtimes across series.

Every timed archive matches its verified preflight normalized hash and size; every
extraction matches the independent file tree. Both modern decoders consume the same
fresh frozen-C archive. Final and starting Rust match frozen bytes on all 71 workloads.

## Reference failures and output differences

Newer C has no metadata extension switch, so only `--metadata=off` is omitted for it.
All codec, path, password and input options remain equivalent. Its eligible encoders
produce different normalized bytes, with some size differences; these are separate
implementation comparisons, without an equal-compression-ratio claim. Failed directions
are excluded. No C executable was patched to obtain measurements.

| Newer-C workload | Own extraction | Cross-compatible compression | Frozen-archive extraction |
| --- | --- | --- | --- |
| standard/mw | pass | EXCLUDED | EXCLUDED |
| lz78/mw-dickens | pass | EXCLUDED | EXCLUDED |
| lz78/mw-mozilla | pass | EXCLUDED | EXCLUDED |
| lz78/mw-mr | pass | EXCLUDED | EXCLUDED |
| lz78/mw-x-ray | pass | EXCLUDED | EXCLUDED |
| lz78/mw-tiny | pass | EXCLUDED | pass |
| lz78/mw-prune | pass | EXCLUDED | EXCLUDED |
| transforms/lz78-filtered | pass | EXCLUDED | EXCLUDED |
| multimedia/stride3-mw | pass | EXCLUDED | EXCLUDED |
| multimedia/mixed-media-mw | pass | EXCLUDED | EXCLUDED |

The LZ78 failures above distinguish successful self-roundtrips from failed
interoperability. Newer C also maps paths incorrectly for 12 UHA02 EXE/MED originals:
its test command succeeds and content-hash multisets agree, but extracted paths differ.
Those filesystem extraction comparisons are excluded. Separate test-only (`t`, decode+CRC)
rows remain explicitly labeled. Frozen C supplies UHA04 legacy comparisons only.
All failure logs, output manifests and failed extraction directories are preserved locally.

This run contains **1,007 comparisons**, **16,112 measured process samples** and **2,014 excluded warmups**: 407 modern comparisons, 553 original-legacy comparisons (529 extraction, 24 test-only), 12 derived comparisons and 35 confirmations. The 19 failed modern directions and 12 legacy path failures receive no speed claim.

## Modern modes and controls

The standard solid workload contains one-MiB prefixes of all 12 Silesia files:
12 MiB total. The full Mozilla control contains 51,220,480 bytes and uses a 32 MiB
dictionary/block. The original 33-workload matrix includes text, medical, image and
binary inputs; tiny/pruning LZ78; literal/run/escape/short-run RLE; 128 MiB STORE and
1,024 small files; plain/media/password/header-encrypted transforms. Another 38 controls
cover the later retained match, copy, executable and multimedia paths and their adverse
inputs. Selection was frozen before current timing; all 71 cover both directions.
Exact flags, input hashes, archived recipes and expected frozen output hashes are in JSON.

### Standard modes versus Starting Rust

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 13.44 → 13.36 | 1.01× | 19.16 → 18.91 | 1.01× |
| `-mr` | 18.60 → 18.47 | 1.01× | 16.56 → 16.21 | 1.02× |
| `-mw` | 206.28 → 207.28 | 1.00× | 123.89 → 124.37 | 1.00× |
| `-mz` | 302.10 → 297.67 | 1.01× | 499.06 → 492.46 | 1.01× |
| `-mx` | 2,489.21 → 2,504.38 | 0.99× | 2,019.58 → 2,017.50 | 1.00× |
| `-m1` | 1,661.86 → 1,521.59 | 1.09× | 352.21 → 353.92 | 1.00× |
| `-m2` | 1,988.21 → 1,853.27 | 1.07× | 348.27 → 347.74 | 1.00× |
| `-m3` | 2,313.11 → 2,162.84 | 1.07× | 347.73 → 348.52 | 1.00× |

### Standard modes versus Frozen C

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 22.18 → 22.09 | 1.00× | 19.50 → 21.89 | 0.89× |
| `-mr` | 38.64 → 18.58 | 2.08× | 19.63 → 16.35 | 1.20× |
| `-mw` | 318.05 → 207.10 | 1.54× | 124.61 → 123.99 | 1.00× |
| `-mz` | 468.05 → 297.25 | 1.57× | 483.13 → 492.88 | 0.98× |
| `-mx` | 4,845.41 → 2,491.56 | 1.94× | 2,068.59 → 2,013.84 | 1.03× |
| `-m1` | 1,913.96 → 1,517.98 | 1.26× | 385.05 → 352.90 | 1.09× |
| `-m2` | 2,247.24 → 1,858.30 | 1.21× | 385.66 → 347.20 | 1.11× |
| `-m3` | 2,593.13 → 2,163.08 | 1.20× | 385.24 → 348.87 | 1.10× |

### Standard modes versus Newer C

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 18.38 → 21.38 | 0.86× | 11.74 → 12.95 | 0.91× |
| `-mr` | 31.37 → 18.85 | 1.66× | 19.00 → 16.72 | 1.14× |
| `-mw` | Excluded: C failed | — | Excluded: C failed | — |
| `-mz` | 463.03 → 297.74 | 1.56× | 480.82 → 495.39 | 0.97× |
| `-mx` | 2,883.07 → 2,468.94 | 1.17× | 2,071.28 → 2,029.39 | 1.02× |
| `-m1` | 1,828.65 → 1,515.79 | 1.21× | 384.15 → 353.58 | 1.09× |
| `-m2` | 2,144.34 → 1,859.46 | 1.15× | 385.12 → 347.65 | 1.11× |
| `-m3` | 2,463.45 → 2,155.70 | 1.14× | 383.19 → 347.73 | 1.10× |

### Every modern workload

B means the named reference; R means final Rust. Compression archive sizes are B / R.
Extraction lists the shared frozen archive size. Positive time reductions favor Rust;
negative values are regressions. JSON preserves all ranges and raw samples.

#### Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| standard/m0 | compress | 12,582,912 | 12,583,106 / 12,583,106 | 13.436 / 13.361 | +0.6% | 1.006× | 898.12 | 10.987 / 10.982 | 30.109 / 30.156 |
| standard/m0 | extract | 12,582,912 | 12,583,106 | 19.157 / 18.908 | +1.3% | 1.013× | 634.65 | 10.797 / 10.905 | 17.984 / 18.016 |
| standard/mr | compress | 12,582,912 | 11,989,041 / 11,989,041 | 18.604 / 18.472 | +0.7% | 1.007× | 649.63 | 16.271 / 16.100 | 41.562 / 41.609 |
| standard/mr | extract | 12,582,912 | 11,989,041 | 16.562 / 16.206 | +2.1% | 1.022× | 740.46 | 14.448 / 14.192 | 29.422 / 29.453 |
| standard/mw | compress | 12,582,912 | 5,650,362 / 5,650,362 | 206.278 / 207.277 | -0.5% | 0.995× | 57.89 | 203.587 / 204.529 | 35.609 / 35.688 |
| standard/mw | extract | 12,582,912 | 5,650,362 | 123.895 / 124.367 | -0.4% | 0.996× | 96.49 | 121.798 / 122.293 | 23.406 / 23.453 |
| standard/mz | compress | 12,582,912 | 4,559,392 / 4,559,392 | 302.098 / 297.665 | +1.5% | 1.015× | 40.31 | 299.429 / 295.017 | 41.078 / 41.141 |
| standard/mz | extract | 12,582,912 | 4,559,392 | 499.065 / 492.460 | +1.3% | 1.013× | 24.37 | 494.985 / 489.982 | 26.375 / 26.422 |
| standard/mx | compress | 12,582,912 | 3,722,562 / 3,722,562 | 2489.208 / 2504.383 | -0.6% | 0.994× | 4.79 | 2486.103 / 2501.437 | 82.570 / 82.109 |
| standard/mx | extract | 12,582,912 | 3,722,562 | 2019.578 / 2017.499 | +0.1% | 1.001× | 5.95 | 2017.133 / 2014.297 | 54.906 / 54.922 |
| standard/m1 | compress | 12,582,912 | 4,164,105 / 4,164,105 | 1661.859 / 1521.588 | +8.4% | 1.092× | 7.89 | 1659.201 / 1518.982 | 84.969 / 85.000 |
| standard/m1 | extract | 12,582,912 | 4,164,105 | 352.207 / 353.918 | -0.5% | 0.995× | 33.91 | 350.144 / 351.829 | 26.125 / 26.188 |
| standard/m2 | compress | 12,582,912 | 4,114,519 / 4,114,519 | 1988.214 / 1853.272 | +6.8% | 1.073× | 6.48 | 1985.491 / 1850.868 | 84.922 / 84.953 |
| standard/m2 | extract | 12,582,912 | 4,114,519 | 348.266 / 347.736 | +0.2% | 1.002× | 34.51 | 346.128 / 345.623 | 26.078 / 26.141 |
| standard/m3 | compress | 12,582,912 | 4,089,113 / 4,089,113 | 2313.111 / 2162.844 | +6.5% | 1.069× | 5.55 | 2310.260 / 2160.076 | 72.859 / 73.586 |
| standard/m3 | extract | 12,582,912 | 4,089,113 | 347.727 / 348.516 | -0.2% | 0.998× | 34.43 | 345.180 / 346.079 | 26.047 / 26.109 |
| standard/m3-32m-mozilla | compress | 51,220,480 | 14,467,287 / 14,467,287 | 14670.884 / 14089.112 | +4.0% | 1.041× | 3.47 | 14663.763 / 14083.007 | 408.344 / 408.359 |
| standard/m3-32m-mozilla | extract | 51,220,480 | 14,467,287 | 1173.337 / 1168.154 | +0.4% | 1.004× | 41.82 | 1153.197 / 1156.225 | 100.781 / 100.844 |
| ppm/mx-dickens | compress | 1,048,576 | 243,102 / 243,102 | 167.432 / 167.264 | +0.1% | 1.001× | 5.98 | 165.120 / 165.096 | 26.234 / 26.234 |
| ppm/mx-dickens | extract | 1,048,576 | 243,102 | 155.119 / 158.602 | -2.2% | 0.978× | 6.31 | 153.143 / 156.492 | 23.469 / 23.500 |
| ppm/mx-mozilla | compress | 1,048,576 | 637,318 / 637,318 | 252.514 / 249.868 | +1.0% | 1.011× | 4.00 | 250.181 / 247.548 | 34.047 / 34.062 |
| ppm/mx-mozilla | extract | 1,048,576 | 637,318 | 186.753 / 187.147 | -0.2% | 0.998× | 5.34 | 184.453 / 184.873 | 28.016 / 28.031 |
| ppm/mx-mr | compress | 1,048,576 | 206,021 / 206,021 | 220.026 / 217.957 | +0.9% | 1.009× | 4.59 | 217.841 / 215.784 | 30.578 / 30.578 |
| ppm/mx-mr | extract | 1,048,576 | 206,021 | 174.733 / 173.780 | +0.5% | 1.005× | 5.75 | 172.440 / 171.438 | 27.484 / 27.484 |
| ppm/mx-x-ray | compress | 1,048,576 | 468,310 / 468,310 | 312.544 / 312.786 | -0.1% | 0.999× | 3.20 | 310.422 / 310.553 | 30.562 / 30.562 |
| ppm/mx-x-ray | extract | 1,048,576 | 468,310 | 260.400 / 260.039 | +0.1% | 1.001× | 3.85 | 258.123 / 257.860 | 27.750 / 27.750 |
| lz78/mw-dickens | compress | 1,048,576 | 398,644 / 398,644 | 22.449 / 22.822 | -1.7% | 0.984× | 43.82 | 20.837 / 21.158 | 8.422 / 8.484 |
| lz78/mw-dickens | extract | 1,048,576 | 398,644 | 15.081 / 15.230 | -1.0% | 0.990× | 65.66 | 13.365 / 13.468 | 6.344 / 6.391 |
| lz78/mw-mozilla | compress | 1,048,576 | 766,912 / 766,912 | 15.548 / 15.589 | -0.3% | 0.997× | 64.15 | 13.840 / 13.875 | 8.266 / 8.328 |
| lz78/mw-mozilla | extract | 1,048,576 | 766,912 | 11.297 / 11.382 | -0.8% | 0.992× | 87.86 | 9.654 / 9.745 | 6.703 / 6.750 |
| lz78/mw-mr | compress | 1,048,576 | 334,230 / 334,230 | 19.159 / 19.258 | -0.5% | 0.995× | 51.93 | 17.518 / 17.623 | 8.359 / 8.422 |
| lz78/mw-mr | extract | 1,048,576 | 334,230 | 10.730 / 10.564 | +1.5% | 1.016× | 94.66 | 9.090 / 9.018 | 6.266 / 6.328 |
| lz78/mw-x-ray | compress | 1,048,576 | 782,618 / 782,618 | 28.949 / 28.765 | +0.6% | 1.006× | 34.76 | 27.201 / 27.107 | 8.281 / 8.344 |
| lz78/mw-x-ray | extract | 1,048,576 | 782,618 | 13.542 / 13.628 | -0.6% | 0.994× | 73.38 | 11.914 / 11.900 | 6.703 / 6.766 |
| lz78/mw-tiny | compress | 1 | 73 / 73 | 3.929 / 3.885 | +1.1% | 1.011× | 0.00 | 2.401 / 2.433 | 5.953 / 6.031 |
| lz78/mw-tiny | extract | 1 | 73 | 3.916 / 4.004 | -2.3% | 0.978× | 0.00 | 2.446 / 2.455 | 5.938 / 6.000 |
| lz78/mw-prune | compress | 1,048,576 | 424,743 / 424,743 | 22.322 / 22.436 | -0.5% | 0.995× | 44.57 | 20.638 / 20.699 | 8.438 / 8.500 |
| lz78/mw-prune | extract | 1,048,576 | 424,743 | 11.142 / 11.167 | -0.2% | 0.998× | 89.55 | 9.431 / 9.471 | 6.344 / 6.406 |
| rle/mr-dickens | compress | 1,048,576 | 1,048,347 / 1,048,347 | 4.856 / 4.781 | +1.5% | 1.016× | 209.14 | 3.170 / 3.109 | 8.531 / 8.578 |
| rle/mr-dickens | extract | 1,048,576 | 1,048,347 | 4.724 / 4.617 | +2.3% | 1.023× | 216.60 | 3.060 / 3.052 | 6.922 / 6.969 |
| rle/mr-mozilla | compress | 1,048,576 | 928,594 / 928,594 | 5.134 / 5.061 | +1.4% | 1.014× | 197.59 | 3.481 / 3.477 | 8.422 / 8.469 |
| rle/mr-mozilla | extract | 1,048,576 | 928,594 | 4.907 / 4.841 | +1.3% | 1.014× | 206.56 | 3.260 / 3.242 | 6.812 / 6.859 |
| rle/mr-literals | compress | 16,777,216 | 16,777,291 / 16,777,291 | 18.727 / 18.665 | +0.3% | 1.003× | 857.20 | 15.760 / 15.752 | 53.984 / 54.031 |
| rle/mr-literals | extract | 16,777,216 | 16,777,291 | 20.243 / 17.075 | +15.6% | 1.186× | 937.02 | 13.145 / 13.082 | 37.953 / 38.000 |
| rle/mr-runs | compress | 16,777,216 | 1,356 / 1,356 | 18.893 / 12.980 | +31.3% | 1.456× | 1232.67 | 16.654 / 10.772 | 37.984 / 38.031 |
| rle/mr-runs | extract | 16,777,216 | 1,356 | 12.400 / 12.365 | +0.3% | 1.003× | 1293.95 | 9.811 / 9.831 | 21.922 / 21.969 |
| rle/mr-escapes | compress | 16,777,216 | 33,554,506 / 33,554,506 | 62.842 / 56.611 | +9.9% | 1.110× | 282.63 | 56.280 / 51.892 | 69.984 / 70.031 |
| rle/mr-escapes | extract | 16,777,216 | 33,554,506 | 36.744 / 36.210 | +1.5% | 1.015× | 441.86 | 33.499 / 33.282 | 53.953 / 54.000 |
| rle/mr-short-runs | compress | 16,777,216 | 12,582,989 / 12,582,989 | 30.954 / 27.538 | +11.0% | 1.124× | 581.03 | 28.261 / 24.809 | 49.984 / 50.031 |
| rle/mr-short-runs | extract | 16,777,216 | 12,582,989 | 29.607 / 29.512 | +0.3% | 1.003× | 542.14 | 26.528 / 26.584 | 33.953 / 34.000 |
| store/m0-large | compress | 134,217,728 | 134,217,801 / 134,217,801 | 103.913 / 104.197 | -0.3% | 0.997× | 1228.44 | 87.391 / 87.311 | 261.953 / 262.000 |
| store/m0-large | extract | 134,217,728 | 134,217,801 | 83.854 / 83.553 | +0.4% | 1.004× | 1531.96 | 76.079 / 76.198 | 133.938 / 133.984 |
| store/m0-many | compress | 4,194,304 | 4,199,535 / 4,199,535 | 120.117 / 120.015 | +0.1% | 1.001× | 33.33 | 117.811 / 117.940 | 15.375 / 15.398 |
| store/m0-many | extract | 4,194,304 | 4,199,535 | 225.749 / 225.837 | -0.0% | 1.000× | 17.71 | 221.765 / 221.854 | 10.281 / 10.344 |
| transforms/plain | compress | 10,485,775 | 174,434 / 174,434 | 40.090 / 32.148 | +19.8% | 1.247× | 311.06 | 37.955 / 29.987 | 30.734 / 30.750 |
| transforms/plain | extract | 10,485,775 | 174,434 | 45.750 / 37.879 | +17.2% | 1.208× | 264.00 | 43.650 / 35.837 | 20.156 / 20.219 |
| transforms/filtered | compress | 10,485,775 | 199,905 / 199,905 | 49.684 / 38.968 | +21.6% | 1.275× | 256.62 | 47.476 / 36.671 | 30.758 / 30.805 |
| transforms/filtered | extract | 10,485,775 | 199,905 | 54.587 / 44.909 | +17.7% | 1.216× | 222.68 | 52.552 / 42.849 | 20.188 / 20.250 |
| transforms/payload | compress | 10,485,775 | 199,905 / 199,905 | 49.366 / 38.764 | +21.5% | 1.274× | 257.97 | 47.219 / 36.575 | 30.766 / 30.797 |
| transforms/payload | extract | 10,485,775 | 199,905 | 54.784 / 44.954 | +17.9% | 1.219× | 222.45 | 52.610 / 42.974 | 20.188 / 20.250 |
| transforms/headers | compress | 10,485,775 | 199,905 / 199,905 | 49.268 / 38.552 | +21.7% | 1.278× | 259.39 | 47.169 / 36.391 | 30.766 / 30.805 |
| transforms/headers | extract | 10,485,775 | 199,905 | 54.799 / 44.919 | +18.0% | 1.220× | 222.62 | 52.811 / 42.871 | 20.188 / 20.250 |
| transforms/ppm-filtered | compress | 10,485,775 | 111,787 / 111,787 | 329.516 / 330.310 | -0.2% | 0.998× | 30.27 | 326.981 / 327.797 | 69.453 / 69.469 |
| transforms/ppm-filtered | extract | 10,485,775 | 111,787 | 187.678 / 189.706 | -1.1% | 0.989× | 52.71 | 185.079 / 187.243 | 47.422 / 47.453 |
| transforms/lz78-filtered | compress | 10,485,775 | 11,142,338 / 11,142,338 | 141.024 / 136.817 | +3.0% | 1.031× | 73.09 | 138.215 / 134.049 | 36.906 / 36.977 |
| transforms/lz78-filtered | extract | 10,485,775 | 11,142,338 | 91.495 / 89.217 | +2.5% | 1.026× | 112.09 | 88.982 / 87.013 | 26.648 / 26.703 |
| match-alz/repetitive-m1 | compress | 917,504 | 149 / 149 | 14.102 / 13.194 | +6.4% | 1.069× | 66.32 | 12.207 / 11.519 | 17.328 / 17.344 |
| match-alz/repetitive-m1 | extract | 917,504 | 149 | 7.988 / 8.138 | -1.9% | 0.981× | 107.52 | 6.506 / 6.509 | 6.055 / 6.109 |
| match-alz/repetitive-m2 | compress | 917,504 | 149 / 149 | 17.421 / 16.518 | +5.2% | 1.055× | 52.97 | 15.897 / 14.721 | 17.328 / 17.344 |
| match-alz/repetitive-m2 | extract | 917,504 | 149 | 8.109 / 8.051 | +0.7% | 1.007× | 108.68 | 6.581 / 6.478 | 6.062 / 6.109 |
| match-alz/repetitive-m3 | compress | 917,504 | 149 / 149 | 23.360 / 21.502 | +8.0% | 1.086× | 40.69 | 21.616 / 19.825 | 16.766 / 16.781 |
| match-alz/repetitive-m3 | extract | 917,504 | 149 | 8.213 / 8.081 | +1.6% | 1.016× | 108.28 | 6.535 / 6.490 | 6.062 / 6.109 |
| match-alz/random-m3 | compress | 65,536 | 65,623 / 65,623 | 12.171 / 12.097 | +0.6% | 1.006× | 5.17 | 10.514 / 10.426 | 7.062 / 7.078 |
| match-alz/random-m3 | extract | 65,536 | 65,623 | 7.057 / 7.015 | +0.6% | 1.006× | 8.91 | 5.473 / 5.506 | 6.141 / 6.188 |
| match-alz/wrap-m3 | compress | 1,048,577 | 526,906 / 526,906 | 94.788 / 95.889 | -1.2% | 0.989× | 10.43 | 93.151 / 93.877 | 10.359 / 10.375 |
| match-alz/wrap-m3 | extract | 1,048,577 | 526,906 | 52.325 / 51.694 | +1.2% | 1.012× | 19.34 | 50.473 / 49.921 | 6.578 / 6.625 |
| match-lzp/repetitive-mz | compress | 917,504 | 198 / 198 | 5.867 / 5.262 | +10.3% | 1.115× | 166.30 | 4.266 / 3.714 | 8.500 / 8.562 |
| match-lzp/repetitive-mz | extract | 917,504 | 198 | 5.265 / 4.821 | +8.4% | 1.092× | 181.49 | 3.752 / 3.282 | 7.312 / 7.375 |
| match-lzp/repetitive-large-mz | compress | 14,680,064 | 955 / 955 | 34.194 / 24.189 | +29.3% | 1.414× | 578.77 | 31.921 / 21.967 | 37.969 / 38.031 |
| match-lzp/repetitive-large-mz | extract | 14,680,064 | 955 | 25.550 / 17.455 | +31.7% | 1.464× | 802.04 | 23.033 / 14.914 | 23.953 / 24.016 |
| match-lzp/heavy-mz | compress | 1,048,577 | 527,068 / 527,068 | 38.271 / 38.168 | +0.3% | 1.003× | 26.20 | 36.551 / 36.361 | 10.109 / 10.156 |
| match-lzp/heavy-mz | extract | 1,048,577 | 527,068 | 56.880 / 58.718 | -3.2% | 0.969× | 17.03 | 54.887 / 56.648 | 8.969 / 9.031 |
| match-lzp/random-mz | compress | 65,536 | 68,405 / 68,405 | 8.880 / 9.133 | -2.8% | 0.972× | 6.84 | 7.434 / 7.442 | 6.562 / 6.609 |
| match-lzp/random-mz | extract | 65,536 | 68,405 | 18.663 / 18.613 | +0.3% | 1.003× | 3.36 | 17.017 / 17.005 | 6.000 / 6.062 |
| executable/real-mz | compress | 1,754,079 | 605,559 / 605,559 | 48.622 / 47.671 | +2.0% | 1.020× | 35.09 | 46.765 / 45.906 | 14.328 / 14.359 |
| executable/real-mz | extract | 1,754,079 | 605,559 | 84.975 / 84.438 | +0.6% | 1.006× | 19.81 | 83.090 / 82.639 | 10.594 / 10.641 |
| executable/sparse-mz | compress | 4,194,304 | 2,475 / 2,475 | 14.211 / 10.102 | +28.9% | 1.407× | 395.95 | 12.489 / 8.296 | 17.969 / 18.016 |
| executable/sparse-mz | extract | 4,194,304 | 2,475 | 11.871 / 7.706 | +35.1% | 1.541× | 519.11 | 10.068 / 5.882 | 13.969 / 14.031 |
| executable/marker-free-mz | compress | 4,194,304 | 345 / 345 | 15.289 / 12.654 | +17.2% | 1.208× | 316.10 | 13.683 / 10.977 | 17.969 / 18.016 |
| executable/marker-free-mz | extract | 4,194,304 | 345 | 11.507 / 10.478 | +8.9% | 1.098× | 381.76 | 9.725 / 8.760 | 13.953 / 14.016 |
| executable/dense-mz | compress | 1,048,576 | 532,079 / 532,079 | 34.558 / 34.429 | +0.4% | 1.004× | 29.05 | 32.950 / 32.496 | 10.078 / 10.109 |
| executable/dense-mz | extract | 1,048,576 | 532,079 | 60.160 / 59.322 | +1.4% | 1.014× | 16.86 | 58.553 / 57.579 | 8.953 / 9.016 |
| executable/table-mz | compress | 1,048,576 | 184 / 184 | 8.803 / 8.497 | +3.5% | 1.036× | 117.68 | 7.044 / 6.755 | 9.438 / 9.484 |
| executable/table-mz | extract | 1,048,576 | 184 | 8.235 / 8.131 | +1.3% | 1.013× | 122.99 | 6.429 / 6.508 | 8.438 / 8.500 |
| multimedia/stride1-mz | compress | 2,097,155 | 9,280 / 9,280 | 11.460 / 9.101 | +20.6% | 1.259× | 219.75 | 9.707 / 7.411 | 14.031 / 14.078 |
| multimedia/stride1-mz | extract | 2,097,155 | 9,280 | 10.143 / 8.157 | +19.6% | 1.244× | 245.20 | 8.368 / 6.428 | 11.984 / 12.047 |
| multimedia/stride2-mz | compress | 2,097,155 | 9,311 / 9,311 | 10.555 / 8.871 | +15.9% | 1.190× | 225.45 | 8.891 / 7.061 | 14.031 / 14.078 |
| multimedia/stride2-mz | extract | 2,097,155 | 9,311 | 9.634 / 7.835 | +18.7% | 1.230× | 255.26 | 7.795 / 6.199 | 11.984 / 12.047 |
| multimedia/stride3-mz | compress | 2,097,155 | 9,287 / 9,287 | 11.556 / 8.759 | +24.2% | 1.319× | 228.32 | 9.706 / 7.086 | 14.023 / 14.078 |
| multimedia/stride3-mz | extract | 2,097,155 | 9,287 | 10.887 / 7.983 | +26.7% | 1.364× | 250.52 | 9.108 / 6.168 | 11.984 / 12.047 |
| multimedia/stride4-mz | compress | 2,097,155 | 9,305 / 9,305 | 10.149 / 8.589 | +15.4% | 1.182× | 232.87 | 8.425 / 6.840 | 14.031 / 14.078 |
| multimedia/stride4-mz | extract | 2,097,155 | 9,305 | 9.677 / 8.184 | +15.4% | 1.182× | 244.37 | 7.829 / 6.293 | 11.984 / 12.047 |
| multimedia/stride3-m1 | compress | 2,097,155 | 8,331 / 8,331 | 23.136 / 21.373 | +7.6% | 1.082× | 93.57 | 21.085 / 19.284 | 48.281 / 48.297 |
| multimedia/stride3-m1 | extract | 2,097,155 | 8,331 | 6.021 / 6.191 | -2.8% | 0.973× | 323.05 | 4.470 / 4.506 | 12.109 / 12.172 |
| multimedia/stride3-mw | compress | 2,097,155 | 2,239,300 / 2,239,300 | 31.822 / 30.416 | +4.4% | 1.046× | 65.76 | 30.046 / 28.557 | 12.234 / 12.297 |
| multimedia/stride3-mw | extract | 2,097,155 | 2,239,300 | 22.151 / 20.924 | +5.5% | 1.059× | 95.58 | 20.319 / 19.200 | 10.141 / 10.188 |
| multimedia/stride3-mz-off | compress | 2,097,155 | 9,290 / 9,290 | 9.560 / 7.925 | +17.1% | 1.206× | 252.36 | 7.806 / 6.228 | 14.031 / 14.062 |
| multimedia/stride3-mz-off | extract | 2,097,155 | 9,290 | 9.066 / 7.397 | +18.4% | 1.226× | 270.40 | 7.303 / 5.621 | 11.984 / 12.047 |
| multimedia/stride3-noise-mz | compress | 2,097,155 | 2,180,790 / 2,180,790 | 84.837 / 75.917 | +10.5% | 1.117× | 26.34 | 82.608 / 73.763 | 18.688 / 18.734 |
| multimedia/stride3-noise-mz | extract | 2,097,155 | 2,180,790 | 153.301 / 148.250 | +3.3% | 1.034× | 13.49 | 151.240 / 146.057 | 14.078 / 14.141 |
| multimedia/stride3-toggle-mz | compress | 2,097,155 | 248 / 248 | 10.339 / 7.945 | +23.2% | 1.301× | 251.74 | 8.508 / 6.222 | 14.000 / 14.062 |
| multimedia/stride3-toggle-mz | extract | 2,097,155 | 248 | 8.926 / 6.465 | +27.6% | 1.381× | 309.37 | 7.142 / 4.632 | 11.969 / 12.031 |
| multimedia/mixed-media-mz | compress | 1,310,720 | 52,752 / 52,752 | 13.104 / 11.447 | +12.6% | 1.145× | 109.20 | 11.287 / 9.747 | 10.688 / 10.734 |
| multimedia/mixed-media-mz | extract | 1,310,720 | 52,752 | 15.937 / 14.929 | +6.3% | 1.067× | 83.73 | 14.300 / 13.066 | 8.766 / 8.828 |
| multimedia/mixed-media-m1 | compress | 1,310,720 | 21,108 / 21,108 | 27.985 / 26.864 | +4.0% | 1.042× | 46.53 | 25.974 / 24.973 | 27.641 / 27.656 |
| multimedia/mixed-media-m1 | extract | 1,310,720 | 21,108 | 7.228 / 7.367 | -1.9% | 0.981× | 169.68 | 5.750 / 5.642 | 7.352 / 7.406 |
| multimedia/mixed-media-mx | compress | 1,310,720 | 20,788 / 20,788 | 53.342 / 52.809 | +1.0% | 1.010× | 23.67 | 50.968 / 50.401 | 31.078 / 31.094 |
| multimedia/mixed-media-mx | extract | 1,310,720 | 20,788 | 33.492 / 33.574 | -0.2% | 0.998× | 37.23 | 30.823 / 30.959 | 27.859 / 27.867 |
| multimedia/mixed-media-mw | compress | 1,310,720 | 1,392,948 / 1,392,948 | 22.230 / 21.233 | +4.5% | 1.047× | 58.87 | 20.227 / 19.372 | 8.688 / 8.750 |
| multimedia/mixed-media-mw | extract | 1,310,720 | 1,392,948 | 15.920 / 15.558 | +2.3% | 1.023× | 80.34 | 14.154 / 13.738 | 7.328 / 7.375 |
| copy-lzp/tiny-mz-off | compress | 1,023 | 1,201 / 1,201 | 4.218 / 4.177 | +1.0% | 1.010× | 0.23 | 2.686 / 2.659 | 5.922 / 5.969 |
| copy-lzp/tiny-mz-off | extract | 1,023 | 1,201 | 4.287 / 4.168 | +2.8% | 1.029× | 0.23 | 2.685 / 2.653 | 5.938 / 6.000 |
| copy-lzp/normal-mz-off | compress | 786,432 | 264,278 / 264,278 | 26.718 / 26.720 | -0.0% | 1.000× | 28.07 | 24.851 / 24.752 | 8.406 / 8.438 |
| copy-lzp/normal-mz-off | extract | 786,432 | 264,278 | 41.724 / 41.625 | +0.2% | 1.002× | 18.02 | 39.734 / 39.645 | 9.125 / 9.172 |
| copy-lzp/incompressible-mz-off | compress | 4,194,304 | 4,362,343 / 4,362,343 | 141.509 / 139.188 | +1.6% | 1.017× | 28.74 | 139.145 / 136.947 | 24.734 / 24.766 |
| copy-lzp/incompressible-mz-off | extract | 4,194,304 | 4,362,343 | 270.562 / 270.973 | -0.2% | 0.998× | 14.76 | 268.118 / 268.677 | 18.141 / 18.203 |
| copy-lzp/text-mz-off | compress | 2,097,152 | 660,112 / 660,112 | 61.403 / 60.867 | +0.9% | 1.009× | 32.86 | 59.565 / 59.045 | 14.219 / 14.250 |
| copy-lzp/text-mz-off | extract | 2,097,152 | 660,112 | 83.219 / 82.992 | +0.3% | 1.003× | 24.10 | 81.185 / 81.166 | 12.438 / 12.500 |
| copy-lzp/binary-mz-off | compress | 2,097,152 | 645,156 / 645,156 | 45.666 / 44.534 | +2.5% | 1.025× | 44.91 | 43.672 / 42.593 | 14.203 / 14.234 |
| copy-lzp/binary-mz-off | extract | 2,097,152 | 645,156 | 73.402 / 73.182 | +0.3% | 1.003× | 27.33 | 71.493 / 71.341 | 12.578 / 12.641 |
| copy-lzp/executable-mz-off | compress | 2,097,152 | 1,651,297 / 1,651,297 | 64.059 / 62.998 | +1.7% | 1.017× | 31.75 | 62.374 / 61.046 | 18.109 / 18.141 |
| copy-lzp/executable-mz-off | extract | 2,097,152 | 1,651,297 | 123.504 / 122.584 | +0.7% | 1.008× | 16.32 | 121.439 / 120.709 | 13.344 / 13.406 |
| copy-lzp/period1-mz-off | compress | 2,097,152 | 225 / 225 | 9.876 / 8.774 | +11.2% | 1.126× | 227.94 | 7.881 / 6.875 | 13.453 / 13.500 |
| copy-lzp/period1-mz-off | extract | 2,097,152 | 225 | 7.442 / 7.358 | +1.1% | 1.011× | 271.81 | 5.635 / 5.591 | 11.453 / 11.516 |
| copy-lzp/period7-mz-off | compress | 2,097,152 | 234 / 234 | 8.666 / 8.099 | +6.5% | 1.070× | 246.95 | 6.814 / 6.279 | 13.453 / 13.500 |
| copy-lzp/period7-mz-off | extract | 2,097,152 | 234 | 7.514 / 7.306 | +2.8% | 1.028× | 273.74 | 5.663 / 5.626 | 11.453 / 11.516 |
| copy-lzp/period31-mz-off | compress | 2,097,152 | 268 / 268 | 8.534 / 7.251 | +15.0% | 1.177× | 275.81 | 6.755 / 5.365 | 13.453 / 13.500 |
| copy-lzp/period31-mz-off | extract | 2,097,152 | 268 | 7.469 / 6.348 | +15.0% | 1.177× | 315.08 | 5.731 / 4.618 | 11.453 / 11.516 |
| copy-lzp/long-mz-off | compress | 4,194,304 | 3,272 / 3,272 | 13.355 / 10.014 | +25.0% | 1.334× | 399.43 | 11.228 / 8.012 | 17.969 / 18.016 |
| copy-lzp/long-mz-off | extract | 4,194,304 | 3,272 | 10.969 / 7.865 | +28.3% | 1.395× | 508.55 | 8.958 / 5.851 | 13.969 / 14.031 |
| copy-lzp/wrap-mz-off | compress | 3,145,728 | 418 / 418 | 10.574 / 8.148 | +22.9% | 1.298× | 368.20 | 8.646 / 6.263 | 11.953 / 12.000 |
| copy-lzp/wrap-mz-off | extract | 3,145,728 | 418 | 8.424 / 6.529 | +22.5% | 1.290× | 459.50 | 6.889 / 4.721 | 8.938 / 9.000 |

#### Frozen C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| standard/m0 | compress | 12,582,912 | 12,583,106 / 12,583,106 | 22.179 / 22.086 | +0.4% | 1.004× | 543.33 | 11.556 / 11.146 | 42.172 / 30.156 |
| standard/m0 | extract | 12,582,912 | 12,583,106 | 19.502 / 21.892 | -12.3% | 0.891× | 548.15 | 10.759 / 11.141 | 29.625 / 18.016 |
| standard/mr | compress | 12,582,912 | 11,989,041 / 11,989,041 | 38.642 / 18.577 | +51.9% | 2.080× | 645.95 | 36.177 / 16.202 | 53.047 / 41.609 |
| standard/mr | extract | 12,582,912 | 11,989,041 | 19.631 / 16.347 | +16.7% | 1.201× | 734.07 | 17.655 / 14.412 | 29.047 / 29.453 |
| standard/mw | compress | 12,582,912 | 5,650,362 / 5,650,362 | 318.046 / 207.098 | +34.9% | 1.536× | 57.94 | 315.408 / 204.555 | 41.000 / 35.688 |
| standard/mw | extract | 12,582,912 | 5,650,362 | 124.607 / 123.990 | +0.5% | 1.005× | 96.78 | 122.600 / 122.018 | 23.016 / 23.453 |
| standard/mz | compress | 12,582,912 | 4,559,392 / 4,559,392 | 468.055 / 297.254 | +36.5% | 1.575× | 40.37 | 465.803 / 294.993 | 45.000 / 41.141 |
| standard/mz | extract | 12,582,912 | 4,559,392 | 483.130 / 492.876 | -2.0% | 0.980× | 24.35 | 481.108 / 490.785 | 26.000 / 26.422 |
| standard/mx | compress | 12,582,912 | 3,722,562 / 3,722,562 | 4845.409 / 2491.563 | +48.6% | 1.945× | 4.82 | 4840.922 / 2488.595 | 98.461 / 82.664 |
| standard/mx | extract | 12,582,912 | 3,722,562 | 2068.593 / 2013.837 | +2.6% | 1.027× | 5.96 | 2066.072 / 2011.453 | 54.453 / 54.922 |
| standard/m1 | compress | 12,582,912 | 4,164,105 / 4,164,105 | 1913.960 / 1517.977 | +20.7% | 1.261× | 7.91 | 1910.958 / 1515.417 | 140.500 / 85.000 |
| standard/m1 | extract | 12,582,912 | 4,164,105 | 385.049 / 352.902 | +8.3% | 1.091× | 34.00 | 383.046 / 350.849 | 25.719 / 26.188 |
| standard/m2 | compress | 12,582,912 | 4,114,519 / 4,114,519 | 2247.240 / 1858.299 | +17.3% | 1.209× | 6.46 | 2244.133 / 1855.580 | 138.906 / 84.953 |
| standard/m2 | extract | 12,582,912 | 4,114,519 | 385.660 / 347.202 | +10.0% | 1.111× | 34.56 | 383.479 / 345.040 | 25.672 / 26.148 |
| standard/m3 | compress | 12,582,912 | 4,089,113 / 4,089,113 | 2593.132 / 2163.084 | +16.6% | 1.199× | 5.55 | 2589.761 / 2160.428 | 126.812 / 72.891 |
| standard/m3 | extract | 12,582,912 | 4,089,113 | 385.240 / 348.868 | +9.4% | 1.104× | 34.40 | 382.953 / 345.997 | 25.641 / 26.109 |
| standard/m3-32m-mozilla | compress | 51,220,480 | 14,467,287 / 14,467,287 | 15380.062 / 14146.849 | +8.0% | 1.087× | 3.45 | 15370.508 / 14140.297 | 619.594 / 408.547 |
| standard/m3-32m-mozilla | extract | 51,220,480 | 14,467,287 | 1314.646 / 1163.281 | +11.5% | 1.130× | 41.99 | 1297.760 / 1156.732 | 100.391 / 100.844 |
| ppm/mx-dickens | compress | 1,048,576 | 243,102 / 243,102 | 279.854 / 167.114 | +40.3% | 1.675× | 5.98 | 277.673 / 165.048 | 25.875 / 26.242 |
| ppm/mx-dickens | extract | 1,048,576 | 243,102 | 137.570 / 161.953 | -17.7% | 0.849× | 6.17 | 135.587 / 159.817 | 21.797 / 23.500 |
| ppm/mx-mozilla | compress | 1,048,576 | 637,318 / 637,318 | 552.850 / 251.033 | +54.6% | 2.202× | 3.98 | 550.501 / 248.728 | 32.438 / 34.062 |
| ppm/mx-mozilla | extract | 1,048,576 | 637,318 | 242.031 / 187.449 | +22.6% | 1.291× | 5.33 | 239.799 / 185.052 | 25.219 / 28.031 |
| ppm/mx-mr | compress | 1,048,576 | 206,021 / 206,021 | 367.935 / 219.174 | +40.4% | 1.679× | 4.56 | 365.614 / 216.923 | 31.875 / 30.594 |
| ppm/mx-mr | extract | 1,048,576 | 206,021 | 160.790 / 173.497 | -7.9% | 0.927× | 5.76 | 158.732 / 171.425 | 24.672 / 27.484 |
| ppm/mx-x-ray | compress | 1,048,576 | 468,310 / 468,310 | 613.473 / 313.027 | +49.0% | 1.960× | 3.19 | 610.579 / 310.648 | 31.875 / 30.570 |
| ppm/mx-x-ray | extract | 1,048,576 | 468,310 | 276.615 / 260.047 | +6.0% | 1.064× | 3.85 | 274.348 / 257.757 | 23.969 / 27.750 |
| lz78/mw-dickens | compress | 1,048,576 | 398,644 / 398,644 | 26.193 / 22.802 | +12.9% | 1.149× | 43.86 | 24.572 / 21.166 | 7.984 / 8.484 |
| lz78/mw-dickens | extract | 1,048,576 | 398,644 | 15.042 / 14.911 | +0.9% | 1.009× | 67.06 | 13.533 / 13.325 | 5.969 / 6.391 |
| lz78/mw-mozilla | compress | 1,048,576 | 766,912 / 766,912 | 17.553 / 15.443 | +12.0% | 1.137× | 64.75 | 15.973 / 13.819 | 7.812 / 8.328 |
| lz78/mw-mozilla | extract | 1,048,576 | 766,912 | 10.643 / 11.367 | -6.8% | 0.936× | 87.97 | 9.015 / 9.735 | 6.328 / 6.750 |
| lz78/mw-mr | compress | 1,048,576 | 334,230 / 334,230 | 27.432 / 18.853 | +31.3% | 1.455× | 53.04 | 25.784 / 17.247 | 7.922 / 8.422 |
| lz78/mw-mr | extract | 1,048,576 | 334,230 | 10.637 / 10.702 | -0.6% | 0.994× | 93.44 | 9.055 / 9.039 | 5.906 / 6.328 |
| lz78/mw-x-ray | compress | 1,048,576 | 782,618 / 782,618 | 47.008 / 28.638 | +39.1% | 1.641× | 34.92 | 45.389 / 27.050 | 7.828 / 8.344 |
| lz78/mw-x-ray | extract | 1,048,576 | 782,618 | 13.549 / 13.528 | +0.2% | 1.002× | 73.92 | 11.910 / 11.888 | 6.344 / 6.766 |
| lz78/mw-tiny | compress | 1 | 73 / 73 | 3.977 / 3.907 | +1.7% | 1.018× | 0.00 | 2.443 / 2.408 | 5.984 / 6.031 |
| lz78/mw-tiny | extract | 1 | 73 | 3.946 / 3.885 | +1.5% | 1.016× | 0.00 | 2.357 / 2.427 | 5.578 / 6.000 |
| lz78/mw-prune | compress | 1,048,576 | 424,743 / 424,743 | 25.421 / 22.517 | +11.4% | 1.129× | 44.41 | 23.575 / 20.727 | 8.000 / 8.500 |
| lz78/mw-prune | extract | 1,048,576 | 424,743 | 11.387 / 11.222 | +1.5% | 1.015× | 89.11 | 9.718 / 9.599 | 5.984 / 6.406 |
| rle/mr-dickens | compress | 1,048,576 | 1,048,347 / 1,048,347 | 6.851 / 4.979 | +27.3% | 1.376× | 200.83 | 5.175 / 3.285 | 9.594 / 8.578 |
| rle/mr-dickens | extract | 1,048,576 | 1,048,347 | 5.115 / 4.741 | +7.3% | 1.079× | 210.93 | 3.486 / 3.112 | 6.578 / 6.969 |
| rle/mr-mozilla | compress | 1,048,576 | 928,594 / 928,594 | 6.780 / 5.286 | +22.0% | 1.283× | 189.17 | 4.986 / 3.497 | 8.484 / 8.469 |
| rle/mr-mozilla | extract | 1,048,576 | 928,594 | 5.340 / 5.046 | +5.5% | 1.058× | 198.18 | 3.526 / 3.333 | 6.469 / 6.859 |
| rle/mr-literals | compress | 16,777,216 | 16,777,291 / 16,777,291 | 56.182 / 24.712 | +56.0% | 2.273× | 647.45 | 44.729 / 15.414 | 70.047 / 54.031 |
| rle/mr-literals | extract | 16,777,216 | 16,777,291 | 23.463 / 17.703 | +24.6% | 1.325× | 903.81 | 20.360 / 13.075 | 37.609 / 38.000 |
| rle/mr-runs | compress | 16,777,216 | 1,356 / 1,356 | 18.521 / 12.822 | +30.8% | 1.444× | 1247.81 | 16.398 / 10.657 | 38.031 / 38.031 |
| rle/mr-runs | extract | 16,777,216 | 1,356 | 12.195 / 12.423 | -1.9% | 0.982× | 1287.90 | 9.657 / 9.740 | 21.578 / 21.969 |
| rle/mr-escapes | compress | 16,777,216 | 33,554,506 / 33,554,506 | 54.833 / 55.611 | -1.4% | 0.986× | 287.72 | 51.237 / 51.951 | 102.047 / 70.031 |
| rle/mr-escapes | extract | 16,777,216 | 33,554,506 | 29.731 / 36.317 | -22.2% | 0.819× | 440.57 | 26.793 / 33.351 | 53.609 / 54.000 |
| rle/mr-short-runs | compress | 16,777,216 | 12,582,989 / 12,582,989 | 30.215 / 27.334 | +9.5% | 1.105× | 585.36 | 27.302 / 24.709 | 62.047 / 50.031 |
| rle/mr-short-runs | extract | 16,777,216 | 12,582,989 | 29.004 / 29.176 | -0.6% | 0.994× | 548.39 | 26.090 / 26.345 | 33.609 / 34.000 |
| store/m0-large | compress | 134,217,728 | 134,217,801 / 134,217,801 | 97.749 / 98.653 | -0.9% | 0.991× | 1297.47 | 87.523 / 87.712 | 390.031 / 262.000 |
| store/m0-large | extract | 134,217,728 | 134,217,801 | 91.856 / 84.693 | +7.8% | 1.085× | 1511.34 | 77.077 / 76.131 | 261.609 / 133.984 |
| store/m0-many | compress | 4,194,304 | 4,199,535 / 4,199,535 | 121.213 / 121.239 | -0.0% | 1.000× | 32.99 | 119.006 / 118.945 | 18.758 / 15.406 |
| store/m0-many | extract | 4,194,304 | 4,199,535 | 154.916 / 224.496 | -44.9% | 0.690× | 17.82 | 149.897 / 221.762 | 13.750 / 10.344 |
| transforms/plain | compress | 10,485,775 | 174,434 / 174,434 | 68.079 / 31.851 | +53.2% | 2.137× | 313.96 | 66.106 / 29.643 | 30.297 / 30.750 |
| transforms/plain | extract | 10,485,775 | 174,434 | 58.495 / 37.706 | +35.5% | 1.551× | 265.21 | 56.522 / 35.815 | 19.812 / 20.219 |
| transforms/filtered | compress | 10,485,775 | 199,905 / 199,905 | 82.728 / 38.397 | +53.6% | 2.155× | 260.43 | 80.679 / 36.287 | 30.328 / 30.797 |
| transforms/filtered | extract | 10,485,775 | 199,905 | 70.817 / 44.856 | +36.7% | 1.579× | 222.94 | 68.901 / 42.884 | 19.844 / 20.250 |
| transforms/payload | compress | 10,485,775 | 199,905 / 199,905 | 83.543 / 38.815 | +53.5% | 2.152× | 257.63 | 81.261 / 36.569 | 30.328 / 30.805 |
| transforms/payload | extract | 10,485,775 | 199,905 | 71.980 / 45.957 | +36.2% | 1.566× | 217.59 | 69.835 / 43.607 | 19.844 / 20.258 |
| transforms/headers | compress | 10,485,775 | 199,905 / 199,905 | 83.437 / 38.692 | +53.6% | 2.156× | 258.45 | 81.121 / 36.438 | 30.336 / 30.805 |
| transforms/headers | extract | 10,485,775 | 199,905 | 71.257 / 45.146 | +36.6% | 1.578× | 221.50 | 69.415 / 43.148 | 19.844 / 20.250 |
| transforms/ppm-filtered | compress | 10,485,775 | 111,787 / 111,787 | 648.950 / 330.910 | +49.0% | 1.961× | 30.22 | 646.197 / 328.316 | 79.594 / 69.484 |
| transforms/ppm-filtered | extract | 10,485,775 | 111,787 | 243.159 / 189.975 | +21.9% | 1.280× | 52.64 | 240.659 / 187.529 | 45.391 / 47.453 |
| transforms/lz78-filtered | compress | 10,485,775 | 11,142,338 / 11,142,338 | 149.625 / 136.587 | +8.7% | 1.095× | 73.21 | 146.639 / 133.557 | 47.562 / 36.969 |
| transforms/lz78-filtered | extract | 10,485,775 | 11,142,338 | 90.928 / 94.052 | -3.4% | 0.967× | 106.32 | 85.183 / 87.221 | 26.281 / 26.703 |
| match-alz/repetitive-m1 | compress | 917,504 | 149 / 149 | 14.016 / 13.208 | +5.8% | 1.061× | 66.25 | 12.269 / 11.570 | 23.766 / 17.344 |
| match-alz/repetitive-m1 | extract | 917,504 | 149 | 7.574 / 8.157 | -7.7% | 0.929× | 107.27 | 5.898 / 6.497 | 5.719 / 6.109 |
| match-alz/repetitive-m2 | compress | 917,504 | 149 / 149 | 17.682 / 16.199 | +8.4% | 1.092× | 54.02 | 15.961 / 14.621 | 23.766 / 17.344 |
| match-alz/repetitive-m2 | extract | 917,504 | 149 | 7.493 / 8.098 | -8.1% | 0.925× | 108.06 | 5.915 / 6.502 | 5.719 / 6.109 |
| match-alz/repetitive-m3 | compress | 917,504 | 149 / 149 | 23.895 / 21.269 | +11.0% | 1.123× | 41.14 | 22.076 / 19.569 | 22.484 / 16.781 |
| match-alz/repetitive-m3 | extract | 917,504 | 149 | 7.600 / 8.045 | -5.9% | 0.945× | 108.77 | 5.917 / 6.612 | 5.719 / 6.109 |
| match-alz/random-m3 | compress | 65,536 | 65,623 / 65,623 | 23.573 / 13.340 | +43.4% | 1.767× | 4.69 | 21.234 / 11.244 | 13.312 / 7.078 |
| match-alz/random-m3 | extract | 65,536 | 65,623 | 9.200 / 7.953 | +13.6% | 1.157× | 7.86 | 7.126 / 5.986 | 5.734 / 6.188 |
| match-alz/wrap-m3 | compress | 1,048,577 | 526,906 / 526,906 | 131.745 / 95.395 | +27.6% | 1.381× | 10.48 | 129.869 / 93.664 | 14.734 / 10.375 |
| match-alz/wrap-m3 | extract | 1,048,577 | 526,906 | 51.831 / 52.403 | -1.1% | 0.989× | 19.08 | 50.055 / 50.543 | 6.188 / 6.625 |
| match-lzp/repetitive-mz | compress | 917,504 | 198 / 198 | 6.943 / 5.102 | +26.5% | 1.361× | 171.49 | 5.628 / 3.652 | 9.266 / 8.562 |
| match-lzp/repetitive-mz | extract | 917,504 | 198 | 6.969 / 4.796 | +31.2% | 1.453× | 182.43 | 5.317 / 3.356 | 8.141 / 7.375 |
| match-lzp/repetitive-large-mz | compress | 14,680,064 | 955 / 955 | 54.071 / 24.170 | +55.3% | 2.237× | 579.23 | 51.837 / 22.017 | 38.047 / 38.031 |
| match-lzp/repetitive-large-mz | extract | 14,680,064 | 955 | 47.414 / 17.644 | +62.8% | 2.687× | 793.48 | 45.016 / 14.953 | 23.609 / 24.016 |
| match-lzp/heavy-mz | compress | 1,048,577 | 527,068 / 527,068 | 41.993 / 38.232 | +9.0% | 1.098× | 26.16 | 40.164 / 36.347 | 9.688 / 10.156 |
| match-lzp/heavy-mz | extract | 1,048,577 | 527,068 | 62.006 / 57.597 | +7.1% | 1.077× | 17.36 | 60.322 / 55.737 | 8.625 / 9.031 |
| match-lzp/random-mz | compress | 65,536 | 68,405 / 68,405 | 30.127 / 9.060 | +69.9% | 3.325× | 6.90 | 28.734 / 7.507 | 6.031 / 6.609 |
| match-lzp/random-mz | extract | 65,536 | 68,405 | 18.809 / 18.616 | +1.0% | 1.010× | 3.36 | 17.364 / 17.078 | 5.641 / 6.062 |
| executable/real-mz | compress | 1,754,079 | 605,559 / 605,559 | 103.466 / 47.442 | +54.1% | 2.181× | 35.26 | 101.527 / 45.844 | 11.750 / 14.359 |
| executable/real-mz | extract | 1,754,079 | 605,559 | 84.522 / 85.085 | -0.7% | 0.993× | 19.66 | 82.632 / 82.809 | 10.234 / 10.641 |
| executable/sparse-mz | compress | 4,194,304 | 2,475 / 2,475 | 19.904 / 10.061 | +49.5% | 1.978× | 397.58 | 18.024 / 8.275 | 18.062 / 18.016 |
| executable/sparse-mz | extract | 4,194,304 | 2,475 | 18.081 / 7.784 | +56.9% | 2.323× | 513.86 | 16.250 / 5.954 | 13.609 / 14.031 |
| executable/marker-free-mz | compress | 4,194,304 | 345 / 345 | 19.735 / 12.869 | +34.8% | 1.534× | 310.84 | 17.885 / 11.216 | 18.047 / 18.016 |
| executable/marker-free-mz | extract | 4,194,304 | 345 | 19.701 / 10.783 | +45.3% | 1.827× | 370.97 | 17.755 / 8.941 | 13.609 / 14.016 |
| executable/dense-mz | compress | 1,048,576 | 532,079 / 532,079 | 44.988 / 34.502 | +23.3% | 1.304× | 28.98 | 43.242 / 32.660 | 9.656 / 10.109 |
| executable/dense-mz | extract | 1,048,576 | 532,079 | 54.632 / 59.153 | -8.3% | 0.924× | 16.91 | 52.814 / 57.387 | 8.625 / 9.016 |
| executable/table-mz | compress | 1,048,576 | 184 / 184 | 10.152 / 8.246 | +18.8% | 1.231× | 121.28 | 8.434 / 6.662 | 10.531 / 9.484 |
| executable/table-mz | extract | 1,048,576 | 184 | 9.569 / 8.194 | +14.4% | 1.168× | 122.04 | 7.869 / 6.552 | 8.078 / 8.500 |
| multimedia/stride1-mz | compress | 2,097,155 | 9,280 / 9,280 | 15.679 / 9.130 | +41.8% | 1.717× | 219.06 | 14.001 / 7.453 | 14.094 / 14.078 |
| multimedia/stride1-mz | extract | 2,097,155 | 9,280 | 13.974 / 8.054 | +42.4% | 1.735× | 248.33 | 12.266 / 6.475 | 11.641 / 12.047 |
| multimedia/stride2-mz | compress | 2,097,155 | 9,311 / 9,311 | 15.835 / 8.845 | +44.1% | 1.790× | 226.12 | 13.959 / 7.079 | 14.094 / 14.078 |
| multimedia/stride2-mz | extract | 2,097,155 | 9,311 | 13.884 / 8.018 | +42.3% | 1.732× | 249.44 | 12.232 / 6.271 | 11.641 / 12.047 |
| multimedia/stride3-mz | compress | 2,097,155 | 9,287 / 9,287 | 15.590 / 8.681 | +44.3% | 1.796× | 230.38 | 13.833 / 7.138 | 14.094 / 14.078 |
| multimedia/stride3-mz | extract | 2,097,155 | 9,287 | 14.123 / 7.945 | +43.7% | 1.778× | 251.73 | 12.314 / 6.164 | 11.641 / 12.047 |
| multimedia/stride4-mz | compress | 2,097,155 | 9,305 / 9,305 | 15.760 / 8.693 | +44.8% | 1.813× | 230.06 | 14.003 / 6.927 | 14.094 / 14.078 |
| multimedia/stride4-mz | extract | 2,097,155 | 9,305 | 14.011 / 7.995 | +42.9% | 1.753× | 250.16 | 12.276 / 6.208 | 11.641 / 12.047 |
| multimedia/stride3-m1 | compress | 2,097,155 | 8,331 / 8,331 | 24.309 / 21.526 | +11.4% | 1.129× | 92.91 | 21.927 / 19.373 | 59.250 / 48.297 |
| multimedia/stride3-m1 | extract | 2,097,155 | 8,331 | 6.920 / 6.139 | +11.3% | 1.127× | 325.80 | 5.252 / 4.421 | 9.750 / 12.172 |
| multimedia/stride3-mw | compress | 2,097,155 | 2,239,300 / 2,239,300 | 32.936 / 30.568 | +7.2% | 1.077× | 65.43 | 31.064 / 28.646 | 14.406 / 12.297 |
| multimedia/stride3-mw | extract | 2,097,155 | 2,239,300 | 20.781 / 21.621 | -4.0% | 0.961× | 92.50 | 19.062 / 19.632 | 9.766 / 10.188 |
| multimedia/stride3-mz-off | compress | 2,097,155 | 9,290 / 9,290 | 13.576 / 8.039 | +40.8% | 1.689× | 248.78 | 11.730 / 6.160 | 14.094 / 14.062 |
| multimedia/stride3-mz-off | extract | 2,097,155 | 9,290 | 12.148 / 7.595 | +37.5% | 1.600× | 263.33 | 10.261 / 5.767 | 11.641 / 12.047 |
| multimedia/stride3-noise-mz | compress | 2,097,155 | 2,180,790 / 2,180,790 | 133.666 / 75.581 | +43.5% | 1.769× | 26.46 | 131.574 / 73.541 | 18.250 / 18.734 |
| multimedia/stride3-noise-mz | extract | 2,097,155 | 2,180,790 | 150.274 / 147.461 | +1.9% | 1.019× | 13.56 | 148.201 / 145.584 | 13.734 / 14.141 |
| multimedia/stride3-toggle-mz | compress | 2,097,155 | 248 / 248 | 13.002 / 7.970 | +38.7% | 1.631× | 250.95 | 11.409 / 6.239 | 14.078 / 14.062 |
| multimedia/stride3-toggle-mz | extract | 2,097,155 | 248 | 12.856 / 6.581 | +48.8% | 1.953× | 303.89 | 10.950 / 4.680 | 11.625 / 12.031 |
| multimedia/mixed-media-mz | compress | 1,310,720 | 52,752 / 52,752 | 22.558 / 11.487 | +49.1% | 1.964× | 108.82 | 20.738 / 9.823 | 10.094 / 10.734 |
| multimedia/mixed-media-mz | extract | 1,310,720 | 52,752 | 17.624 / 14.854 | +15.7% | 1.187× | 84.15 | 15.906 / 13.039 | 8.422 / 8.828 |
| multimedia/mixed-media-m1 | compress | 1,310,720 | 21,108 / 21,108 | 31.213 / 26.894 | +13.8% | 1.161× | 46.48 | 29.078 / 24.918 | 35.500 / 27.656 |
| multimedia/mixed-media-m1 | extract | 1,310,720 | 21,108 | 10.334 / 7.583 | +26.6% | 1.363× | 164.84 | 8.706 / 5.936 | 6.984 / 7.406 |
| multimedia/mixed-media-mx | compress | 1,310,720 | 20,788 / 20,788 | 94.741 / 52.828 | +44.2% | 1.793× | 23.66 | 92.144 / 50.297 | 33.000 / 31.094 |
| multimedia/mixed-media-mx | extract | 1,310,720 | 20,788 | 37.681 / 31.802 | +15.6% | 1.185× | 39.31 | 35.309 / 29.625 | 21.922 / 27.859 |
| multimedia/mixed-media-mw | compress | 1,310,720 | 1,392,948 / 1,392,948 | 23.611 / 21.089 | +10.7% | 1.120× | 59.27 | 21.667 / 19.273 | 8.828 / 8.750 |
| multimedia/mixed-media-mw | extract | 1,310,720 | 1,392,948 | 16.275 / 15.927 | +2.1% | 1.022× | 78.48 | 14.233 / 14.120 | 7.375 / 7.375 |
| copy-lzp/tiny-mz-off | compress | 1,023 | 1,201 / 1,201 | 4.165 / 4.250 | -2.0% | 0.980× | 0.23 | 2.774 / 2.631 | 6.000 / 5.969 |
| copy-lzp/tiny-mz-off | extract | 1,023 | 1,201 | 4.340 / 4.162 | +4.1% | 1.043× | 0.23 | 2.618 / 2.553 | 5.562 / 6.000 |
| copy-lzp/normal-mz-off | compress | 786,432 | 264,278 / 264,278 | 44.366 / 26.313 | +40.7% | 1.686× | 28.50 | 42.654 / 24.552 | 9.641 / 8.438 |
| copy-lzp/normal-mz-off | extract | 786,432 | 264,278 | 39.907 / 41.652 | -4.4% | 0.958× | 18.01 | 37.935 / 39.793 | 7.859 / 9.172 |
| copy-lzp/incompressible-mz-off | compress | 4,194,304 | 4,362,343 / 4,362,343 | 201.800 / 140.090 | +30.6% | 1.441× | 28.55 | 199.509 / 137.748 | 28.484 / 24.766 |
| copy-lzp/incompressible-mz-off | extract | 4,194,304 | 4,362,343 | 265.284 / 270.817 | -2.1% | 0.980× | 14.77 | 263.185 / 268.572 | 17.797 / 18.203 |
| copy-lzp/text-mz-off | compress | 2,097,152 | 660,112 / 660,112 | 66.173 / 60.109 | +9.2% | 1.101× | 33.27 | 64.312 / 58.413 | 13.781 / 14.250 |
| copy-lzp/text-mz-off | extract | 2,097,152 | 660,112 | 79.961 / 82.656 | -3.4% | 0.967× | 24.20 | 78.192 / 80.570 | 12.000 / 12.500 |
| copy-lzp/binary-mz-off | compress | 2,097,152 | 645,156 / 645,156 | 75.437 / 44.436 | +41.1% | 1.698× | 45.01 | 73.595 / 42.565 | 13.766 / 14.234 |
| copy-lzp/binary-mz-off | extract | 2,097,152 | 645,156 | 73.340 / 73.742 | -0.5% | 0.995× | 27.12 | 71.679 / 71.878 | 11.984 / 12.641 |
| copy-lzp/executable-mz-off | compress | 2,097,152 | 1,651,297 / 1,651,297 | 110.431 / 62.831 | +43.1% | 1.758× | 31.83 | 108.308 / 60.959 | 17.672 / 18.141 |
| copy-lzp/executable-mz-off | extract | 2,097,152 | 1,651,297 | 122.796 / 121.351 | +1.2% | 1.012× | 16.48 | 120.670 / 119.315 | 12.672 / 13.406 |
| copy-lzp/period1-mz-off | compress | 2,097,152 | 225 / 225 | 11.435 / 8.553 | +25.2% | 1.337× | 233.83 | 9.611 / 6.769 | 14.031 / 13.500 |
| copy-lzp/period1-mz-off | extract | 2,097,152 | 225 | 10.388 / 7.342 | +29.3% | 1.415× | 272.39 | 8.505 / 5.661 | 11.609 / 11.516 |
| copy-lzp/period7-mz-off | compress | 2,097,152 | 234 / 234 | 11.588 / 8.158 | +29.6% | 1.420× | 245.16 | 9.808 / 6.311 | 14.031 / 13.500 |
| copy-lzp/period7-mz-off | extract | 2,097,152 | 234 | 10.746 / 7.441 | +30.8% | 1.444× | 268.80 | 8.849 / 5.618 | 11.609 / 11.516 |
| copy-lzp/period31-mz-off | compress | 2,097,152 | 268 / 268 | 11.556 / 7.283 | +37.0% | 1.587× | 274.61 | 9.757 / 5.456 | 14.031 / 13.500 |
| copy-lzp/period31-mz-off | extract | 2,097,152 | 268 | 10.847 / 6.321 | +41.7% | 1.716× | 316.38 | 8.921 / 4.546 | 11.609 / 11.516 |
| copy-lzp/long-mz-off | compress | 4,194,304 | 3,272 / 3,272 | 19.181 / 9.727 | +49.3% | 1.972× | 411.23 | 17.240 / 7.949 | 18.062 / 18.016 |
| copy-lzp/long-mz-off | extract | 4,194,304 | 3,272 | 17.073 / 7.881 | +53.8% | 2.166× | 507.52 | 15.294 / 5.859 | 13.609 / 14.031 |
| copy-lzp/wrap-mz-off | compress | 3,145,728 | 418 / 418 | 14.990 / 8.070 | +46.2% | 1.857× | 371.75 | 13.154 / 6.221 | 12.016 / 12.000 |
| copy-lzp/wrap-mz-off | extract | 3,145,728 | 418 | 13.796 / 6.447 | +53.3% | 2.140× | 465.35 | 11.976 / 4.760 | 8.578 / 9.000 |

#### Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| standard/m0 | compress | 12,582,912 | 12,583,106 / 12,583,106 | 18.376 / 21.376 | -16.3% | 0.860× | 561.37 | 9.970 / 11.000 | 42.062 / 30.156 |
| standard/m0 | extract | 12,582,912 | 12,583,106 | 11.740 / 12.947 | -10.3% | 0.907× | 926.84 | 9.889 / 10.953 | 29.562 / 18.016 |
| standard/mr | compress | 12,582,912 | 11,989,041 / 11,989,041 | 31.373 / 18.849 | +39.9% | 1.664× | 636.65 | 28.909 / 16.259 | 52.938 / 41.609 |
| standard/mr | extract | 12,582,912 | 11,989,041 | 18.999 / 16.723 | +12.0% | 1.136× | 717.56 | 16.985 / 14.531 | 28.984 / 29.453 |
| standard/mz | compress | 12,582,912 | 4,559,327 / 4,559,392 | 463.031 / 297.742 | +35.7% | 1.555× | 40.30 | 460.276 / 295.411 | 56.906 / 41.141 |
| standard/mz | extract | 12,582,912 | 4,559,392 | 480.816 / 495.394 | -3.0% | 0.971× | 24.22 | 477.285 / 493.286 | 25.953 / 26.422 |
| standard/mx | compress | 12,582,912 | 3,721,613 / 3,722,562 | 2883.075 / 2468.943 | +14.4% | 1.168× | 4.86 | 2880.135 / 2465.809 | 96.406 / 82.602 |
| standard/mx | extract | 12,582,912 | 3,722,562 | 2071.275 / 2029.392 | +2.0% | 1.021× | 5.91 | 2067.762 / 2027.122 | 54.469 / 54.930 |
| standard/m1 | compress | 12,582,912 | 4,164,105 / 4,164,105 | 1828.653 / 1515.786 | +17.1% | 1.206× | 7.92 | 1825.499 / 1512.988 | 140.383 / 85.000 |
| standard/m1 | extract | 12,582,912 | 4,164,105 | 384.150 / 353.582 | +8.0% | 1.086× | 33.94 | 381.964 / 351.414 | 25.719 / 26.188 |
| standard/m2 | compress | 12,582,912 | 4,114,519 / 4,114,519 | 2144.341 / 1859.459 | +13.3% | 1.153× | 6.45 | 2141.041 / 1856.736 | 138.797 / 84.953 |
| standard/m2 | extract | 12,582,912 | 4,114,519 | 385.122 / 347.653 | +9.7% | 1.108× | 34.52 | 382.858 / 345.388 | 25.672 / 26.141 |
| standard/m3 | compress | 12,582,912 | 4,089,113 / 4,089,113 | 2463.450 / 2155.705 | +12.5% | 1.143× | 5.57 | 2460.496 / 2153.090 | 126.719 / 72.891 |
| standard/m3 | extract | 12,582,912 | 4,089,113 | 383.194 / 347.728 | +9.3% | 1.102× | 34.51 | 381.063 / 345.571 | 25.641 / 26.109 |
| standard/m3-32m-mozilla | compress | 51,220,480 | 14,467,287 / 14,467,287 | 15059.372 / 14345.087 | +4.7% | 1.050× | 3.41 | 15048.797 / 14338.558 | 619.609 / 408.359 |
| standard/m3-32m-mozilla | extract | 51,220,480 | 14,467,287 | 1291.906 / 1163.910 | +9.9% | 1.110× | 41.97 | 1286.971 / 1159.479 | 100.406 / 100.844 |
| ppm/mx-dickens | compress | 1,048,576 | 243,102 / 243,102 | 146.554 / 168.140 | -14.7% | 0.872× | 5.95 | 144.416 / 165.909 | 23.586 / 26.242 |
| ppm/mx-dickens | extract | 1,048,576 | 243,102 | 137.443 / 161.806 | -17.7% | 0.849× | 6.18 | 135.459 / 159.747 | 21.797 / 23.500 |
| ppm/mx-mozilla | compress | 1,048,576 | 637,282 / 637,318 | 325.308 / 250.253 | +23.1% | 1.300× | 4.00 | 322.910 / 247.829 | 27.656 / 34.062 |
| ppm/mx-mozilla | extract | 1,048,576 | 637,318 | 245.457 / 188.267 | +23.3% | 1.304× | 5.31 | 243.065 / 185.961 | 25.234 / 28.031 |
| ppm/mx-mr | compress | 1,048,576 | 206,021 / 206,021 | 215.235 / 218.974 | -1.7% | 0.983× | 4.57 | 213.148 / 216.732 | 29.461 / 30.578 |
| ppm/mx-mr | extract | 1,048,576 | 206,021 | 160.204 / 173.304 | -8.2% | 0.924× | 5.77 | 158.198 / 171.116 | 24.688 / 27.484 |
| ppm/mx-x-ray | compress | 1,048,576 | 468,310 / 468,310 | 347.139 / 312.025 | +10.1% | 1.113× | 3.20 | 344.853 / 309.683 | 28.516 / 30.562 |
| ppm/mx-x-ray | extract | 1,048,576 | 468,310 | 276.432 / 259.824 | +6.0% | 1.064× | 3.85 | 274.163 / 257.460 | 23.992 / 27.750 |
| lz78/mw-tiny | extract | 1 | 73 | 3.776 / 3.912 | -3.6% | 0.965× | 0.00 | 2.255 / 2.453 | 5.578 / 6.000 |
| rle/mr-dickens | compress | 1,048,576 | 1,048,347 / 1,048,347 | 5.941 / 4.825 | +18.8% | 1.231× | 207.25 | 4.330 / 3.240 | 9.594 / 8.578 |
| rle/mr-dickens | extract | 1,048,576 | 1,048,347 | 4.910 / 4.645 | +5.4% | 1.057× | 215.29 | 3.302 / 3.091 | 6.531 / 6.969 |
| rle/mr-mozilla | compress | 1,048,576 | 928,594 / 928,594 | 5.796 / 5.052 | +12.8% | 1.147× | 197.96 | 4.120 / 3.445 | 8.484 / 8.469 |
| rle/mr-mozilla | extract | 1,048,576 | 928,594 | 5.011 / 4.891 | +2.4% | 1.025× | 204.47 | 3.397 / 3.285 | 6.422 / 6.859 |
| rle/mr-literals | compress | 16,777,216 | 16,777,291 / 16,777,291 | 38.311 / 18.401 | +52.0% | 2.082× | 869.52 | 35.192 / 15.446 | 70.047 / 54.031 |
| rle/mr-literals | extract | 16,777,216 | 16,777,291 | 22.687 / 15.720 | +30.7% | 1.443× | 1017.83 | 20.006 / 12.999 | 37.562 / 38.000 |
| rle/mr-runs | compress | 16,777,216 | 1,356 / 1,356 | 15.944 / 12.889 | +19.2% | 1.237× | 1241.32 | 13.634 / 10.706 | 38.031 / 38.031 |
| rle/mr-runs | extract | 16,777,216 | 1,356 | 12.212 / 12.105 | +0.9% | 1.009× | 1321.79 | 9.553 / 9.652 | 21.531 / 21.969 |
| rle/mr-escapes | compress | 16,777,216 | 33,554,506 / 33,554,506 | 57.087 / 64.615 | -13.2% | 0.883× | 247.62 | 50.405 / 52.031 | 102.062 / 70.031 |
| rle/mr-escapes | extract | 16,777,216 | 33,554,506 | 30.911 / 39.697 | -28.4% | 0.779× | 403.05 | 26.580 / 33.418 | 53.562 / 54.000 |
| rle/mr-short-runs | compress | 16,777,216 | 12,582,989 / 12,582,989 | 27.050 / 27.428 | -1.4% | 0.986× | 583.35 | 24.245 / 24.764 | 62.047 / 50.031 |
| rle/mr-short-runs | extract | 16,777,216 | 12,582,989 | 28.479 / 29.098 | -2.2% | 0.979× | 549.86 | 25.712 / 26.332 | 33.562 / 34.000 |
| store/m0-large | compress | 134,217,728 | 134,217,801 / 134,217,801 | 95.563 / 96.179 | -0.6% | 0.994× | 1330.85 | 83.604 / 87.782 | 390.031 / 262.000 |
| store/m0-large | extract | 134,217,728 | 134,217,801 | 83.023 / 83.596 | -0.7% | 0.993× | 1531.17 | 74.730 / 75.858 | 261.562 / 133.984 |
| store/m0-many | compress | 4,194,304 | 4,199,535 / 4,199,535 | 27.489 / 120.976 | -340.1% | 0.227× | 33.06 | 25.281 / 118.879 | 18.328 / 15.391 |
| store/m0-many | extract | 4,194,304 | 4,199,535 | 116.951 / 227.376 | -94.4% | 0.514× | 17.59 | 114.041 / 223.497 | 13.656 / 10.344 |
| transforms/plain | compress | 10,485,775 | 174,434 / 174,434 | 68.388 / 31.789 | +53.5% | 2.151× | 314.57 | 66.173 / 29.618 | 42.281 / 30.750 |
| transforms/plain | extract | 10,485,775 | 174,434 | 59.616 / 39.391 | +33.9% | 1.513× | 253.86 | 57.489 / 37.193 | 19.766 / 20.219 |
| transforms/filtered | compress | 10,485,775 | 199,892 / 199,905 | 83.038 / 38.487 | +53.7% | 2.158× | 259.83 | 80.813 / 36.330 | 42.312 / 30.797 |
| transforms/filtered | extract | 10,485,775 | 199,905 | 71.065 / 44.851 | +36.9% | 1.584× | 222.96 | 69.117 / 42.796 | 19.797 / 20.250 |
| transforms/payload | compress | 10,485,775 | 199,892 / 199,905 | 89.120 / 41.253 | +53.7% | 2.160× | 242.41 | 86.534 / 38.474 | 42.312 / 30.805 |
| transforms/payload | extract | 10,485,775 | 199,905 | 70.703 / 45.272 | +36.0% | 1.562× | 220.88 | 68.762 / 43.108 | 19.797 / 20.250 |
| transforms/headers | compress | 10,485,775 | 199,892 / 199,905 | 83.581 / 38.587 | +53.8% | 2.166× | 259.15 | 81.344 / 36.402 | 42.312 / 30.797 |
| transforms/headers | extract | 10,485,775 | 199,905 | 70.970 / 45.225 | +36.3% | 1.569× | 221.12 | 68.882 / 43.240 | 19.797 / 20.250 |
| transforms/ppm-filtered | compress | 10,485,775 | 111,784 / 111,787 | 427.701 / 330.510 | +22.7% | 1.294× | 30.26 | 424.896 / 328.004 | 73.625 / 69.469 |
| transforms/ppm-filtered | extract | 10,485,775 | 111,787 | 244.198 / 189.595 | +22.4% | 1.288× | 52.74 | 241.647 / 187.265 | 45.375 / 47.453 |
| match-alz/repetitive-m1 | compress | 917,504 | 149 / 149 | 13.676 / 13.179 | +3.6% | 1.038× | 66.39 | 11.911 / 11.674 | 23.719 / 17.344 |
| match-alz/repetitive-m1 | extract | 917,504 | 149 | 7.304 / 8.020 | -9.8% | 0.911× | 109.11 | 5.732 / 6.500 | 5.719 / 6.109 |
| match-alz/repetitive-m2 | compress | 917,504 | 149 / 149 | 17.335 / 16.310 | +5.9% | 1.063× | 53.65 | 15.647 / 14.712 | 23.719 / 17.344 |
| match-alz/repetitive-m2 | extract | 917,504 | 149 | 7.270 / 8.291 | -14.0% | 0.877× | 105.53 | 5.768 / 6.537 | 5.719 / 6.109 |
| match-alz/repetitive-m3 | compress | 917,504 | 149 / 149 | 23.833 / 21.434 | +10.1% | 1.112× | 40.82 | 22.117 / 19.627 | 22.453 / 16.781 |
| match-alz/repetitive-m3 | extract | 917,504 | 149 | 7.457 / 8.316 | -11.5% | 0.897× | 105.22 | 5.832 / 6.560 | 5.719 / 6.109 |
| match-alz/random-m3 | compress | 65,536 | 65,623 / 65,623 | 20.212 / 11.964 | +40.8% | 1.689× | 5.22 | 18.580 / 10.479 | 13.328 / 7.078 |
| match-alz/random-m3 | extract | 65,536 | 65,623 | 7.870 / 7.171 | +8.9% | 1.098× | 8.72 | 6.381 / 5.603 | 5.734 / 6.188 |
| match-alz/wrap-m3 | compress | 1,048,577 | 526,906 / 526,906 | 110.710 / 95.450 | +13.8% | 1.160× | 10.48 | 108.869 / 93.576 | 14.719 / 10.375 |
| match-alz/wrap-m3 | extract | 1,048,577 | 526,906 | 52.155 / 51.781 | +0.7% | 1.007× | 19.31 | 50.524 / 49.933 | 6.203 / 6.625 |
| match-lzp/repetitive-mz | compress | 917,504 | 198 / 198 | 7.082 / 5.691 | +19.6% | 1.244× | 153.75 | 5.420 / 3.937 | 9.266 / 8.562 |
| match-lzp/repetitive-mz | extract | 917,504 | 198 | 6.536 / 4.983 | +23.8% | 1.312× | 175.59 | 5.134 / 3.358 | 8.109 / 7.375 |
| match-lzp/repetitive-large-mz | compress | 14,680,064 | 955 / 955 | 54.235 / 23.935 | +55.9% | 2.266× | 584.93 | 52.020 / 21.860 | 50.047 / 38.031 |
| match-lzp/repetitive-large-mz | extract | 14,680,064 | 955 | 51.605 / 17.649 | +65.8% | 2.924× | 793.24 | 45.023 / 15.047 | 23.578 / 24.016 |
| match-lzp/heavy-mz | compress | 1,048,577 | 527,068 / 527,068 | 40.698 / 37.963 | +6.7% | 1.072× | 26.34 | 38.999 / 36.343 | 9.688 / 10.156 |
| match-lzp/heavy-mz | extract | 1,048,577 | 527,068 | 56.562 / 56.274 | +0.5% | 1.005× | 17.77 | 54.757 / 54.526 | 8.594 / 9.031 |
| match-lzp/random-mz | compress | 65,536 | 68,405 / 68,405 | 29.947 / 9.277 | +69.0% | 3.228× | 6.74 | 28.259 / 7.601 | 6.047 / 6.609 |
| match-lzp/random-mz | extract | 65,536 | 68,405 | 18.781 / 18.702 | +0.4% | 1.004× | 3.34 | 17.271 / 17.052 | 5.609 / 6.062 |
| executable/real-mz | compress | 1,754,079 | 605,559 / 605,559 | 101.800 / 47.942 | +52.9% | 2.123× | 34.89 | 99.765 / 46.034 | 11.688 / 14.359 |
| executable/real-mz | extract | 1,754,079 | 605,559 | 84.376 / 84.828 | -0.5% | 0.995× | 19.72 | 82.522 / 82.728 | 10.188 / 10.641 |
| executable/sparse-mz | compress | 4,194,304 | 2,475 / 2,475 | 19.670 / 9.926 | +49.5% | 1.982× | 402.99 | 17.989 / 8.227 | 22.047 / 18.016 |
| executable/sparse-mz | extract | 4,194,304 | 2,475 | 17.754 / 7.684 | +56.7% | 2.311× | 520.57 | 16.063 / 5.933 | 13.578 / 14.031 |
| executable/marker-free-mz | compress | 4,194,304 | 345 / 345 | 19.685 / 12.906 | +34.4% | 1.525× | 309.93 | 17.822 / 11.176 | 22.047 / 18.016 |
| executable/marker-free-mz | extract | 4,194,304 | 345 | 19.905 / 10.976 | +44.9% | 1.813× | 364.42 | 18.092 / 8.916 | 13.578 / 14.016 |
| executable/dense-mz | compress | 1,048,576 | 532,079 / 532,079 | 43.872 / 34.228 | +22.0% | 1.282× | 29.22 | 42.147 / 32.467 | 9.672 / 10.109 |
| executable/dense-mz | extract | 1,048,576 | 532,079 | 53.402 / 59.673 | -11.7% | 0.895× | 16.76 | 51.706 / 57.922 | 8.594 / 9.016 |
| executable/table-mz | compress | 1,048,576 | 184 / 184 | 9.853 / 8.339 | +15.4% | 1.182× | 119.92 | 8.224 / 6.792 | 10.531 / 9.484 |
| executable/table-mz | extract | 1,048,576 | 184 | 9.504 / 8.331 | +12.3% | 1.141× | 120.03 | 7.747 / 6.582 | 8.047 / 8.500 |
| multimedia/stride1-mz | compress | 2,097,155 | 9,280 / 9,280 | 15.514 / 9.151 | +41.0% | 1.695× | 218.55 | 13.681 / 7.478 | 14.094 / 14.078 |
| multimedia/stride1-mz | extract | 2,097,155 | 9,280 | 13.820 / 8.259 | +40.2% | 1.673× | 242.15 | 12.014 / 6.441 | 11.609 / 12.047 |
| multimedia/stride2-mz | compress | 2,097,155 | 9,311 / 9,311 | 15.813 / 8.983 | +43.2% | 1.760× | 222.64 | 14.020 / 7.128 | 14.094 / 14.078 |
| multimedia/stride2-mz | extract | 2,097,155 | 9,311 | 13.901 / 8.121 | +41.6% | 1.712× | 246.26 | 12.091 / 6.306 | 11.609 / 12.047 |
| multimedia/stride3-mz | compress | 2,097,155 | 9,287 / 9,287 | 15.433 / 8.820 | +42.9% | 1.750× | 226.77 | 13.600 / 7.154 | 14.094 / 14.078 |
| multimedia/stride3-mz | extract | 2,097,155 | 9,287 | 14.691 / 8.655 | +41.1% | 1.697× | 231.09 | 12.633 / 6.699 | 11.609 / 12.047 |
| multimedia/stride4-mz | compress | 2,097,155 | 9,305 / 9,305 | 15.621 / 8.446 | +45.9% | 1.849× | 236.80 | 13.737 / 6.902 | 14.094 / 14.078 |
| multimedia/stride4-mz | extract | 2,097,155 | 9,305 | 13.959 / 8.030 | +42.5% | 1.738× | 249.07 | 12.077 / 6.198 | 11.609 / 12.047 |
| multimedia/stride3-m1 | compress | 2,097,155 | 8,331 / 8,331 | 23.369 / 21.558 | +7.7% | 1.084× | 92.77 | 21.137 / 19.524 | 59.203 / 48.297 |
| multimedia/stride3-m1 | extract | 2,097,155 | 8,331 | 6.806 / 6.379 | +6.3% | 1.067× | 313.51 | 4.913 / 4.454 | 9.750 / 12.172 |
| multimedia/stride3-mz-off | compress | 2,097,155 | 9,290 / 9,290 | 13.125 / 7.918 | +39.7% | 1.658× | 252.58 | 11.616 / 6.146 | 14.094 / 14.062 |
| multimedia/stride3-mz-off | extract | 2,097,155 | 9,290 | 12.104 / 7.543 | +37.7% | 1.605× | 265.14 | 10.104 / 5.694 | 11.609 / 12.047 |
| multimedia/stride3-noise-mz | compress | 2,097,155 | 2,180,790 / 2,180,790 | 132.308 / 75.805 | +42.7% | 1.745× | 26.38 | 130.419 / 73.777 | 18.266 / 18.734 |
| multimedia/stride3-noise-mz | extract | 2,097,155 | 2,180,790 | 146.987 / 147.972 | -0.7% | 0.993× | 13.52 | 144.935 / 146.044 | 13.703 / 14.141 |
| multimedia/stride3-toggle-mz | compress | 2,097,155 | 248 / 248 | 12.768 / 7.953 | +37.7% | 1.605× | 251.47 | 11.159 / 6.259 | 14.078 / 14.062 |
| multimedia/stride3-toggle-mz | extract | 2,097,155 | 248 | 12.429 / 6.270 | +49.6% | 1.982× | 318.97 | 10.637 / 4.600 | 11.594 / 12.031 |
| multimedia/mixed-media-mz | compress | 1,310,720 | 52,752 / 52,752 | 21.643 / 11.497 | +46.9% | 1.882× | 108.73 | 20.026 / 9.766 | 10.062 / 10.734 |
| multimedia/mixed-media-mz | extract | 1,310,720 | 52,752 | 17.166 / 15.010 | +12.6% | 1.144× | 83.28 | 15.603 / 13.192 | 8.375 / 8.828 |
| multimedia/mixed-media-m1 | compress | 1,310,720 | 21,108 / 21,108 | 30.903 / 27.665 | +10.5% | 1.117× | 45.18 | 28.428 / 25.635 | 35.422 / 27.656 |
| multimedia/mixed-media-m1 | extract | 1,310,720 | 21,108 | 11.196 / 8.104 | +27.6% | 1.382× | 154.24 | 8.907 / 6.259 | 6.969 / 7.406 |
| multimedia/mixed-media-mx | compress | 1,310,720 | 20,788 / 20,788 | 63.585 / 52.116 | +18.0% | 1.220× | 23.98 | 61.245 / 49.825 | 24.977 / 31.094 |
| multimedia/mixed-media-mx | extract | 1,310,720 | 20,788 | 37.920 / 31.739 | +16.3% | 1.195× | 39.38 | 35.518 / 29.654 | 21.922 / 27.859 |
| copy-lzp/tiny-mz-off | compress | 1,023 | 1,201 / 1,201 | 4.020 / 4.221 | -5.0% | 0.952× | 0.23 | 2.423 / 2.546 | 5.984 / 5.969 |
| copy-lzp/tiny-mz-off | extract | 1,023 | 1,201 | 4.148 / 4.383 | -5.7% | 0.946× | 0.22 | 2.554 / 2.692 | 5.516 / 6.000 |
| copy-lzp/normal-mz-off | compress | 786,432 | 264,278 / 264,278 | 42.769 / 26.486 | +38.1% | 1.615× | 28.32 | 40.951 / 24.595 | 9.547 / 8.438 |
| copy-lzp/normal-mz-off | extract | 786,432 | 264,278 | 39.375 / 41.521 | -5.5% | 0.948× | 18.06 | 37.394 / 39.553 | 7.812 / 9.172 |
| copy-lzp/incompressible-mz-off | compress | 4,194,304 | 4,362,343 / 4,362,343 | 201.413 / 139.313 | +30.8% | 1.446× | 28.71 | 199.065 / 136.979 | 28.312 / 24.766 |
| copy-lzp/incompressible-mz-off | extract | 4,194,304 | 4,362,343 | 259.570 / 271.256 | -4.5% | 0.957× | 14.75 | 257.526 / 269.065 | 17.766 / 18.203 |
| copy-lzp/text-mz-off | compress | 2,097,152 | 660,112 / 660,112 | 65.107 / 60.363 | +7.3% | 1.079× | 33.13 | 63.257 / 58.455 | 13.797 / 14.250 |
| copy-lzp/text-mz-off | extract | 2,097,152 | 660,112 | 78.068 / 82.753 | -6.0% | 0.943× | 24.17 | 76.221 / 80.855 | 11.969 / 12.500 |
| copy-lzp/binary-mz-off | compress | 2,097,152 | 645,156 / 645,156 | 75.206 / 44.521 | +40.8% | 1.689× | 44.92 | 73.247 / 42.629 | 13.781 / 14.234 |
| copy-lzp/binary-mz-off | extract | 2,097,152 | 645,156 | 73.063 / 72.636 | +0.6% | 1.006× | 27.53 | 71.098 / 70.862 | 11.953 / 12.641 |
| copy-lzp/executable-mz-off | compress | 2,097,152 | 1,651,297 / 1,651,297 | 110.397 / 62.841 | +43.1% | 1.757× | 31.83 | 107.859 / 60.892 | 17.688 / 18.141 |
| copy-lzp/executable-mz-off | extract | 2,097,152 | 1,651,297 | 121.523 / 122.223 | -0.6% | 0.994× | 16.36 | 119.483 / 120.152 | 12.641 / 13.406 |
| copy-lzp/period1-mz-off | compress | 2,097,152 | 225 / 225 | 11.002 / 8.340 | +24.2% | 1.319× | 239.81 | 9.316 / 6.776 | 14.031 / 13.500 |
| copy-lzp/period1-mz-off | extract | 2,097,152 | 225 | 10.274 / 7.343 | +28.5% | 1.399× | 272.35 | 8.460 / 5.577 | 11.578 / 11.516 |
| copy-lzp/period7-mz-off | compress | 2,097,152 | 234 / 234 | 11.255 / 8.211 | +27.0% | 1.371× | 243.56 | 9.526 / 6.299 | 14.031 / 13.500 |
| copy-lzp/period7-mz-off | extract | 2,097,152 | 234 | 10.408 / 7.392 | +29.0% | 1.408× | 270.57 | 8.675 / 5.678 | 11.578 / 11.516 |
| copy-lzp/period31-mz-off | compress | 2,097,152 | 268 / 268 | 11.182 / 7.158 | +36.0% | 1.562× | 279.39 | 9.336 / 5.326 | 14.031 / 13.500 |
| copy-lzp/period31-mz-off | extract | 2,097,152 | 268 | 10.516 / 6.577 | +37.5% | 1.599× | 304.11 | 8.619 / 4.576 | 11.578 / 11.516 |
| copy-lzp/long-mz-off | compress | 4,194,304 | 3,272 / 3,272 | 19.588 / 9.995 | +49.0% | 1.960× | 400.20 | 17.441 / 8.000 | 22.047 / 18.016 |
| copy-lzp/long-mz-off | extract | 4,194,304 | 3,272 | 16.943 / 7.963 | +53.0% | 2.128× | 502.30 | 15.135 / 5.964 | 13.578 / 14.031 |
| copy-lzp/wrap-mz-off | compress | 3,145,728 | 418 / 418 | 14.914 / 7.926 | +46.9% | 1.882× | 378.52 | 12.951 / 6.245 | 16.047 / 12.000 |
| copy-lzp/wrap-mz-off | extract | 3,145,728 | 418 | 13.709 / 6.698 | +51.1% | 2.047× | 447.88 | 11.773 / 4.705 | 8.547 / 9.000 |

## Legacy family extraction

Tables use filesystem extraction (`x`), including decode, CRC and output writes.
Each cell is **case count; unweighted geometric mean of per-archive throughput ratios**.
Tiny startup-dominated archives have the same weight as larger ones, so a family summary
is not a large-file prediction. Every member and adverse result remains below. Newer C's
UHA02 membership excludes its 12 path failures; no frozen-C UHA02/UHA03 claim is made.

### UHA02

| Family | Starting Rust: n; ratio | Newer C: n; ratio |
| --- | --- | --- |
| STORE | 8; 1.00× | 6; 0.91× |
| RLE | 8; 1.00× | 6; 0.92× |
| LZ78 | 8; 1.01× | 6; 0.94× |
| COMBINED1 | 8; 1.03× | 6; 0.90× |
| COMBINED2 | 8; 1.02× | 6; 0.90× |
| COMBINED3 | 8; 1.03× | 6; 0.90× |

### UHA03

| Family | Starting Rust: n; ratio | Newer C: n; ratio |
| --- | --- | --- |
| STORE | 4; 0.98× | 4; 0.90× |
| RLE | 3; 1.02× | 3; 0.90× |
| LZ78 | 5; 1.00× | 5; 0.95× |
| LZP | 10; 1.14× | 10; 1.08× |
| PPM | 10; 1.00× | 10; 2.94× |
| COMBINED1 | 7; 1.01× | 7; 1.12× |
| COMBINED2 | 23; 1.00× | 23; 1.08× |
| COMBINED3 | 6; 1.00× | 6; 1.05× |

### UHA04

| Family | Starting Rust: n; ratio | Newer C: n; ratio | Frozen C: n; ratio |
| --- | --- | --- | --- |
| STORE | 8; 1.01× | 8; 0.87× | 8; 0.94× |
| RLE | 5; 1.01× | 5; 0.89× | 5; 0.98× |
| LZ78 | 12; 1.01× | 12; 0.96× | 12; 1.02× |
| LZP | 15; 1.34× | 15; 1.22× | 15; 1.40× |
| PPM | 18; 1.13× | 18; 1.22× | 18; 1.22× |
| COMBINED1 | 9; 1.02× | 9; 0.99× | 9; 1.10× |
| COMBINED2 | 26; 1.02× | 26; 0.98× | 26; 1.06× |
| COMBINED3 | 10; 1.02× | 10; 1.03× | 10; 1.12× |

### Every original archive

All 219 originals remain represented. Legacy archive bytes are identical for both decoders; there is no legacy encoding comparison.

#### UHA02 versus Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R02EXE0.UHA | x | 1,754,079 | 1,754,350 | 6.711 / 6.645 | +1.0% | 1.010× | 251.73 | 5.176 / 5.178 | 5.898 / 5.938 |
| R02EXE1.UHA | x | 1,754,079 | 541,818 | 43.278 / 38.597 | +10.8% | 1.121× | 43.34 | 41.623 / 36.926 | 6.953 / 7.008 |
| R02EXE2.UHA | x | 1,754,079 | 540,683 | 43.078 / 38.333 | +11.0% | 1.124× | 43.64 | 41.478 / 36.700 | 6.961 / 7.000 |
| R02EXE3.UHA | x | 1,754,079 | 538,749 | 42.933 / 38.280 | +10.8% | 1.122× | 43.70 | 41.321 / 36.623 | 6.953 / 6.984 |
| R02EXE4.UHA | x | 1,754,079 | 1,689,375 | 8.385 / 8.404 | -0.2% | 0.998× | 199.06 | 6.845 / 6.870 | 5.836 / 5.875 |
| R02EXE5.UHA | x | 1,754,079 | 1,237,408 | 18.028 / 17.962 | +0.4% | 1.004× | 93.13 | 16.415 / 16.287 | 5.516 / 5.578 |
| R02IMAG0.UHA | x | 90,054 | 90,129 | 3.630 / 3.629 | +0.0% | 1.000× | 23.66 | 2.152 / 2.167 | 2.711 / 2.766 |
| R02IMAG1.UHA | x | 90,054 | 3,710 | 4.953 / 4.930 | +0.5% | 1.005× | 17.42 | 3.568 / 3.536 | 2.953 / 2.969 |
| R02IMAG2.UHA | x | 90,054 | 3,710 | 4.929 / 5.013 | -1.7% | 0.983× | 17.13 | 3.529 / 3.593 | 2.945 / 2.969 |
| R02IMAG3.UHA | x | 90,054 | 3,710 | 4.908 / 5.004 | -2.0% | 0.981× | 17.16 | 3.535 / 3.571 | 2.953 / 2.969 |
| R02IMAG4.UHA | x | 90,054 | 90,446 | 3.626 / 3.546 | +2.2% | 1.023× | 24.22 | 2.214 / 2.200 | 2.711 / 2.766 |
| R02IMAG5.UHA | x | 90,054 | 96,203 | 3.948 / 3.861 | +2.2% | 1.022× | 22.24 | 2.571 / 2.526 | 2.797 / 2.859 |
| R02MED0.UHA | x | 519,917 | 520,179 | 6.930 / 6.959 | -0.4% | 0.996× | 71.25 | 5.199 / 5.227 | 3.531 / 3.570 |
| R02MED1.UHA | x | 519,917 | 311,369 | 20.995 / 19.676 | +6.3% | 1.067× | 25.20 | 19.445 / 18.101 | 4.023 / 4.078 |
| R02MED2.UHA | x | 519,917 | 311,357 | 21.099 / 19.877 | +5.8% | 1.061× | 24.94 | 19.436 / 18.267 | 4.031 / 4.078 |
| R02MED3.UHA | x | 519,917 | 311,365 | 20.905 / 19.815 | +5.2% | 1.055× | 25.02 | 19.527 / 18.245 | 4.047 / 4.070 |
| R02MED4.UHA | x | 519,917 | 521,011 | 6.115 / 6.154 | -0.6% | 0.994× | 80.57 | 4.663 / 4.693 | 3.531 / 3.562 |
| R02MED5.UHA | x | 519,917 | 531,669 | 8.933 / 8.581 | +3.9% | 1.041× | 57.78 | 7.352 / 7.129 | 3.656 / 3.719 |
| R02ONE0.UHA | x | 1 | 73 | 3.495 / 3.479 | +0.5% | 1.005× | 0.00 | 2.040 / 2.034 | 2.609 / 2.672 |
| R02ONE1.UHA | x | 1 | 77 | 3.482 / 3.468 | +0.4% | 1.004× | 0.00 | 2.121 / 2.087 | 2.695 / 2.734 |
| R02ONE2.UHA | x | 1 | 77 | 3.565 / 3.497 | +1.9% | 1.020× | 0.00 | 2.118 / 2.082 | 2.703 / 2.734 |
| R02ONE3.UHA | x | 1 | 77 | 3.583 / 3.563 | +0.6% | 1.006× | 0.00 | 2.107 / 2.138 | 2.703 / 2.734 |
| R02ONE4.UHA | x | 1 | 73 | 3.548 / 3.520 | +0.8% | 1.008× | 0.00 | 2.103 / 2.118 | 2.617 / 2.672 |
| R02ONE5.UHA | x | 1 | 73 | 3.545 / 3.496 | +1.4% | 1.014× | 0.00 | 2.024 / 2.050 | 2.641 / 2.688 |
| R02RAND0.UHA | x | 50,000 | 50,076 | 3.650 / 3.537 | +3.1% | 1.032× | 13.48 | 2.164 / 2.129 | 2.680 / 2.734 |
| R02RAND1.UHA | x | 50,000 | 50,100 | 4.697 / 4.709 | -0.3% | 0.997× | 10.13 | 3.244 / 3.235 | 2.891 / 2.922 |
| R02RAND2.UHA | x | 50,000 | 50,104 | 4.557 / 4.666 | -2.4% | 0.977× | 10.22 | 3.177 / 3.240 | 2.891 / 2.922 |
| R02RAND3.UHA | x | 50,000 | 50,104 | 4.742 / 4.807 | -1.4% | 0.987× | 9.92 | 3.236 / 3.299 | 2.891 / 2.922 |
| R02RAND4.UHA | x | 50,000 | 50,459 | 3.673 / 3.601 | +2.0% | 1.020× | 13.24 | 2.187 / 2.153 | 2.688 / 2.734 |
| R02RAND5.UHA | x | 50,000 | 53,371 | 3.888 / 3.852 | +0.9% | 1.010× | 12.38 | 2.448 / 2.414 | 2.734 / 2.797 |
| R02SOUN0.UHA | x | 160,044 | 160,119 | 3.619 / 3.603 | +0.4% | 1.004× | 42.37 | 2.163 / 2.169 | 2.805 / 2.859 |
| R02SOUN1.UHA | x | 160,044 | 100,743 | 8.657 / 8.262 | +4.6% | 1.048× | 18.47 | 7.161 / 6.701 | 3.219 / 3.250 |
| R02SOUN2.UHA | x | 160,044 | 100,743 | 8.624 / 8.198 | +4.9% | 1.052× | 18.62 | 7.148 / 6.704 | 3.211 / 3.250 |
| R02SOUN3.UHA | x | 160,044 | 100,743 | 8.574 / 8.052 | +6.1% | 1.065× | 18.96 | 7.164 / 6.651 | 3.211 / 3.250 |
| R02SOUN4.UHA | x | 160,044 | 160,922 | 3.783 / 3.783 | -0.0% | 1.000× | 40.34 | 2.264 / 2.226 | 2.797 / 2.859 |
| R02SOUN5.UHA | x | 160,044 | 170,165 | 4.556 / 4.498 | +1.3% | 1.013× | 33.93 | 3.092 / 3.044 | 2.953 / 3.000 |
| R02TEXT0.UHA | x | 246,461 | 246,535 | 3.780 / 3.781 | -0.0% | 1.000× | 62.16 | 2.257 / 2.274 | 3.000 / 3.047 |
| R02TEXT1.UHA | x | 246,461 | 40,760 | 7.454 / 7.461 | -0.1% | 0.999× | 31.50 | 5.937 / 5.922 | 3.250 / 3.281 |
| R02TEXT2.UHA | x | 246,461 | 35,688 | 6.570 / 6.552 | +0.3% | 1.003× | 35.88 | 4.963 / 4.912 | 3.234 / 3.281 |
| R02TEXT3.UHA | x | 246,461 | 31,207 | 6.391 / 6.281 | +1.7% | 1.017× | 37.42 | 4.779 / 4.712 | 3.219 / 3.266 |
| R02TEXT4.UHA | x | 246,461 | 246,535 | 3.881 / 3.875 | +0.2% | 1.002× | 60.65 | 2.300 / 2.304 | 2.992 / 3.047 |
| R02TEXT5.UHA | x | 246,461 | 38,007 | 4.599 / 4.623 | -0.5% | 0.995× | 50.84 | 3.049 / 3.105 | 2.914 / 2.969 |
| R02ZERO0.UHA | x | 100,000 | 100,075 | 3.709 / 3.808 | -2.7% | 0.974× | 25.04 | 2.174 / 2.192 | 2.719 / 2.781 |
| R02ZERO1.UHA | x | 100,000 | 85 | 3.685 / 3.765 | -2.2% | 0.979× | 25.33 | 2.171 / 2.172 | 2.922 / 2.969 |
| R02ZERO2.UHA | x | 100,000 | 85 | 3.628 / 3.679 | -1.4% | 0.986× | 25.92 | 2.147 / 2.185 | 2.938 / 2.969 |
| R02ZERO3.UHA | x | 100,000 | 85 | 3.761 / 3.727 | +0.9% | 1.009× | 25.59 | 2.165 / 2.168 | 2.922 / 2.969 |
| R02ZERO4.UHA | x | 100,000 | 85 | 3.693 / 3.734 | -1.1% | 0.989× | 25.54 | 2.157 / 2.179 | 2.609 / 2.672 |
| R02ZERO5.UHA | x | 100,000 | 87 | 3.711 / 3.734 | -0.6% | 0.994× | 25.54 | 2.189 / 2.168 | 2.727 / 2.781 |

#### UHA02 versus Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R02IMAG0.UHA | x | 90,054 | 90,129 | 3.166 / 3.490 | -10.2% | 0.907× | 24.61 | 1.773 / 2.126 | 2.375 / 2.766 |
| R02IMAG1.UHA | x | 90,054 | 3,710 | 4.515 / 4.999 | -10.7% | 0.903× | 17.18 | 3.077 / 3.578 | 2.672 / 2.969 |
| R02IMAG2.UHA | x | 90,054 | 3,710 | 4.539 / 4.975 | -9.6% | 0.912× | 17.26 | 3.118 / 3.606 | 2.672 / 2.969 |
| R02IMAG3.UHA | x | 90,054 | 3,710 | 4.442 / 4.955 | -11.6% | 0.896× | 17.33 | 3.069 / 3.502 | 2.656 / 2.969 |
| R02IMAG4.UHA | x | 90,054 | 90,446 | 3.293 / 3.655 | -11.0% | 0.901× | 23.50 | 1.870 / 2.183 | 2.375 / 2.766 |
| R02IMAG5.UHA | x | 90,054 | 96,203 | 4.405 / 4.690 | -6.5% | 0.939× | 18.31 | 2.811 / 2.985 | 2.547 / 2.859 |
| R02ONE0.UHA | x | 1 | 73 | 3.250 / 3.592 | -10.5% | 0.905× | 0.00 | 1.784 / 2.158 | 2.266 / 2.672 |
| R02ONE1.UHA | x | 1 | 77 | 3.192 / 3.518 | -10.2% | 0.907× | 0.00 | 1.778 / 2.120 | 2.375 / 2.734 |
| R02ONE2.UHA | x | 1 | 77 | 3.176 / 3.513 | -10.6% | 0.904× | 0.00 | 1.750 / 2.082 | 2.375 / 2.734 |
| R02ONE3.UHA | x | 1 | 77 | 3.162 / 3.467 | -9.6% | 0.912× | 0.00 | 1.726 / 2.115 | 2.375 / 2.734 |
| R02ONE4.UHA | x | 1 | 73 | 3.148 / 3.494 | -11.0% | 0.901× | 0.00 | 1.762 / 2.084 | 2.266 / 2.672 |
| R02ONE5.UHA | x | 1 | 73 | 3.226 / 3.583 | -11.1% | 0.900× | 0.00 | 1.775 / 2.100 | 2.266 / 2.688 |
| R02RAND0.UHA | x | 50,000 | 50,076 | 3.269 / 3.582 | -9.6% | 0.913× | 13.31 | 1.797 / 2.123 | 2.328 / 2.734 |
| R02RAND1.UHA | x | 50,000 | 50,100 | 4.308 / 4.713 | -9.4% | 0.914× | 10.12 | 2.828 / 3.264 | 2.594 / 2.922 |
| R02RAND2.UHA | x | 50,000 | 50,104 | 4.236 / 4.695 | -10.8% | 0.902× | 10.16 | 2.785 / 3.223 | 2.594 / 2.922 |
| R02RAND3.UHA | x | 50,000 | 50,104 | 4.266 / 4.729 | -10.9% | 0.902× | 10.08 | 2.818 / 3.249 | 2.594 / 2.922 |
| R02RAND4.UHA | x | 50,000 | 50,459 | 3.275 / 3.613 | -10.3% | 0.907× | 13.20 | 1.840 / 2.132 | 2.328 / 2.734 |
| R02RAND5.UHA | x | 50,000 | 53,371 | 3.704 / 3.935 | -6.2% | 0.941× | 12.12 | 2.215 / 2.456 | 2.484 / 2.797 |
| R02SOUN0.UHA | x | 160,044 | 160,119 | 3.386 / 3.735 | -10.3% | 0.907× | 40.87 | 1.909 / 2.249 | 2.484 / 2.859 |
| R02SOUN1.UHA | x | 160,044 | 100,743 | 7.453 / 8.327 | -11.7% | 0.895× | 18.33 | 5.905 / 6.773 | 2.891 / 3.250 |
| R02SOUN2.UHA | x | 160,044 | 100,743 | 7.471 / 8.259 | -10.5% | 0.905× | 18.48 | 5.881 / 6.718 | 2.891 / 3.250 |
| R02SOUN3.UHA | x | 160,044 | 100,743 | 7.539 / 8.177 | -8.5% | 0.922× | 18.67 | 5.940 / 6.732 | 2.891 / 3.250 |
| R02SOUN4.UHA | x | 160,044 | 160,922 | 3.471 / 3.754 | -8.2% | 0.924× | 40.65 | 1.981 / 2.220 | 2.484 / 2.859 |
| R02SOUN5.UHA | x | 160,044 | 170,165 | 4.659 / 4.435 | +4.8% | 1.051× | 34.42 | 3.089 / 2.994 | 2.688 / 3.000 |
| R02TEXT0.UHA | x | 246,461 | 246,535 | 3.487 / 3.663 | -5.0% | 0.952× | 64.17 | 1.924 / 2.179 | 2.672 / 3.047 |
| R02TEXT1.UHA | x | 246,461 | 40,760 | 6.440 / 7.435 | -15.5% | 0.866× | 31.61 | 4.852 / 5.859 | 3.016 / 3.281 |
| R02TEXT2.UHA | x | 246,461 | 35,688 | 5.684 / 6.445 | -13.4% | 0.882× | 36.47 | 4.083 / 4.941 | 3.016 / 3.281 |
| R02TEXT3.UHA | x | 246,461 | 31,207 | 5.486 / 6.290 | -14.6% | 0.872× | 37.37 | 3.931 / 4.713 | 3.000 / 3.266 |
| R02TEXT4.UHA | x | 246,461 | 246,535 | 3.601 / 3.822 | -6.1% | 0.942× | 61.50 | 2.044 / 2.266 | 2.672 / 3.047 |
| R02TEXT5.UHA | x | 246,461 | 38,007 | 4.308 / 4.661 | -8.2% | 0.924× | 50.43 | 2.777 / 3.115 | 2.641 / 2.969 |
| R02ZERO0.UHA | x | 100,000 | 100,075 | 3.317 / 3.689 | -11.2% | 0.899× | 25.85 | 1.852 / 2.183 | 2.406 / 2.781 |
| R02ZERO1.UHA | x | 100,000 | 85 | 3.389 / 3.734 | -10.2% | 0.908× | 25.54 | 1.856 / 2.163 | 2.484 / 2.969 |
| R02ZERO2.UHA | x | 100,000 | 85 | 3.397 / 3.720 | -9.5% | 0.913× | 25.64 | 1.839 / 2.175 | 2.484 / 2.969 |
| R02ZERO3.UHA | x | 100,000 | 85 | 3.363 / 3.669 | -9.1% | 0.917× | 25.99 | 1.839 / 2.163 | 2.484 / 2.969 |
| R02ZERO4.UHA | x | 100,000 | 85 | 3.394 / 3.640 | -7.3% | 0.932× | 26.20 | 1.803 / 2.135 | 2.297 / 2.672 |
| R02ZERO5.UHA | x | 100,000 | 87 | 3.363 / 3.764 | -11.9% | 0.893× | 25.33 | 1.772 / 2.132 | 2.422 / 2.781 |

#### UHA03 versus Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz_mm_b24_wav.uha | x | 30,044 | 27,205 | 5.146 / 5.172 | -0.5% | 0.995× | 5.54 | 3.552 / 3.555 | 6.062 / 6.109 |
| alz_mm_c32_bmp.uha | x | 108,054 | 14,624 | 5.889 / 5.883 | +0.1% | 1.001× | 17.51 | 4.357 / 4.344 | 6.000 / 6.047 |
| alz_mm_c3_wav.uha | x | 60,044 | 60,153 | 5.432 / 5.475 | -0.8% | 0.992× | 10.46 | 3.833 / 3.866 | 6.047 / 6.094 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,050 | 5.605 / 5.621 | -0.3% | 0.997× | 13.04 | 3.999 / 4.042 | 6.000 / 6.047 |
| alz_mm_g8_bmp.uha | x | 61,078 | 30,809 | 5.761 / 5.772 | -0.2% | 0.998× | 10.09 | 4.136 / 4.203 | 6.016 / 6.062 |
| alz_mm_m16_wav.uha | x | 60,044 | 47,865 | 6.055 / 6.141 | -1.4% | 0.986× | 9.33 | 4.486 / 4.515 | 6.031 / 6.078 |
| alz_mm_m16b_wav.uha | x | 60,044 | 42,518 | 5.967 / 5.842 | +2.1% | 1.021× | 9.80 | 4.348 / 4.312 | 6.031 / 6.078 |
| alz_mm_m8_wav.uha | x | 40,044 | 16,641 | 5.053 / 5.122 | -1.4% | 0.986× | 7.46 | 3.522 / 3.543 | 6.000 / 6.062 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 14,080 | 5.828 / 5.667 | +2.8% | 1.028× | 14.77 | 4.100 / 4.061 | 6.000 / 6.047 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 303 | 4.295 / 4.201 | +2.2% | 1.022× | 4.79 | 2.712 / 2.620 | 6.031 / 6.078 |
| alz_mm_s8_wav.uha | x | 60,044 | 32,684 | 5.727 / 5.708 | +0.3% | 1.003× | 10.03 | 4.186 / 4.170 | 6.016 / 6.062 |
| alz_mm_small_wav.uha | x | 844 | 891 | 4.318 / 4.214 | +2.4% | 1.025× | 0.19 | 2.598 / 2.663 | 6.000 / 6.047 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,704 | 5.259 / 5.232 | +0.5% | 1.005× | 7.30 | 3.713 / 3.648 | 6.016 / 6.062 |
| alz_mm_sound_wav.uha | x | 160,044 | 100,753 | 8.808 / 8.822 | -0.2% | 0.998× | 17.30 | 7.259 / 7.149 | 6.094 / 6.141 |
| alz_mm_st8_wav.uha | x | 60,044 | 26,763 | 5.587 / 5.737 | -2.7% | 0.974× | 9.98 | 4.101 / 4.139 | 6.016 / 6.062 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.306 / 7.974 | +4.0% | 1.042× | 122.76 | 6.703 / 6.335 | 6.016 / 6.062 |
| filt_fax_mx.uha | x | 1,026,431 | 59,373 | 40.768 / 40.282 | +1.2% | 1.012× | 24.30 | 38.747 / 38.337 | 23.023 / 23.062 |
| filt_fax_mz.uha | x | 1,026,431 | 67,017 | 13.038 / 11.893 | +8.8% | 1.096× | 82.31 | 11.386 / 10.082 | 7.516 / 7.547 |
| lzp_md1.uha | x | 246,461 | 34,358 | 9.231 / 9.226 | +0.0% | 1.000× | 25.48 | 7.603 / 7.562 | 5.969 / 6.016 |
| lzp_small.uha | x | 279,651 | 44,357 | 17.043 / 15.410 | +9.6% | 1.106× | 17.31 | 15.369 / 13.694 | 6.391 / 6.414 |
| lzp_small_md1.uha | x | 279,651 | 52,428 | 18.827 / 17.145 | +8.9% | 1.098× | 15.56 | 17.221 / 15.418 | 6.125 / 6.156 |
| md1_m1.uha | x | 246,461 | 36,338 | 8.490 / 8.464 | +0.3% | 1.003× | 27.77 | 6.892 / 6.875 | 6.031 / 6.078 |
| ppm_kennedy.uha | x | 1,029,744 | 22,296 | 78.076 / 77.722 | +0.5% | 1.005× | 12.64 | 76.095 / 75.701 | 22.969 / 23.016 |
| ppm_md1.uha | x | 546,559 | 139,547 | 104.870 / 105.466 | -0.6% | 0.994× | 4.94 | 102.791 / 103.225 | 21.641 / 21.688 |
| pw_m2.uha | x | 246,462 | 36,191 | 8.661 / 8.627 | +0.4% | 1.004× | 27.24 | 7.143 / 7.111 | 6.016 / 6.078 |
| pwph_m2.uha | x | 246,462 | 36,191 | 8.565 / 8.611 | -0.5% | 0.995× | 27.30 | 7.079 / 7.079 | 6.031 / 6.078 |
| pwph_mx.uha | x | 406,505 | 86,467 | 64.497 / 64.338 | +0.2% | 1.002× | 6.03 | 62.584 / 62.228 | 21.945 / 21.984 |
| single_image_m0.uha | x | 90,054 | 90,129 | 3.928 / 4.011 | -2.1% | 0.979× | 21.41 | 2.409 / 2.431 | 6.000 / 6.031 |
| single_image_m1.uha | x | 90,054 | 3,869 | 5.199 / 5.234 | -0.7% | 0.993× | 16.41 | 3.709 / 3.728 | 6.000 / 6.047 |
| single_image_m2.uha | x | 90,054 | 3,869 | 5.281 / 5.207 | +1.4% | 1.014× | 16.49 | 3.731 / 3.667 | 6.016 / 6.047 |
| single_image_m3.uha | x | 90,054 | 3,869 | 5.258 / 5.322 | -1.2% | 0.988× | 16.14 | 3.686 / 3.728 | 6.016 / 6.047 |
| single_image_mx.uha | x | 90,054 | 3,473 | 25.296 / 25.358 | -0.2% | 0.998× | 3.39 | 23.518 / 23.454 | 21.180 / 21.219 |
| single_image_mz.uha | x | 90,054 | 860 | 4.385 / 4.190 | +4.4% | 1.047× | 20.50 | 2.737 / 2.561 | 5.930 / 5.969 |
| single_one_m0.uha | x | 1 | 73 | 3.850 / 4.061 | -5.5% | 0.948× | 0.00 | 2.296 / 2.371 | 5.875 / 5.922 |
| single_one_m1.uha | x | 1 | 80 | 3.941 / 3.855 | +2.2% | 1.022× | 0.00 | 2.340 / 2.312 | 5.984 / 6.031 |
| single_one_m2.uha | x | 1 | 80 | 3.859 / 3.823 | +0.9% | 1.009× | 0.00 | 2.309 / 2.295 | 5.984 / 6.031 |
| single_one_m3.uha | x | 1 | 80 | 3.816 / 3.863 | -1.2% | 0.988× | 0.00 | 2.323 / 2.300 | 5.984 / 6.031 |
| single_one_mr.uha | x | 1 | 73 | 3.903 / 3.750 | +3.9% | 1.041× | 0.00 | 2.306 / 2.272 | 5.891 / 5.922 |
| single_one_mw.uha | x | 1 | 73 | 3.781 / 3.946 | -4.4% | 0.958× | 0.00 | 2.304 / 2.327 | 5.922 / 5.969 |
| single_one_mx.uha | x | 1 | 78 | 4.879 / 4.954 | -1.5% | 0.985× | 0.00 | 3.326 / 3.288 | 20.891 / 20.953 |
| single_one_mz.uha | x | 1 | 78 | 3.898 / 3.907 | -0.2% | 0.998× | 0.00 | 2.320 / 2.361 | 5.906 / 5.953 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.962 / 3.912 | +1.3% | 1.013× | 12.19 | 2.415 / 2.381 | 5.938 / 5.984 |
| single_random_m1.uha | x | 50,000 | 50,102 | 5.031 / 5.077 | -0.9% | 0.991× | 9.39 | 3.449 / 3.443 | 6.047 / 6.094 |
| single_random_m2.uha | x | 50,000 | 50,102 | 5.091 / 5.066 | +0.5% | 1.005× | 9.41 | 3.508 / 3.477 | 6.047 / 6.094 |
| single_random_m3.uha | x | 50,000 | 50,108 | 5.062 / 4.987 | +1.5% | 1.015× | 9.56 | 3.473 / 3.441 | 6.047 / 6.094 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.816 / 3.764 | +1.4% | 1.014× | 12.67 | 2.281 / 2.357 | 5.938 / 5.984 |
| single_random_mw.uha | x | 50,000 | 53,371 | 4.231 / 4.263 | -0.8% | 0.992× | 11.18 | 2.689 / 2.714 | 5.953 / 6.016 |
| single_random_mx.uha | x | 50,000 | 50,086 | 27.701 / 27.779 | -0.3% | 0.997× | 1.72 | 25.294 / 25.527 | 21.125 / 21.172 |
| single_random_mz.uha | x | 50,000 | 52,572 | 18.683 / 7.491 | +59.9% | 2.494× | 6.37 | 17.015 / 5.761 | 6.000 / 6.031 |
| single_sound_m1.uha | x | 160,044 | 100,742 | 8.931 / 8.584 | +3.9% | 1.040× | 17.78 | 7.130 / 6.954 | 6.094 / 6.141 |
| single_sound_m2.uha | x | 160,044 | 100,742 | 8.970 / 8.988 | -0.2% | 0.998× | 16.98 | 7.205 / 7.165 | 6.094 / 6.141 |
| single_sound_m3.uha | x | 160,044 | 100,742 | 8.763 / 8.650 | +1.3% | 1.013× | 17.64 | 7.099 / 7.050 | 6.094 / 6.141 |
| single_sound_mx.uha | x | 160,044 | 66,369 | 47.142 / 46.774 | +0.8% | 1.008× | 3.26 | 45.179 / 44.767 | 21.445 / 21.484 |
| single_sound_mz.uha | x | 160,044 | 96,207 | 12.279 / 11.886 | +3.2% | 1.033× | 12.84 | 10.656 / 10.254 | 6.031 / 6.062 |
| single_text_m1.uha | x | 246,461 | 36,427 | 8.402 / 8.387 | +0.2% | 1.002× | 28.03 | 6.821 / 6.891 | 6.031 / 6.078 |
| single_text_m2.uha | x | 246,461 | 36,168 | 8.571 / 8.476 | +1.1% | 1.011× | 27.73 | 6.936 / 6.885 | 6.031 / 6.078 |
| single_text_m3.uha | x | 246,461 | 31,235 | 6.721 / 6.670 | +0.8% | 1.008× | 35.24 | 5.052 / 4.988 | 6.016 / 6.062 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.943 / 4.866 | +1.6% | 1.016× | 48.30 | 3.323 / 3.362 | 5.961 / 6.016 |
| single_text_mx.uha | x | 246,461 | 20,174 | 21.515 / 21.529 | -0.1% | 0.999× | 10.92 | 19.724 / 19.736 | 21.484 / 21.516 |
| single_text_mz.uha | x | 246,461 | 26,726 | 7.643 / 7.578 | +0.9% | 1.009× | 31.02 | 6.004 / 5.913 | 5.969 / 6.000 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.973 / 4.077 | -2.6% | 0.975× | 23.39 | 2.473 / 2.482 | 5.984 / 6.031 |
| single_zeros_m1.uha | x | 100,000 | 90 | 4.043 / 4.023 | +0.5% | 1.005× | 23.71 | 2.426 / 2.469 | 5.984 / 6.031 |
| single_zeros_m2.uha | x | 100,000 | 90 | 3.958 / 3.854 | +2.6% | 1.027× | 24.75 | 2.444 / 2.397 | 5.984 / 6.031 |
| single_zeros_m3.uha | x | 100,000 | 90 | 3.932 / 3.920 | +0.3% | 1.003× | 24.33 | 2.374 / 2.320 | 5.984 / 6.031 |
| single_zeros_mr.uha | x | 100,000 | 86 | 3.973 / 3.964 | +0.2% | 1.002× | 24.06 | 2.425 / 2.369 | 5.891 / 5.922 |
| single_zeros_mw.uha | x | 100,000 | 88 | 4.152 / 4.165 | -0.3% | 0.997× | 22.90 | 2.512 / 2.462 | 5.898 / 5.953 |
| single_zeros_mx.uha | x | 100,000 | 102 | 5.767 / 5.802 | -0.6% | 0.994× | 16.44 | 4.040 / 4.061 | 21.156 / 21.203 |
| single_zeros_mz.uha | x | 100,000 | 117 | 4.917 / 4.802 | +2.3% | 1.024× | 19.86 | 2.881 / 2.904 | 5.914 / 5.969 |

#### UHA03 versus Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz_mm_b24_wav.uha | x | 30,044 | 27,205 | 4.887 / 5.095 | -4.2% | 0.959× | 5.62 | 3.379 / 3.551 | 5.312 / 6.109 |
| alz_mm_c32_bmp.uha | x | 108,054 | 14,624 | 7.205 / 5.921 | +17.8% | 1.217× | 17.41 | 5.592 / 4.378 | 5.266 / 6.047 |
| alz_mm_c3_wav.uha | x | 60,044 | 60,153 | 5.393 / 5.736 | -6.4% | 0.940× | 9.98 | 3.755 / 3.926 | 5.312 / 6.094 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,050 | 6.880 / 5.983 | +13.0% | 1.150× | 12.25 | 5.065 / 4.228 | 5.266 / 6.047 |
| alz_mm_g8_bmp.uha | x | 61,078 | 30,809 | 6.228 / 5.574 | +10.5% | 1.117× | 10.45 | 4.620 / 4.102 | 5.281 / 6.062 |
| alz_mm_m16_wav.uha | x | 60,044 | 47,865 | 6.260 / 6.105 | +2.5% | 1.025× | 9.38 | 4.620 / 4.491 | 5.297 / 6.078 |
| alz_mm_m16b_wav.uha | x | 60,044 | 42,518 | 6.153 / 6.030 | +2.0% | 1.021× | 9.50 | 4.551 / 4.433 | 5.297 / 6.078 |
| alz_mm_m8_wav.uha | x | 40,044 | 16,641 | 5.343 / 5.119 | +4.2% | 1.044× | 7.46 | 3.695 / 3.569 | 5.281 / 6.062 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 14,080 | 6.977 / 5.791 | +17.0% | 1.205× | 14.45 | 5.290 / 4.219 | 5.266 / 6.047 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 303 | 3.911 / 4.319 | -10.4% | 0.906× | 4.65 | 2.296 / 2.721 | 5.266 / 6.078 |
| alz_mm_s8_wav.uha | x | 60,044 | 32,684 | 5.951 / 5.779 | +2.9% | 1.030× | 9.91 | 4.433 / 4.152 | 5.281 / 6.062 |
| alz_mm_small_wav.uha | x | 844 | 891 | 3.802 / 4.111 | -8.1% | 0.925× | 0.20 | 2.229 / 2.566 | 5.234 / 6.047 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,704 | 5.353 / 5.195 | +3.0% | 1.030× | 7.35 | 3.788 / 3.623 | 5.281 / 6.062 |
| alz_mm_sound_wav.uha | x | 160,044 | 100,753 | 9.914 / 8.820 | +11.0% | 1.124× | 17.31 | 8.257 / 7.184 | 5.359 / 6.141 |
| alz_mm_st8_wav.uha | x | 60,044 | 26,763 | 6.018 / 5.738 | +4.7% | 1.049× | 9.98 | 4.445 / 4.160 | 5.281 / 6.062 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.459 / 8.224 | +2.8% | 1.029× | 119.03 | 6.811 / 6.564 | 5.234 / 6.062 |
| filt_fax_mx.uha | x | 1,026,431 | 59,373 | 171.278 / 40.503 | +76.4% | 4.229× | 24.17 | 169.351 / 38.502 | 24.906 / 23.062 |
| filt_fax_mz.uha | x | 1,026,431 | 67,017 | 13.127 / 11.902 | +9.3% | 1.103× | 82.24 | 11.426 / 10.131 | 7.281 / 7.547 |
| lzp_md1.uha | x | 246,461 | 34,358 | 8.876 / 9.043 | -1.9% | 0.982× | 25.99 | 7.250 / 7.528 | 5.656 / 6.016 |
| lzp_small.uha | x | 279,651 | 44,357 | 12.999 / 15.503 | -19.3% | 0.838× | 17.20 | 11.428 / 13.845 | 6.016 / 6.422 |
| lzp_small_md1.uha | x | 279,651 | 52,428 | 14.818 / 16.873 | -13.9% | 0.878× | 15.81 | 13.177 / 15.292 | 5.672 / 6.156 |
| md1_m1.uha | x | 246,461 | 36,338 | 12.011 / 8.361 | +30.4% | 1.437× | 28.11 | 10.437 / 6.838 | 5.297 / 6.078 |
| ppm_kennedy.uha | x | 1,029,744 | 22,296 | 358.409 / 78.167 | +78.2% | 4.585× | 12.56 | 355.724 / 76.204 | 24.750 / 23.016 |
| ppm_md1.uha | x | 546,559 | 139,547 | 405.380 / 104.740 | +74.2% | 3.870× | 4.98 | 403.082 / 102.283 | 24.031 / 21.688 |
| pw_m2.uha | x | 246,462 | 36,191 | 12.176 / 8.721 | +28.4% | 1.396× | 26.95 | 10.701 / 7.125 | 5.297 / 6.078 |
| pwph_m2.uha | x | 246,462 | 36,191 | 12.334 / 8.749 | +29.1% | 1.410× | 26.86 | 10.710 / 7.111 | 5.297 / 6.078 |
| pwph_mx.uha | x | 406,505 | 86,467 | 237.953 / 64.932 | +72.7% | 3.665× | 5.97 | 235.765 / 62.610 | 24.422 / 21.984 |
| single_image_m0.uha | x | 90,054 | 90,129 | 3.649 / 3.996 | -9.5% | 0.913× | 21.49 | 2.045 / 2.417 | 5.203 / 6.031 |
| single_image_m1.uha | x | 90,054 | 3,869 | 6.005 / 5.271 | +12.2% | 1.139× | 16.29 | 4.491 / 3.701 | 5.258 / 6.047 |
| single_image_m2.uha | x | 90,054 | 3,869 | 6.150 / 5.235 | +14.9% | 1.175× | 16.41 | 4.532 / 3.673 | 5.250 / 6.047 |
| single_image_m3.uha | x | 90,054 | 3,869 | 6.055 / 5.325 | +12.0% | 1.137× | 16.13 | 4.469 / 3.684 | 5.258 / 6.047 |
| single_image_mx.uha | x | 90,054 | 3,473 | 104.358 / 25.526 | +75.5% | 4.088× | 3.36 | 102.412 / 23.495 | 23.828 / 21.219 |
| single_image_mz.uha | x | 90,054 | 860 | 3.853 / 4.223 | -9.6% | 0.912× | 20.33 | 2.315 / 2.635 | 5.578 / 5.969 |
| single_one_m0.uha | x | 1 | 73 | 3.461 / 3.976 | -14.9% | 0.871× | 0.00 | 1.924 / 2.369 | 5.109 / 5.922 |
| single_one_m1.uha | x | 1 | 80 | 3.587 / 3.950 | -10.1% | 0.908× | 0.00 | 2.091 / 2.401 | 5.234 / 6.031 |
| single_one_m2.uha | x | 1 | 80 | 3.591 / 3.861 | -7.5% | 0.930× | 0.00 | 1.992 / 2.326 | 5.234 / 6.031 |
| single_one_m3.uha | x | 1 | 80 | 3.584 / 3.783 | -5.5% | 0.948× | 0.00 | 2.024 / 2.338 | 5.234 / 6.031 |
| single_one_mr.uha | x | 1 | 73 | 3.506 / 3.888 | -10.9% | 0.902× | 0.00 | 1.961 / 2.339 | 5.109 / 5.922 |
| single_one_mw.uha | x | 1 | 73 | 3.633 / 3.893 | -7.2% | 0.933× | 0.00 | 2.001 / 2.331 | 5.109 / 5.969 |
| single_one_mx.uha | x | 1 | 78 | 5.159 / 5.131 | +0.5% | 1.005× | 0.00 | 3.344 / 3.394 | 23.641 / 20.953 |
| single_one_mz.uha | x | 1 | 78 | 3.574 / 3.875 | -8.4% | 0.922× | 0.00 | 1.996 / 2.375 | 5.469 / 5.953 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.556 / 3.899 | -9.7% | 0.912× | 12.23 | 2.003 / 2.385 | 5.172 / 5.984 |
| single_random_m1.uha | x | 50,000 | 50,102 | 5.235 / 5.530 | -5.6% | 0.947× | 8.62 | 3.517 / 3.759 | 5.312 / 6.094 |
| single_random_m2.uha | x | 50,000 | 50,102 | 4.816 / 5.177 | -7.5% | 0.930× | 9.21 | 3.272 / 3.488 | 5.312 / 6.094 |
| single_random_m3.uha | x | 50,000 | 50,108 | 4.886 / 5.082 | -4.0% | 0.962× | 9.38 | 3.333 / 3.469 | 5.312 / 6.094 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.563 / 4.064 | -14.1% | 0.877× | 11.73 | 2.026 / 2.448 | 5.172 / 5.984 |
| single_random_mw.uha | x | 50,000 | 53,371 | 3.963 / 4.279 | -8.0% | 0.926× | 11.14 | 2.353 / 2.719 | 5.188 / 6.016 |
| single_random_mx.uha | x | 50,000 | 50,086 | 70.442 / 26.253 | +62.7% | 2.683× | 1.82 | 68.207 / 24.231 | 23.875 / 21.172 |
| single_random_mz.uha | x | 50,000 | 52,572 | 26.998 / 7.764 | +71.2% | 3.477× | 6.14 | 25.231 / 5.977 | 5.672 / 6.031 |
| single_sound_m1.uha | x | 160,044 | 100,742 | 10.398 / 9.298 | +10.6% | 1.118× | 16.41 | 8.806 / 7.521 | 5.359 / 6.141 |
| single_sound_m2.uha | x | 160,044 | 100,742 | 10.826 / 9.459 | +12.6% | 1.145× | 16.14 | 8.879 / 7.569 | 5.359 / 6.141 |
| single_sound_m3.uha | x | 160,044 | 100,742 | 10.024 / 8.483 | +15.4% | 1.182× | 17.99 | 8.386 / 6.944 | 5.359 / 6.141 |
| single_sound_mx.uha | x | 160,044 | 66,369 | 167.376 / 46.944 | +72.0% | 3.565× | 3.25 | 165.166 / 44.950 | 24.141 / 21.484 |
| single_sound_mz.uha | x | 160,044 | 96,207 | 12.841 / 11.992 | +6.6% | 1.071× | 12.73 | 11.184 / 10.277 | 5.625 / 6.062 |
| single_text_m1.uha | x | 246,461 | 36,427 | 11.909 / 8.307 | +30.3% | 1.434× | 28.30 | 10.307 / 6.806 | 5.297 / 6.078 |
| single_text_m2.uha | x | 246,461 | 36,168 | 12.185 / 8.530 | +30.0% | 1.428× | 27.55 | 10.607 / 6.938 | 5.297 / 6.078 |
| single_text_m3.uha | x | 246,461 | 31,235 | 6.921 / 6.521 | +5.8% | 1.061× | 36.05 | 5.246 / 5.003 | 5.281 / 6.062 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.727 / 4.968 | -5.1% | 0.951× | 47.31 | 3.025 / 3.348 | 5.172 / 6.016 |
| single_text_mx.uha | x | 246,461 | 20,174 | 70.063 / 21.636 | +69.1% | 3.238× | 10.86 | 68.165 / 19.740 | 24.000 / 21.516 |
| single_text_mz.uha | x | 246,461 | 26,726 | 7.047 / 7.494 | -6.3% | 0.940× | 31.36 | 5.437 / 5.867 | 5.703 / 6.000 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.441 / 3.858 | -12.1% | 0.892× | 24.72 | 2.025 / 2.375 | 5.219 / 6.031 |
| single_zeros_m1.uha | x | 100,000 | 90 | 4.013 / 4.034 | -0.5% | 0.995× | 23.64 | 2.490 / 2.411 | 5.250 / 6.031 |
| single_zeros_m2.uha | x | 100,000 | 90 | 4.090 / 4.087 | +0.1% | 1.001× | 23.33 | 2.534 / 2.449 | 5.250 / 6.031 |
| single_zeros_m3.uha | x | 100,000 | 90 | 4.120 / 3.972 | +3.6% | 1.037× | 24.01 | 2.522 / 2.386 | 5.250 / 6.031 |
| single_zeros_mr.uha | x | 100,000 | 86 | 3.643 / 4.018 | -10.3% | 0.907× | 23.74 | 2.008 / 2.373 | 5.109 / 5.922 |
| single_zeros_mw.uha | x | 100,000 | 88 | 3.653 / 3.959 | -8.4% | 0.923× | 24.09 | 2.037 / 2.351 | 5.125 / 5.953 |
| single_zeros_mx.uha | x | 100,000 | 102 | 7.968 / 5.860 | +26.5% | 1.360× | 16.27 | 6.159 / 4.058 | 23.828 / 21.203 |
| single_zeros_mz.uha | x | 100,000 | 117 | 4.223 / 4.675 | -10.7% | 0.904× | 20.40 | 2.493 / 2.876 | 5.594 / 5.969 |

#### UHA04 versus Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz2_md64.uha | x | 742,589 | 221,765 | 23.053 / 21.758 | +5.6% | 1.060× | 32.55 | 21.189 / 19.938 | 6.234 / 6.109 |
| alz_mm_all.uha | x | 1,292,594 | 449,214 | 65.493 / 64.918 | +0.9% | 1.009× | 18.99 | 63.556 / 63.081 | 9.031 / 9.078 |
| alz_mm_b24_wav.uha | x | 30,044 | 26,852 | 6.913 / 6.748 | +2.4% | 1.024× | 4.25 | 5.381 / 5.348 | 6.094 / 5.984 |
| alz_mm_c32_bmp.uha | x | 108,054 | 8,689 | 8.336 / 8.290 | +0.6% | 1.006× | 12.43 | 6.705 / 6.676 | 6.023 / 5.906 |
| alz_mm_c3_wav.uha | x | 60,044 | 59,949 | 8.315 / 8.555 | -2.9% | 0.972× | 6.69 | 6.851 / 6.861 | 6.062 / 5.953 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,076 | 6.631 / 6.711 | -1.2% | 0.988× | 10.92 | 5.074 / 5.055 | 6.000 / 5.875 |
| alz_mm_g8_bmp.uha | x | 61,078 | 28,834 | 7.858 / 7.884 | -0.3% | 0.997× | 7.39 | 6.378 / 6.397 | 6.039 / 5.922 |
| alz_mm_m16_wav.uha | x | 60,044 | 46,398 | 8.976 / 8.995 | -0.2% | 0.998× | 6.37 | 7.266 / 7.274 | 6.047 / 5.938 |
| alz_mm_m16b_wav.uha | x | 60,044 | 41,235 | 7.913 / 7.853 | +0.8% | 1.008× | 7.29 | 6.321 / 6.232 | 6.055 / 5.938 |
| alz_mm_m8_wav.uha | x | 40,044 | 15,994 | 6.536 / 6.429 | +1.6% | 1.017× | 5.94 | 4.966 / 4.889 | 6.031 / 5.906 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 18,764 | 7.317 / 7.304 | +0.2% | 1.002× | 11.46 | 5.663 / 5.633 | 6.016 / 5.906 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 231 | 4.331 / 4.260 | +1.6% | 1.017× | 4.72 | 2.704 / 2.725 | 6.047 / 5.938 |
| alz_mm_s8_wav.uha | x | 60,044 | 31,761 | 8.035 / 7.961 | +0.9% | 1.009× | 7.19 | 6.389 / 6.398 | 6.031 / 5.922 |
| alz_mm_small_wav.uha | x | 844 | 877 | 5.144 / 4.964 | +3.5% | 1.036× | 0.16 | 3.245 / 3.193 | 5.992 / 5.875 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,905 | 6.846 / 6.802 | +0.7% | 1.007× | 5.61 | 5.303 / 5.261 | 6.047 / 5.922 |
| alz_mm_sound_wav.uha | x | 160,044 | 68,250 | 12.760 / 12.561 | +1.6% | 1.016× | 12.15 | 11.032 / 10.960 | 6.086 / 5.969 |
| alz_mm_st8_wav.uha | x | 60,044 | 24,101 | 7.779 / 7.622 | +2.0% | 1.020× | 7.51 | 5.946 / 5.973 | 6.047 / 5.922 |
| filt_exe_mw.uha | x | 1,871,283 | 1,280,362 | 21.828 / 21.491 | +1.5% | 1.016× | 83.04 | 19.934 / 19.668 | 8.383 / 8.445 |
| filt_exe_mx.uha | x | 1,871,283 | 511,354 | 257.957 / 239.997 | +7.0% | 1.075× | 7.44 | 255.323 / 237.689 | 27.188 / 27.250 |
| filt_exe_mz.uha | x | 1,871,283 | 613,114 | 99.506 / 56.133 | +43.6% | 1.773× | 31.79 | 97.447 / 54.246 | 12.609 / 12.500 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.379 / 8.122 | +3.1% | 1.032× | 120.53 | 6.723 / 6.472 | 6.000 / 5.891 |
| filt_fax_mx.uha | x | 1,026,431 | 58,818 | 39.459 / 38.574 | +2.2% | 1.023× | 25.38 | 37.459 / 36.499 | 24.016 / 24.078 |
| filt_fax_mz.uha | x | 1,026,431 | 66,788 | 13.847 / 11.653 | +15.8% | 1.188× | 84.00 | 12.056 / 9.930 | 9.828 / 9.562 |
| filt_media_mw.uha | x | 519,917 | 372,309 | 9.587 / 9.372 | +2.2% | 1.023× | 52.91 | 7.854 / 7.742 | 6.297 / 6.188 |
| filt_media_mx.uha | x | 519,917 | 276,549 | 176.396 / 142.750 | +19.1% | 1.236× | 3.47 | 173.992 / 140.404 | 22.781 / 22.844 |
| filt_media_mz.uha | x | 519,917 | 306,333 | 49.236 / 28.192 | +42.7% | 1.746× | 17.59 | 47.503 / 26.302 | 7.258 / 7.141 |
| full_m0_mmoff.uha | x | 1,262,732 | 1,263,004 | 7.085 / 7.057 | +0.4% | 1.004× | 170.65 | 5.308 / 5.285 | 7.172 / 7.047 |
| full_m0_mmon.uha | x | 1,262,732 | 1,263,004 | 6.857 / 6.840 | +0.2% | 1.002× | 176.06 | 5.253 / 5.158 | 7.172 / 7.047 |
| full_m1_mmoff.uha | x | 1,262,732 | 534,672 | 76.000 / 74.462 | +2.0% | 1.021× | 16.17 | 74.091 / 72.559 | 9.000 / 9.047 |
| full_m1_mmon.uha | x | 1,262,732 | 369,444 | 42.687 / 41.381 | +3.1% | 1.032× | 29.10 | 40.981 / 39.465 | 8.859 / 8.922 |
| full_m2_mmoff.uha | x | 1,262,732 | 530,925 | 75.661 / 73.848 | +2.4% | 1.025× | 16.31 | 73.758 / 71.934 | 9.000 / 9.047 |
| full_m2_mmon.uha | x | 1,262,732 | 365,950 | 41.518 / 40.164 | +3.3% | 1.034× | 29.98 | 39.794 / 38.264 | 8.859 / 8.922 |
| full_m3_mmoff.uha | x | 1,262,732 | 528,266 | 77.168 / 74.671 | +3.2% | 1.033× | 16.13 | 73.990 / 72.596 | 9.000 / 9.047 |
| full_m3_mmon.uha | x | 1,262,732 | 363,338 | 41.638 / 40.120 | +3.6% | 1.038× | 30.02 | 39.747 / 38.345 | 8.859 / 8.922 |
| full_mr.uha | x | 1,262,732 | 1,128,738 | 7.670 / 7.507 | +2.1% | 1.022× | 160.42 | 5.895 / 5.811 | 7.031 / 6.906 |
| full_mw.uha | x | 1,262,732 | 582,222 | 12.753 / 12.689 | +0.5% | 1.005× | 94.91 | 10.987 / 10.938 | 6.516 / 6.406 |
| full_mx_mmoff.uha | x | 1,262,732 | 363,983 | 200.954 / 194.053 | +3.4% | 1.036× | 6.21 | 198.606 / 191.443 | 25.812 / 25.875 |
| full_mx_mmon.uha | x | 1,262,732 | 328,976 | 215.612 / 196.712 | +8.8% | 1.096× | 6.12 | 213.298 / 194.213 | 25.781 / 25.844 |
| full_mz_mmoff.uha | x | 1,262,732 | 582,321 | 94.485 / 48.781 | +48.4% | 1.937× | 24.69 | 91.990 / 46.765 | 10.531 / 10.422 |
| full_mz_mmon.uha | x | 1,262,732 | 436,661 | 68.870 / 41.078 | +40.4% | 1.677× | 29.32 | 66.942 / 39.005 | 10.383 / 10.281 |
| lz78_md1.uha | x | 742,589 | 392,237 | 8.939 / 8.765 | +1.9% | 1.020× | 80.80 | 7.235 / 7.099 | 6.297 / 6.188 |
| lz78_md1024.uha | x | 742,589 | 338,587 | 8.667 / 8.660 | +0.1% | 1.001× | 81.78 | 6.972 / 6.949 | 6.219 / 6.125 |
| lz78_md4.uha | x | 742,589 | 356,594 | 9.022 / 8.864 | +1.7% | 1.018× | 79.90 | 7.213 / 7.114 | 6.281 / 6.172 |
| lz78_md64.uha | x | 742,589 | 338,587 | 8.754 / 8.378 | +4.3% | 1.045× | 84.53 | 6.899 / 6.824 | 6.234 / 6.125 |
| lzp_md1.uha | x | 246,461 | 34,066 | 9.767 / 8.485 | +13.1% | 1.151× | 27.70 | 7.999 / 6.719 | 5.945 / 5.844 |
| lzp_md32m.uha | x | 902,633 | 323,846 | 42.647 / 31.299 | +26.6% | 1.363× | 27.50 | 40.812 / 29.463 | 10.094 / 9.812 |
| lzp_small.uha | x | 279,651 | 43,036 | 17.264 / 14.723 | +14.7% | 1.173× | 18.11 | 15.468 / 13.055 | 6.641 / 6.531 |
| lzp_small_md1.uha | x | 279,651 | 51,937 | 19.310 / 16.166 | +16.3% | 1.194× | 16.50 | 17.454 / 14.300 | 6.156 / 6.047 |
| md1_m1.uha | x | 246,461 | 45,835 | 7.358 / 7.078 | +3.8% | 1.040× | 33.21 | 5.636 / 5.367 | 6.023 / 5.906 |
| md32m_m3.uha | x | 742,589 | 216,716 | 22.562 / 21.299 | +5.6% | 1.059× | 33.25 | 20.851 / 19.475 | 6.656 / 6.719 |
| ppm_cant.uha | x | 2,810,784 | 376,846 | 282.602 / 275.893 | +2.4% | 1.024× | 9.72 | 279.754 / 273.135 | 30.828 / 30.891 |
| ppm_kennedy.uha | x | 1,029,744 | 22,193 | 81.337 / 81.579 | -0.3% | 0.997× | 12.04 | 79.312 / 79.445 | 23.969 / 24.031 |
| ppm_md1.uha | x | 546,559 | 139,422 | 107.993 / 85.301 | +21.0% | 1.266× | 6.11 | 105.754 / 83.428 | 22.188 / 22.250 |
| ppm_md32m.uha | x | 742,589 | 203,740 | 120.123 / 117.499 | +2.2% | 1.022× | 6.03 | 117.611 / 115.311 | 23.625 / 23.688 |
| ppm_md64.uha | x | 742,589 | 204,113 | 120.112 / 116.156 | +3.3% | 1.034× | 6.10 | 117.861 / 113.622 | 22.672 / 22.750 |
| ppm_media.uha | x | 519,917 | 276,549 | 176.363 / 140.843 | +20.1% | 1.252× | 3.52 | 173.963 / 138.516 | 22.781 / 22.828 |
| pw_m2.uha | x | 246,462 | 33,180 | 6.227 / 5.965 | +4.2% | 1.044× | 39.40 | 4.631 / 4.252 | 6.031 / 5.906 |
| pwph_m2.uha | x | 246,462 | 33,180 | 6.141 / 5.789 | +5.7% | 1.061× | 40.60 | 4.508 / 4.134 | 6.023 / 5.906 |
| pwph_mx.uha | x | 406,505 | 86,391 | 68.190 / 61.489 | +9.8% | 1.109× | 6.30 | 66.024 / 59.325 | 22.344 / 22.406 |
| single_image_m0.uha | x | 90,054 | 90,129 | 4.014 / 3.993 | +0.5% | 1.005× | 21.51 | 2.352 / 2.397 | 5.984 / 5.859 |
| single_image_m1.uha | x | 90,054 | 3,488 | 6.830 / 6.641 | +2.8% | 1.029× | 12.93 | 5.165 / 5.116 | 5.992 / 5.891 |
| single_image_m2.uha | x | 90,054 | 3,488 | 6.818 / 6.920 | -1.5% | 0.985× | 12.41 | 5.207 / 5.163 | 6.000 / 5.891 |
| single_image_m3.uha | x | 90,054 | 3,488 | 6.972 / 6.893 | +1.1% | 1.012× | 12.46 | 5.196 / 5.174 | 5.984 / 5.891 |
| single_image_mx.uha | x | 90,054 | 3,475 | 27.583 / 20.212 | +26.7% | 1.365× | 4.25 | 25.207 / 17.933 | 21.266 / 21.344 |
| single_image_mz.uha | x | 90,054 | 181 | 4.201 / 4.182 | +0.4% | 1.004× | 20.54 | 2.639 / 2.580 | 5.891 / 5.797 |
| single_one_m0.uha | x | 1 | 73 | 4.060 / 4.005 | +1.3% | 1.014× | 0.00 | 2.349 / 2.368 | 5.867 / 5.750 |
| single_one_m1.uha | x | 1 | 78 | 4.161 / 4.116 | +1.1% | 1.011× | 0.00 | 2.461 / 2.496 | 5.953 / 5.844 |
| single_one_m2.uha | x | 1 | 78 | 3.917 / 3.950 | -0.9% | 0.992× | 0.00 | 2.317 / 2.337 | 5.945 / 5.844 |
| single_one_m3.uha | x | 1 | 78 | 3.873 / 3.995 | -3.2% | 0.969× | 0.00 | 2.293 / 2.284 | 5.938 / 5.844 |
| single_one_mr.uha | x | 1 | 73 | 4.037 / 3.969 | +1.7% | 1.017× | 0.00 | 2.288 / 2.273 | 5.875 / 5.750 |
| single_one_mw.uha | x | 1 | 73 | 3.678 / 3.886 | -5.7% | 0.946× | 0.00 | 2.182 / 2.181 | 5.906 / 5.797 |
| single_one_mx.uha | x | 1 | 78 | 5.140 / 5.121 | +0.4% | 1.004× | 0.00 | 3.349 / 3.302 | 20.906 / 20.984 |
| single_one_mz.uha | x | 1 | 78 | 4.117 / 4.118 | -0.0% | 1.000× | 0.00 | 2.453 / 2.490 | 5.891 / 5.781 |
| single_random_m0.uha | x | 50,000 | 50,076 | 4.071 / 3.981 | +2.2% | 1.023× | 11.98 | 2.383 / 2.342 | 5.938 / 5.812 |
| single_random_m1.uha | x | 50,000 | 50,091 | 6.477 / 6.647 | -2.6% | 0.974× | 7.17 | 4.999 / 4.970 | 6.062 / 5.953 |
| single_random_m2.uha | x | 50,000 | 50,091 | 6.672 / 6.672 | -0.0% | 1.000× | 7.15 | 4.982 / 4.949 | 6.047 / 5.953 |
| single_random_m3.uha | x | 50,000 | 50,091 | 6.638 / 6.530 | +1.6% | 1.017× | 7.30 | 4.948 / 4.944 | 6.047 / 5.953 |
| single_random_mr.uha | x | 50,000 | 50,459 | 4.077 / 4.095 | -0.4% | 0.996× | 11.65 | 2.364 / 2.389 | 5.922 / 5.812 |
| single_random_mw.uha | x | 50,000 | 53,371 | 4.353 / 4.235 | +2.7% | 1.028× | 11.26 | 2.681 / 2.653 | 5.953 / 5.844 |
| single_random_mx.uha | x | 50,000 | 50,086 | 25.940 / 14.678 | +43.4% | 1.767× | 3.25 | 23.811 / 12.519 | 21.188 / 21.266 |
| single_random_mz.uha | x | 50,000 | 52,569 | 18.859 / 7.500 | +60.2% | 2.514× | 6.36 | 16.973 / 5.631 | 5.961 / 5.859 |
| single_sound_m0.uha | x | 160,044 | 160,120 | 4.074 / 3.931 | +3.5% | 1.036× | 38.83 | 2.455 / 2.441 | 6.031 / 5.906 |
| single_sound_m1.uha | x | 160,044 | 68,240 | 12.620 / 12.545 | +0.6% | 1.006× | 12.17 | 10.816 / 10.811 | 6.078 / 5.969 |
| single_sound_m2.uha | x | 160,044 | 68,240 | 12.624 / 12.676 | -0.4% | 0.996× | 12.04 | 10.862 / 10.861 | 6.086 / 5.969 |
| single_sound_m3.uha | x | 160,044 | 68,240 | 12.603 / 12.555 | +0.4% | 1.004× | 12.16 | 10.840 / 10.796 | 6.094 / 5.969 |
| single_sound_mx.uha | x | 160,044 | 66,360 | 47.205 / 40.459 | +14.3% | 1.167× | 3.77 | 45.089 / 38.066 | 21.609 / 21.672 |
| single_sound_mz.uha | x | 160,044 | 96,184 | 12.906 / 11.722 | +9.2% | 1.101× | 13.02 | 11.200 / 9.952 | 6.047 / 5.953 |
| single_text_m0.uha | x | 246,461 | 246,534 | 4.259 / 4.156 | +2.4% | 1.025× | 56.56 | 2.521 / 2.491 | 6.125 / 6.016 |
| single_text_m1.uha | x | 246,461 | 34,980 | 6.295 / 5.998 | +4.7% | 1.050× | 39.19 | 4.474 / 4.178 | 6.023 / 5.906 |
| single_text_m2.uha | x | 246,461 | 33,157 | 6.084 / 5.883 | +3.3% | 1.034× | 39.95 | 4.304 / 4.027 | 6.023 / 5.906 |
| single_text_m3.uha | x | 246,461 | 31,119 | 6.051 / 5.403 | +10.7% | 1.120× | 43.50 | 4.267 / 3.865 | 6.016 / 5.891 |
| single_text_mr.uha | x | 246,461 | 246,534 | 4.247 / 4.216 | +0.7% | 1.007× | 55.75 | 2.520 / 2.514 | 6.141 / 6.016 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.933 / 5.034 | -2.0% | 0.980× | 46.69 | 3.355 / 3.330 | 5.953 / 5.844 |
| single_text_mx.uha | x | 246,461 | 20,105 | 24.696 / 24.560 | +0.6% | 1.006× | 9.57 | 22.779 / 22.555 | 21.734 / 21.797 |
| single_text_mz.uha | x | 246,461 | 26,591 | 9.116 / 7.956 | +12.7% | 1.146× | 29.54 | 7.005 / 5.846 | 6.188 / 6.078 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 4.254 / 4.299 | -1.0% | 0.990× | 22.19 | 2.508 / 2.488 | 5.984 / 5.859 |
| single_zeros_m1.uha | x | 100,000 | 91 | 4.507 / 4.308 | +4.4% | 1.046× | 22.14 | 2.696 / 2.553 | 5.977 / 5.859 |
| single_zeros_m2.uha | x | 100,000 | 91 | 4.411 / 4.157 | +5.8% | 1.061× | 22.94 | 2.690 / 2.513 | 5.969 / 5.859 |
| single_zeros_m3.uha | x | 100,000 | 91 | 4.202 / 4.241 | -0.9% | 0.991× | 22.49 | 2.663 / 2.501 | 5.969 / 5.859 |
| single_zeros_mr.uha | x | 100,000 | 86 | 4.064 / 4.091 | -0.6% | 0.994× | 23.31 | 2.457 / 2.444 | 5.867 / 5.750 |
| single_zeros_mw.uha | x | 100,000 | 88 | 4.290 / 4.349 | -1.4% | 0.986× | 21.93 | 2.474 / 2.453 | 5.891 / 5.781 |
| single_zeros_mx.uha | x | 100,000 | 90 | 5.761 / 5.740 | +0.4% | 1.004× | 16.61 | 3.984 / 3.968 | 21.266 / 21.359 |
| single_zeros_mz.uha | x | 100,000 | 90 | 4.322 / 4.334 | -0.3% | 0.997× | 22.01 | 2.565 / 2.591 | 5.898 / 5.797 |

#### UHA04 versus Frozen C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz2_md64.uha | x | 742,589 | 221,765 | 30.118 / 21.412 | +28.9% | 1.407× | 33.07 | 28.550 / 19.797 | 8.828 / 6.109 |
| alz_mm_all.uha | x | 1,292,594 | 449,214 | 70.987 / 64.874 | +8.6% | 1.094× | 19.00 | 69.246 / 63.053 | 9.516 / 9.094 |
| alz_mm_b24_wav.uha | x | 30,044 | 26,852 | 9.033 / 7.053 | +21.9% | 1.281× | 4.06 | 7.357 / 5.426 | 7.984 / 5.984 |
| alz_mm_c32_bmp.uha | x | 108,054 | 8,689 | 9.302 / 8.239 | +11.4% | 1.129× | 12.51 | 7.597 / 6.636 | 8.062 / 5.906 |
| alz_mm_c3_wav.uha | x | 60,044 | 59,949 | 8.274 / 8.627 | -4.3% | 0.959× | 6.64 | 6.601 / 6.931 | 8.047 / 5.953 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,076 | 7.460 / 6.646 | +10.9% | 1.123× | 11.03 | 5.810 / 5.050 | 8.031 / 5.875 |
| alz_mm_g8_bmp.uha | x | 61,078 | 28,834 | 8.187 / 7.992 | +2.4% | 1.024× | 7.29 | 6.535 / 6.488 | 8.016 / 5.922 |
| alz_mm_m16_wav.uha | x | 60,044 | 46,398 | 8.498 / 8.885 | -4.6% | 0.956× | 6.44 | 6.972 / 7.289 | 8.031 / 5.938 |
| alz_mm_m16b_wav.uha | x | 60,044 | 41,235 | 7.820 / 7.873 | -0.7% | 0.993× | 7.27 | 6.206 / 6.290 | 8.031 / 5.938 |
| alz_mm_m8_wav.uha | x | 40,044 | 15,994 | 6.541 / 6.580 | -0.6% | 0.994× | 5.80 | 5.112 / 4.922 | 7.984 / 5.906 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 18,764 | 8.138 / 7.242 | +11.0% | 1.124× | 11.55 | 6.497 / 5.670 | 8.062 / 5.906 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 231 | 4.130 / 4.317 | -4.5% | 0.957× | 4.66 | 2.538 / 2.694 | 7.953 / 5.938 |
| alz_mm_s8_wav.uha | x | 60,044 | 31,761 | 7.811 / 7.919 | -1.4% | 0.986× | 7.23 | 6.098 / 6.298 | 8.016 / 5.922 |
| alz_mm_small_wav.uha | x | 844 | 877 | 4.292 / 4.300 | -0.2% | 0.998× | 0.19 | 2.621 / 2.809 | 7.859 / 5.875 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,905 | 6.931 / 6.944 | -0.2% | 0.998× | 5.50 | 5.285 / 5.364 | 8.000 / 5.922 |
| alz_mm_sound_wav.uha | x | 160,044 | 68,250 | 13.689 / 12.578 | +8.1% | 1.088× | 12.13 | 12.025 / 10.988 | 8.281 / 5.969 |
| alz_mm_st8_wav.uha | x | 60,044 | 24,101 | 7.623 / 7.511 | +1.5% | 1.015× | 7.62 | 6.023 / 5.890 | 8.016 / 5.922 |
| filt_exe_mw.uha | x | 1,871,283 | 1,280,362 | 22.080 / 21.565 | +2.3% | 1.024× | 82.76 | 20.422 / 19.687 | 9.484 / 8.438 |
| filt_exe_mx.uha | x | 1,871,283 | 511,354 | 269.001 / 239.924 | +10.8% | 1.121× | 7.44 | 266.633 / 237.253 | 27.375 / 27.242 |
| filt_exe_mz.uha | x | 1,871,283 | 613,114 | 116.168 / 56.097 | +51.7% | 2.071× | 31.81 | 114.352 / 54.180 | 11.719 / 12.484 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.290 / 8.248 | +0.5% | 1.005× | 118.69 | 6.669 / 6.376 | 7.984 / 5.891 |
| filt_fax_mx.uha | x | 1,026,431 | 58,818 | 39.611 / 38.481 | +2.9% | 1.029× | 25.44 | 37.603 / 36.429 | 26.000 / 24.078 |
| filt_fax_mz.uha | x | 1,026,431 | 66,788 | 13.399 / 11.815 | +11.8% | 1.134× | 82.85 | 11.691 / 10.062 | 9.547 / 9.562 |
| filt_media_mw.uha | x | 519,917 | 372,309 | 9.500 / 9.420 | +0.8% | 1.009× | 52.64 | 7.776 / 7.672 | 7.781 / 6.188 |
| filt_media_mx.uha | x | 519,917 | 276,549 | 217.162 / 142.182 | +34.5% | 1.527× | 3.49 | 214.617 / 139.753 | 26.391 / 22.836 |
| filt_media_mz.uha | x | 519,917 | 306,333 | 59.172 / 28.194 | +52.4% | 2.099× | 17.59 | 57.367 / 26.492 | 8.812 / 7.141 |
| full_m0_mmoff.uha | x | 1,262,732 | 1,263,004 | 6.116 / 6.916 | -13.1% | 0.884× | 174.12 | 4.387 / 5.204 | 9.094 / 7.047 |
| full_m0_mmon.uha | x | 1,262,732 | 1,263,004 | 5.973 / 7.107 | -19.0% | 0.840× | 169.43 | 4.377 / 5.265 | 9.094 / 7.047 |
| full_m1_mmoff.uha | x | 1,262,732 | 534,672 | 90.861 / 74.046 | +18.5% | 1.227× | 16.26 | 88.962 / 72.158 | 9.578 / 9.047 |
| full_m1_mmon.uha | x | 1,262,732 | 369,444 | 51.837 / 41.574 | +19.8% | 1.247× | 28.97 | 49.843 / 39.560 | 9.422 / 8.922 |
| full_m2_mmoff.uha | x | 1,262,732 | 530,925 | 90.842 / 73.809 | +18.7% | 1.231× | 16.32 | 88.964 / 71.836 | 9.578 / 9.047 |
| full_m2_mmon.uha | x | 1,262,732 | 365,950 | 50.400 / 39.980 | +20.7% | 1.261× | 30.12 | 48.560 / 38.263 | 9.422 / 8.922 |
| full_m3_mmoff.uha | x | 1,262,732 | 528,266 | 91.779 / 73.846 | +19.5% | 1.243× | 16.31 | 89.822 / 71.831 | 9.578 / 9.047 |
| full_m3_mmon.uha | x | 1,262,732 | 363,338 | 50.461 / 40.096 | +20.5% | 1.259× | 30.03 | 48.572 / 38.198 | 9.422 / 8.922 |
| full_mr.uha | x | 1,262,732 | 1,128,738 | 7.020 / 7.189 | -2.4% | 0.976× | 167.51 | 5.111 / 5.452 | 8.953 / 6.906 |
| full_mw.uha | x | 1,262,732 | 582,222 | 13.247 / 12.665 | +4.4% | 1.046× | 95.09 | 11.351 / 10.910 | 8.469 / 6.406 |
| full_mx_mmoff.uha | x | 1,262,732 | 363,983 | 207.899 / 193.955 | +6.7% | 1.072× | 6.21 | 205.457 / 191.512 | 26.734 / 25.875 |
| full_mx_mmon.uha | x | 1,262,732 | 328,976 | 236.173 / 196.404 | +16.8% | 1.202× | 6.13 | 233.726 / 194.234 | 26.719 / 25.844 |
| full_mz_mmoff.uha | x | 1,262,732 | 582,321 | 109.444 / 48.441 | +55.7% | 2.259× | 24.86 | 107.580 / 46.727 | 10.531 / 10.422 |
| full_mz_mmon.uha | x | 1,262,732 | 436,661 | 78.848 / 41.148 | +47.8% | 1.916× | 29.27 | 76.999 / 39.355 | 10.391 / 10.281 |
| lz78_md1.uha | x | 742,589 | 392,237 | 9.638 / 8.867 | +8.0% | 1.087× | 79.87 | 7.886 / 7.159 | 7.859 / 6.188 |
| lz78_md1024.uha | x | 742,589 | 338,587 | 9.085 / 8.728 | +3.9% | 1.041× | 81.14 | 7.333 / 6.880 | 7.875 / 6.125 |
| lz78_md4.uha | x | 742,589 | 356,594 | 9.323 / 8.832 | +5.3% | 1.056× | 80.18 | 7.666 / 7.098 | 7.844 / 6.172 |
| lz78_md64.uha | x | 742,589 | 338,587 | 9.010 / 8.529 | +5.3% | 1.056× | 83.04 | 7.334 / 6.899 | 7.875 / 6.125 |
| lzp_md1.uha | x | 246,461 | 34,066 | 9.162 / 8.141 | +11.1% | 1.125× | 28.87 | 7.576 / 6.548 | 7.953 / 5.844 |
| lzp_md32m.uha | x | 902,633 | 323,846 | 45.341 / 31.599 | +30.3% | 1.435× | 27.24 | 43.318 / 29.754 | 9.578 / 9.812 |
| lzp_small.uha | x | 279,651 | 43,036 | 14.782 / 14.812 | -0.2% | 0.998× | 18.01 | 12.893 / 13.010 | 8.328 / 6.523 |
| lzp_small_md1.uha | x | 279,651 | 51,937 | 16.672 / 16.170 | +3.0% | 1.031× | 16.49 | 14.716 / 14.432 | 7.984 / 6.047 |
| md1_m1.uha | x | 246,461 | 45,835 | 7.615 / 7.263 | +4.6% | 1.048× | 32.36 | 5.921 / 5.451 | 8.125 / 5.906 |
| md32m_m3.uha | x | 742,589 | 216,716 | 30.051 / 21.471 | +28.6% | 1.400× | 32.98 | 28.197 / 19.567 | 9.594 / 6.719 |
| ppm_cant.uha | x | 2,810,784 | 376,846 | 257.145 / 271.585 | -5.6% | 0.947× | 9.87 | 254.650 / 268.898 | 29.609 / 30.891 |
| ppm_kennedy.uha | x | 1,029,744 | 22,193 | 83.310 / 81.616 | +2.0% | 1.021× | 12.03 | 81.356 / 79.525 | 27.156 / 24.031 |
| ppm_md1.uha | x | 546,559 | 139,422 | 136.170 / 85.687 | +37.1% | 1.589× | 6.08 | 133.893 / 83.489 | 25.766 / 22.250 |
| ppm_md32m.uha | x | 742,589 | 203,740 | 119.694 / 115.201 | +3.8% | 1.039× | 6.15 | 117.434 / 112.653 | 27.000 / 23.688 |
| ppm_md64.uha | x | 742,589 | 204,113 | 119.943 / 114.671 | +4.4% | 1.046× | 6.18 | 117.519 / 112.439 | 26.047 / 22.750 |
| ppm_media.uha | x | 519,917 | 276,549 | 217.169 / 141.641 | +34.8% | 1.533× | 3.50 | 214.664 / 139.487 | 26.391 / 22.836 |
| pw_m2.uha | x | 246,462 | 33,180 | 6.076 / 5.818 | +4.2% | 1.044× | 40.40 | 4.434 / 4.197 | 8.328 / 5.906 |
| pwph_m2.uha | x | 246,462 | 33,180 | 6.023 / 5.647 | +6.2% | 1.067× | 41.62 | 4.426 / 4.223 | 8.328 / 5.906 |
| pwph_mx.uha | x | 406,505 | 86,391 | 74.006 / 60.685 | +18.0% | 1.219× | 6.39 | 71.881 / 58.654 | 26.109 / 22.406 |
| single_image_m0.uha | x | 90,054 | 90,129 | 3.979 / 4.067 | -2.2% | 0.978× | 21.12 | 2.308 / 2.365 | 7.500 / 5.859 |
| single_image_m1.uha | x | 90,054 | 3,488 | 7.482 / 6.676 | +10.8% | 1.121× | 12.86 | 5.981 / 5.168 | 8.016 / 5.891 |
| single_image_m2.uha | x | 90,054 | 3,488 | 7.581 / 6.907 | +8.9% | 1.098× | 12.43 | 6.009 / 5.179 | 8.016 / 5.891 |
| single_image_m3.uha | x | 90,054 | 3,488 | 7.681 / 6.907 | +10.1% | 1.112× | 12.43 | 5.997 / 5.201 | 8.016 / 5.891 |
| single_image_mx.uha | x | 90,054 | 3,475 | 40.382 / 19.695 | +51.2% | 2.050× | 4.36 | 38.270 / 17.597 | 25.406 / 21.344 |
| single_image_mz.uha | x | 90,054 | 181 | 4.213 / 4.067 | +3.5% | 1.036× | 21.12 | 2.539 / 2.494 | 7.859 / 5.797 |
| single_one_m0.uha | x | 1 | 73 | 4.188 / 4.281 | -2.2% | 0.978× | 0.00 | 2.344 / 2.564 | 7.406 / 5.750 |
| single_one_m1.uha | x | 1 | 78 | 3.957 / 3.952 | +0.1% | 1.001× | 0.00 | 2.271 / 2.445 | 7.844 / 5.844 |
| single_one_m2.uha | x | 1 | 78 | 3.768 / 4.017 | -6.6% | 0.938× | 0.00 | 2.237 / 2.374 | 7.844 / 5.844 |
| single_one_m3.uha | x | 1 | 78 | 3.903 / 3.955 | -1.3% | 0.987× | 0.00 | 2.207 / 2.263 | 7.844 / 5.844 |
| single_one_mr.uha | x | 1 | 73 | 3.744 / 3.838 | -2.5% | 0.976× | 0.00 | 2.119 / 2.231 | 7.406 / 5.750 |
| single_one_mw.uha | x | 1 | 73 | 3.731 / 3.747 | -0.4% | 0.996× | 0.00 | 2.121 / 2.187 | 7.406 / 5.797 |
| single_one_mx.uha | x | 1 | 78 | 4.634 / 5.112 | -10.3% | 0.907× | 0.00 | 2.867 / 3.342 | 18.172 / 20.984 |
| single_one_mz.uha | x | 1 | 78 | 4.030 / 4.148 | -2.9% | 0.971× | 0.00 | 2.358 / 2.445 | 7.766 / 5.781 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.966 / 4.085 | -3.0% | 0.971× | 11.67 | 2.290 / 2.369 | 7.469 / 5.812 |
| single_random_m1.uha | x | 50,000 | 50,091 | 6.703 / 6.462 | +3.6% | 1.037× | 7.38 | 4.951 / 4.968 | 8.047 / 5.953 |
| single_random_m2.uha | x | 50,000 | 50,091 | 6.644 / 6.580 | +1.0% | 1.010× | 7.25 | 4.940 / 4.946 | 8.047 / 5.953 |
| single_random_m3.uha | x | 50,000 | 50,091 | 6.510 / 6.613 | -1.6% | 0.985× | 7.21 | 4.979 / 4.995 | 8.047 / 5.953 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.954 / 3.932 | +0.6% | 1.006× | 12.13 | 2.276 / 2.351 | 7.469 / 5.812 |
| single_random_mw.uha | x | 50,000 | 53,371 | 4.448 / 4.378 | +1.6% | 1.016× | 10.89 | 2.755 / 2.730 | 7.469 / 5.844 |
| single_random_mx.uha | x | 50,000 | 50,086 | 33.331 / 14.467 | +56.6% | 2.304× | 3.30 | 31.215 / 12.330 | 24.781 / 21.266 |
| single_random_mz.uha | x | 50,000 | 52,569 | 25.128 / 7.460 | +70.3% | 3.369× | 6.39 | 23.393 / 5.655 | 7.969 / 5.859 |
| single_sound_m0.uha | x | 160,044 | 160,120 | 4.075 / 4.224 | -3.7% | 0.965× | 36.13 | 2.341 / 2.475 | 7.562 / 5.906 |
| single_sound_m1.uha | x | 160,044 | 68,240 | 13.674 / 12.626 | +7.7% | 1.083× | 12.09 | 11.861 / 10.777 | 8.281 / 5.969 |
| single_sound_m2.uha | x | 160,044 | 68,240 | 13.543 / 12.375 | +8.6% | 1.094× | 12.33 | 11.871 / 10.746 | 8.281 / 5.969 |
| single_sound_m3.uha | x | 160,044 | 68,240 | 13.551 / 12.457 | +8.1% | 1.088× | 12.25 | 11.814 / 10.771 | 8.281 / 5.969 |
| single_sound_mx.uha | x | 160,044 | 66,360 | 55.793 / 40.164 | +28.0% | 1.389× | 3.80 | 53.529 / 38.008 | 25.688 / 21.672 |
| single_sound_mz.uha | x | 160,044 | 96,184 | 12.971 / 11.770 | +9.3% | 1.102× | 12.97 | 11.213 / 10.004 | 7.922 / 5.953 |
| single_text_m0.uha | x | 246,461 | 246,534 | 4.103 / 4.156 | -1.3% | 0.987× | 56.55 | 2.436 / 2.544 | 7.656 / 6.016 |
| single_text_m1.uha | x | 246,461 | 34,980 | 6.304 / 5.833 | +7.5% | 1.081× | 40.30 | 4.432 / 4.119 | 8.328 / 5.906 |
| single_text_m2.uha | x | 246,461 | 33,157 | 6.012 / 5.798 | +3.6% | 1.037× | 40.54 | 4.254 / 3.974 | 8.328 / 5.906 |
| single_text_m3.uha | x | 246,461 | 31,119 | 5.928 / 5.558 | +6.2% | 1.067× | 42.29 | 4.137 / 3.853 | 8.297 / 5.891 |
| single_text_mr.uha | x | 246,461 | 246,534 | 4.157 / 4.235 | -1.9% | 0.982× | 55.50 | 2.464 / 2.513 | 7.656 / 6.016 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.877 / 5.015 | -2.8% | 0.972× | 46.86 | 3.242 / 3.297 | 7.453 / 5.844 |
| single_text_mx.uha | x | 246,461 | 20,105 | 21.565 / 24.489 | -13.6% | 0.881× | 9.60 | 19.713 / 22.606 | 19.859 / 21.797 |
| single_text_mz.uha | x | 246,461 | 26,591 | 7.630 / 6.977 | +8.6% | 1.094× | 33.69 | 5.811 / 5.231 | 8.000 / 6.078 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.866 / 4.005 | -3.6% | 0.965× | 23.81 | 2.244 / 2.360 | 7.516 / 5.859 |
| single_zeros_m1.uha | x | 100,000 | 91 | 4.412 / 4.237 | +4.0% | 1.041× | 22.51 | 2.579 / 2.475 | 8.047 / 5.859 |
| single_zeros_m2.uha | x | 100,000 | 91 | 4.354 / 4.285 | +1.6% | 1.016× | 22.26 | 2.570 / 2.546 | 8.047 / 5.859 |
| single_zeros_m3.uha | x | 100,000 | 91 | 4.398 / 4.191 | +4.7% | 1.050× | 22.76 | 2.641 / 2.484 | 8.047 / 5.859 |
| single_zeros_mr.uha | x | 100,000 | 86 | 4.019 / 4.193 | -4.3% | 0.959× | 22.75 | 2.359 / 2.462 | 7.406 / 5.750 |
| single_zeros_mw.uha | x | 100,000 | 88 | 4.044 / 4.146 | -2.5% | 0.975× | 23.00 | 2.358 / 2.463 | 7.406 / 5.781 |
| single_zeros_mx.uha | x | 100,000 | 90 | 5.366 / 5.788 | -7.9% | 0.927× | 16.48 | 3.586 / 3.952 | 18.484 / 21.359 |
| single_zeros_mz.uha | x | 100,000 | 90 | 4.261 / 4.177 | +2.0% | 1.020× | 22.83 | 2.523 / 2.531 | 7.875 / 5.797 |

#### UHA04 versus Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| alz2_md64.uha | x | 742,589 | 221,765 | 29.036 / 21.485 | +26.0% | 1.351× | 32.96 | 27.463 / 19.833 | 5.219 / 6.109 |
| alz_mm_all.uha | x | 1,292,594 | 449,214 | 64.984 / 64.876 | +0.2% | 1.002× | 19.00 | 63.274 / 63.101 | 6.906 / 9.086 |
| alz_mm_b24_wav.uha | x | 30,044 | 26,852 | 8.362 / 7.026 | +16.0% | 1.190× | 4.08 | 6.687 / 5.311 | 5.062 / 5.984 |
| alz_mm_c32_bmp.uha | x | 108,054 | 8,689 | 8.448 / 8.261 | +2.2% | 1.023× | 12.47 | 6.894 / 6.647 | 5.016 / 5.906 |
| alz_mm_c3_wav.uha | x | 60,044 | 59,949 | 7.480 / 8.511 | -13.8% | 0.879× | 6.73 | 5.988 / 6.857 | 5.062 / 5.953 |
| alz_mm_g16_bmp.uha | x | 76,854 | 15,076 | 6.835 / 6.662 | +2.5% | 1.026× | 11.00 | 5.284 / 5.033 | 5.016 / 5.875 |
| alz_mm_g8_bmp.uha | x | 61,078 | 28,834 | 7.494 / 8.043 | -7.3% | 0.932× | 7.24 | 5.902 / 6.469 | 5.031 / 5.922 |
| alz_mm_m16_wav.uha | x | 60,044 | 46,398 | 7.911 / 8.913 | -12.7% | 0.888× | 6.42 | 6.245 / 7.308 | 5.047 / 5.938 |
| alz_mm_m16b_wav.uha | x | 60,044 | 41,235 | 7.208 / 7.928 | -10.0% | 0.909× | 7.22 | 5.591 / 6.260 | 5.047 / 5.938 |
| alz_mm_m8_wav.uha | x | 40,044 | 15,994 | 6.119 / 6.499 | -6.2% | 0.942× | 5.88 | 4.587 / 5.019 | 5.016 / 5.906 |
| alz_mm_pic24_bmp.uha | x | 87,742 | 18,764 | 7.532 / 7.286 | +3.3% | 1.034× | 11.49 | 5.926 / 5.672 | 5.031 / 5.906 |
| alz_mm_pic8_bmp.uha | x | 21,078 | 231 | 3.757 / 4.292 | -14.2% | 0.875× | 4.68 | 2.156 / 2.683 | 5.031 / 5.938 |
| alz_mm_s8_wav.uha | x | 60,044 | 31,761 | 7.151 / 8.003 | -11.9% | 0.893× | 7.16 | 5.559 / 6.391 | 5.031 / 5.922 |
| alz_mm_small_wav.uha | x | 844 | 877 | 3.874 / 4.525 | -16.8% | 0.856× | 0.18 | 2.317 / 2.789 | 4.984 / 5.875 |
| alz_mm_snd_voc.uha | x | 40,033 | 23,905 | 6.332 / 7.074 | -11.7% | 0.895× | 5.40 | 4.644 / 5.392 | 5.031 / 5.922 |
| alz_mm_sound_wav.uha | x | 160,044 | 68,250 | 12.638 / 12.534 | +0.8% | 1.008× | 12.18 | 10.896 / 10.954 | 5.078 / 5.969 |
| alz_mm_st8_wav.uha | x | 60,044 | 24,101 | 7.002 / 7.450 | -6.4% | 0.940× | 7.69 | 5.343 / 5.954 | 5.031 / 5.922 |
| filt_exe_mw.uha | x | 1,871,283 | 1,280,362 | 20.993 / 21.507 | -2.4% | 0.976× | 82.98 | 19.311 / 19.733 | 6.188 / 8.445 |
| filt_exe_mx.uha | x | 1,871,283 | 511,354 | 240.592 / 239.367 | +0.5% | 1.005× | 7.46 | 238.150 / 237.052 | 25.484 / 27.250 |
| filt_exe_mz.uha | x | 1,871,283 | 613,114 | 105.964 / 55.695 | +47.4% | 1.903× | 32.04 | 103.969 / 53.782 | 9.375 / 12.492 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.062 / 8.156 | -1.2% | 0.989× | 120.03 | 6.580 / 6.526 | 5.047 / 5.891 |
| filt_fax_mx.uha | x | 1,026,431 | 58,818 | 38.010 / 38.372 | -1.0% | 0.991× | 25.51 | 36.115 / 36.361 | 21.969 / 24.078 |
| filt_fax_mz.uha | x | 1,026,431 | 66,788 | 11.758 / 11.663 | +0.8% | 1.008× | 83.93 | 9.969 / 9.966 | 7.000 / 9.562 |
| filt_media_mw.uha | x | 519,917 | 372,309 | 8.618 / 9.424 | -9.3% | 0.915× | 52.62 | 6.877 / 7.715 | 5.297 / 6.203 |
| filt_media_mx.uha | x | 519,917 | 276,549 | 186.259 / 142.242 | +23.6% | 1.309× | 3.49 | 184.034 / 139.906 | 22.438 / 22.844 |
| filt_media_mz.uha | x | 519,917 | 306,333 | 53.538 / 28.085 | +47.5% | 1.906× | 17.65 | 51.761 / 26.133 | 6.219 / 7.141 |
| full_m0_mmoff.uha | x | 1,262,732 | 1,263,004 | 5.312 / 6.892 | -29.8% | 0.771× | 174.73 | 3.604 / 5.239 | 6.156 / 7.047 |
| full_m0_mmon.uha | x | 1,262,732 | 1,263,004 | 5.321 / 7.219 | -35.7% | 0.737× | 166.81 | 3.645 / 5.496 | 6.156 / 7.047 |
| full_m1_mmoff.uha | x | 1,262,732 | 534,672 | 88.847 / 73.961 | +16.8% | 1.201× | 16.28 | 86.920 / 72.070 | 6.953 / 9.047 |
| full_m1_mmon.uha | x | 1,262,732 | 369,444 | 48.363 / 41.451 | +14.3% | 1.167× | 29.05 | 46.478 / 39.594 | 6.797 / 8.922 |
| full_m2_mmoff.uha | x | 1,262,732 | 530,925 | 89.386 / 73.756 | +17.5% | 1.212× | 16.33 | 87.547 / 71.959 | 6.953 / 9.047 |
| full_m2_mmon.uha | x | 1,262,732 | 365,950 | 47.234 / 40.201 | +14.9% | 1.175× | 29.96 | 45.329 / 38.349 | 6.797 / 8.922 |
| full_m3_mmoff.uha | x | 1,262,732 | 528,266 | 89.194 / 73.928 | +17.1% | 1.207× | 16.29 | 87.225 / 71.906 | 6.953 / 9.047 |
| full_m3_mmon.uha | x | 1,262,732 | 363,338 | 47.371 / 39.997 | +15.6% | 1.184× | 30.11 | 45.494 / 38.213 | 6.797 / 8.922 |
| full_mr.uha | x | 1,262,732 | 1,128,738 | 6.059 / 7.485 | -23.5% | 0.810× | 160.89 | 4.283 / 5.601 | 6.016 / 6.906 |
| full_mw.uha | x | 1,262,732 | 582,222 | 12.443 / 12.549 | -0.9% | 0.992× | 95.96 | 10.614 / 10.825 | 5.500 / 6.406 |
| full_mx_mmoff.uha | x | 1,262,732 | 363,983 | 215.869 / 195.886 | +9.3% | 1.102× | 6.15 | 213.115 / 193.521 | 24.766 / 25.875 |
| full_mx_mmon.uha | x | 1,262,732 | 328,976 | 234.293 / 197.013 | +15.9% | 1.189× | 6.11 | 231.925 / 194.639 | 24.734 / 25.844 |
| full_mz_mmoff.uha | x | 1,262,732 | 582,321 | 101.216 / 49.137 | +51.5% | 2.060× | 24.51 | 99.375 / 47.074 | 7.953 / 10.422 |
| full_mz_mmon.uha | x | 1,262,732 | 436,661 | 70.849 / 40.902 | +42.3% | 1.732× | 29.44 | 68.906 / 39.152 | 7.812 / 10.281 |
| lz78_md1.uha | x | 742,589 | 392,237 | 9.073 / 8.747 | +3.6% | 1.037× | 80.97 | 7.431 / 7.125 | 5.312 / 6.188 |
| lz78_md1024.uha | x | 742,589 | 338,587 | 8.670 / 8.586 | +1.0% | 1.010× | 82.48 | 7.029 / 6.885 | 5.266 / 6.125 |
| lz78_md4.uha | x | 742,589 | 356,594 | 9.051 / 8.953 | +1.1% | 1.011× | 79.10 | 7.330 / 7.164 | 5.297 / 6.172 |
| lz78_md64.uha | x | 742,589 | 338,587 | 8.720 / 8.610 | +1.3% | 1.013× | 82.25 | 7.041 / 6.851 | 5.266 / 6.125 |
| lzp_md1.uha | x | 246,461 | 34,066 | 7.717 / 8.292 | -7.5% | 0.931× | 28.34 | 5.959 / 6.578 | 5.391 / 5.844 |
| lzp_md32m.uha | x | 902,633 | 323,846 | 38.435 / 31.387 | +18.3% | 1.225× | 27.43 | 36.587 / 29.482 | 7.000 / 9.812 |
| lzp_small.uha | x | 279,651 | 43,036 | 11.885 / 15.211 | -28.0% | 0.781× | 17.53 | 10.072 / 13.333 | 5.656 / 6.531 |
| lzp_small_md1.uha | x | 279,651 | 51,937 | 13.373 / 16.239 | -21.4% | 0.824× | 16.42 | 11.626 / 14.391 | 5.438 / 6.047 |
| md1_m1.uha | x | 246,461 | 45,835 | 6.936 / 7.111 | -2.5% | 0.975× | 33.05 | 5.317 / 5.409 | 5.047 / 5.906 |
| md32m_m3.uha | x | 742,589 | 216,716 | 28.944 / 21.300 | +26.4% | 1.359× | 33.25 | 27.130 / 19.463 | 5.750 / 6.719 |
| ppm_cant.uha | x | 2,810,784 | 376,846 | 247.340 / 272.759 | -10.3% | 0.907× | 9.83 | 244.714 / 270.195 | 28.266 / 30.891 |
| ppm_kennedy.uha | x | 1,029,744 | 22,193 | 82.630 / 81.328 | +1.6% | 1.016× | 12.08 | 80.556 / 79.430 | 23.188 / 24.031 |
| ppm_md1.uha | x | 546,559 | 139,422 | 138.192 / 85.930 | +37.8% | 1.608× | 6.07 | 135.976 / 83.659 | 21.812 / 22.250 |
| ppm_md32m.uha | x | 742,589 | 203,740 | 134.521 / 115.508 | +14.1% | 1.165× | 6.13 | 132.155 / 113.212 | 23.094 / 23.688 |
| ppm_md64.uha | x | 742,589 | 204,113 | 134.277 / 114.597 | +14.7% | 1.172× | 6.18 | 131.847 / 112.243 | 22.141 / 22.750 |
| ppm_media.uha | x | 519,917 | 276,549 | 185.649 / 140.775 | +24.2% | 1.319× | 3.52 | 183.343 / 138.395 | 22.438 / 22.844 |
| pw_m2.uha | x | 246,462 | 33,180 | 5.717 / 5.929 | -3.7% | 0.964× | 39.65 | 4.070 / 4.234 | 5.047 / 5.906 |
| pwph_m2.uha | x | 246,462 | 33,180 | 5.662 / 5.915 | -4.5% | 0.957× | 39.74 | 3.950 / 4.218 | 5.047 / 5.906 |
| pwph_mx.uha | x | 406,505 | 86,391 | 92.725 / 60.654 | +34.6% | 1.529× | 6.39 | 90.613 / 58.398 | 22.141 / 22.406 |
| single_image_m0.uha | x | 90,054 | 90,129 | 3.565 / 3.921 | -10.0% | 0.909× | 21.90 | 1.996 / 2.361 | 5.016 / 5.859 |
| single_image_m1.uha | x | 90,054 | 3,488 | 6.742 / 6.756 | -0.2% | 0.998× | 12.71 | 5.003 / 5.165 | 5.000 / 5.891 |
| single_image_m2.uha | x | 90,054 | 3,488 | 6.724 / 6.832 | -1.6% | 0.984× | 12.57 | 5.058 / 5.189 | 5.000 / 5.891 |
| single_image_m3.uha | x | 90,054 | 3,488 | 6.664 / 6.969 | -4.6% | 0.956× | 12.32 | 5.002 / 5.159 | 5.000 / 5.891 |
| single_image_mx.uha | x | 90,054 | 3,475 | 29.188 / 19.487 | +33.2% | 1.498× | 4.41 | 27.120 / 17.448 | 21.375 / 21.344 |
| single_image_mz.uha | x | 90,054 | 181 | 3.868 / 4.210 | -8.8% | 0.919× | 20.40 | 2.179 / 2.553 | 5.297 / 5.797 |
| single_one_m0.uha | x | 1 | 73 | 3.683 / 4.071 | -10.5% | 0.905× | 0.00 | 1.913 / 2.326 | 4.906 / 5.750 |
| single_one_m1.uha | x | 1 | 78 | 3.744 / 4.112 | -9.8% | 0.911× | 0.00 | 2.033 / 2.464 | 4.969 / 5.844 |
| single_one_m2.uha | x | 1 | 78 | 3.399 / 3.755 | -10.5% | 0.905× | 0.00 | 1.889 / 2.244 | 4.969 / 5.844 |
| single_one_m3.uha | x | 1 | 78 | 3.506 / 3.958 | -12.9% | 0.886× | 0.00 | 1.858 / 2.301 | 4.969 / 5.844 |
| single_one_mr.uha | x | 1 | 73 | 3.265 / 3.824 | -17.1% | 0.854× | 0.00 | 1.799 / 2.247 | 4.906 / 5.750 |
| single_one_mw.uha | x | 1 | 73 | 3.440 / 3.805 | -10.6% | 0.904× | 0.00 | 1.808 / 2.217 | 4.906 / 5.797 |
| single_one_mx.uha | x | 1 | 78 | 4.347 / 5.179 | -19.1% | 0.839× | 0.00 | 2.576 / 3.393 | 14.141 / 20.984 |
| single_one_mz.uha | x | 1 | 78 | 3.586 / 3.928 | -9.5% | 0.913× | 0.00 | 1.952 / 2.354 | 5.062 / 5.781 |
| single_random_m0.uha | x | 50,000 | 50,076 | 3.663 / 4.083 | -11.5% | 0.897× | 11.68 | 1.998 / 2.369 | 4.969 / 5.812 |
| single_random_m1.uha | x | 50,000 | 50,091 | 5.881 / 6.579 | -11.9% | 0.894× | 7.25 | 4.310 / 4.941 | 5.062 / 5.953 |
| single_random_m2.uha | x | 50,000 | 50,091 | 6.071 / 6.623 | -9.1% | 0.917× | 7.20 | 4.366 / 4.952 | 5.062 / 5.953 |
| single_random_m3.uha | x | 50,000 | 50,091 | 6.092 / 6.742 | -10.7% | 0.904× | 7.07 | 4.356 / 4.984 | 5.062 / 5.953 |
| single_random_mr.uha | x | 50,000 | 50,459 | 3.760 / 3.905 | -3.9% | 0.963× | 12.21 | 2.031 / 2.394 | 4.969 / 5.812 |
| single_random_mw.uha | x | 50,000 | 53,371 | 4.067 / 4.420 | -8.7% | 0.920× | 10.79 | 2.348 / 2.707 | 4.984 / 5.844 |
| single_random_mx.uha | x | 50,000 | 50,086 | 29.797 / 14.417 | +51.6% | 2.067× | 3.31 | 27.718 / 12.436 | 20.750 / 21.266 |
| single_random_mz.uha | x | 50,000 | 52,569 | 24.333 / 7.405 | +69.6% | 3.286× | 6.44 | 22.577 / 5.609 | 5.297 / 5.859 |
| single_sound_m0.uha | x | 160,044 | 160,120 | 3.784 / 4.006 | -5.9% | 0.944× | 38.10 | 2.070 / 2.401 | 5.062 / 5.906 |
| single_sound_m1.uha | x | 160,044 | 68,240 | 12.429 / 12.556 | -1.0% | 0.990× | 12.16 | 10.807 / 10.819 | 5.078 / 5.969 |
| single_sound_m2.uha | x | 160,044 | 68,240 | 12.627 / 12.620 | +0.1% | 1.001× | 12.09 | 10.800 / 10.793 | 5.078 / 5.969 |
| single_sound_m3.uha | x | 160,044 | 68,240 | 12.431 / 12.459 | -0.2% | 0.998× | 12.25 | 10.735 / 10.783 | 5.078 / 5.969 |
| single_sound_mx.uha | x | 160,044 | 66,360 | 51.275 / 40.216 | +21.6% | 1.275× | 3.80 | 49.119 / 38.002 | 21.641 / 21.672 |
| single_sound_mz.uha | x | 160,044 | 96,184 | 10.427 / 11.678 | -12.0% | 0.893× | 13.07 | 8.691 / 9.915 | 5.422 / 5.953 |
| single_text_m0.uha | x | 246,461 | 246,534 | 3.835 / 4.132 | -7.7% | 0.928× | 56.88 | 2.122 / 2.501 | 5.172 / 6.016 |
| single_text_m1.uha | x | 246,461 | 34,980 | 6.293 / 6.545 | -4.0% | 0.962× | 35.91 | 4.297 / 4.548 | 5.047 / 5.906 |
| single_text_m2.uha | x | 246,461 | 33,157 | 5.476 / 5.798 | -5.9% | 0.945× | 40.54 | 3.873 / 3.993 | 5.047 / 5.906 |
| single_text_m3.uha | x | 246,461 | 31,119 | 5.425 / 5.433 | -0.2% | 0.998× | 43.26 | 3.675 / 3.795 | 5.031 / 5.891 |
| single_text_mr.uha | x | 246,461 | 246,534 | 3.972 / 4.228 | -6.4% | 0.939× | 55.59 | 2.203 / 2.534 | 5.172 / 6.016 |
| single_text_mw.uha | x | 246,461 | 38,006 | 4.578 / 5.028 | -9.8% | 0.910× | 46.74 | 2.881 / 3.385 | 4.984 / 5.844 |
| single_text_mx.uha | x | 246,461 | 20,105 | 45.018 / 24.681 | +45.2% | 1.824× | 9.52 | 43.072 / 22.570 | 15.828 / 21.797 |
| single_text_mz.uha | x | 246,461 | 26,591 | 7.506 / 8.050 | -7.2% | 0.932× | 29.20 | 5.206 / 5.789 | 5.453 / 6.078 |
| single_zeros_m0.uha | x | 100,000 | 100,076 | 3.725 / 4.263 | -14.4% | 0.874× | 22.37 | 1.955 / 2.552 | 5.016 / 5.859 |
| single_zeros_m1.uha | x | 100,000 | 91 | 3.866 / 4.287 | -10.9% | 0.902× | 22.24 | 2.122 / 2.494 | 5.000 / 5.859 |
| single_zeros_m2.uha | x | 100,000 | 91 | 3.917 / 4.025 | -2.8% | 0.973× | 23.69 | 2.169 / 2.438 | 5.000 / 5.859 |
| single_zeros_m3.uha | x | 100,000 | 91 | 3.919 / 4.244 | -8.3% | 0.923× | 22.47 | 2.150 / 2.517 | 5.000 / 5.859 |
| single_zeros_mr.uha | x | 100,000 | 86 | 3.801 / 4.193 | -10.3% | 0.906× | 22.74 | 2.058 / 2.461 | 4.906 / 5.750 |
| single_zeros_mw.uha | x | 100,000 | 88 | 3.826 / 4.235 | -10.7% | 0.903× | 22.52 | 2.085 / 2.547 | 4.922 / 5.781 |
| single_zeros_mx.uha | x | 100,000 | 90 | 5.099 / 5.937 | -16.5% | 0.859× | 16.06 | 3.281 / 4.012 | 14.453 / 21.359 |
| single_zeros_mz.uha | x | 100,000 | 90 | 3.944 / 4.275 | -8.4% | 0.923× | 22.31 | 2.155 / 2.551 | 5.328 / 5.797 |

### UHA02 path-limited test-only controls

These `t` rows decode and check CRC without writing extracted files. They do not establish filesystem-extraction performance.

#### Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R02EXE0.UHA | t | 1,754,079 | 1,754,350 | 3.928 / 3.966 | -0.9% | 0.991× | 421.83 | 2.506 / 2.509 | 5.844 / 5.875 |
| R02EXE1.UHA | t | 1,754,079 | 541,818 | 40.434 / 35.667 | +11.8% | 1.134× | 46.90 | 38.940 / 34.216 | 6.898 / 6.938 |
| R02EXE2.UHA | t | 1,754,079 | 540,683 | 40.350 / 35.501 | +12.0% | 1.137× | 47.12 | 38.793 / 34.052 | 6.891 / 6.938 |
| R02EXE3.UHA | t | 1,754,079 | 538,749 | 40.269 / 35.480 | +11.9% | 1.135× | 47.15 | 38.764 / 34.054 | 6.875 / 6.922 |
| R02EXE4.UHA | t | 1,754,079 | 1,689,375 | 5.750 / 5.751 | -0.0% | 1.000× | 290.89 | 4.282 / 4.290 | 5.773 / 5.812 |
| R02EXE5.UHA | t | 1,754,079 | 1,237,408 | 15.200 / 15.073 | +0.8% | 1.008× | 110.98 | 13.714 / 13.609 | 5.469 / 5.500 |
| R02MED0.UHA | t | 519,917 | 520,179 | 3.951 / 3.985 | -0.9% | 0.991× | 124.41 | 2.349 / 2.324 | 3.453 / 3.500 |
| R02MED1.UHA | t | 519,917 | 311,369 | 18.860 / 17.158 | +9.0% | 1.099× | 28.90 | 17.049 / 15.620 | 3.984 / 4.000 |
| R02MED2.UHA | t | 519,917 | 311,357 | 18.435 / 17.165 | +6.9% | 1.074× | 28.89 | 17.024 / 15.664 | 3.977 / 4.000 |
| R02MED3.UHA | t | 519,917 | 311,365 | 18.411 / 16.979 | +7.8% | 1.084× | 29.20 | 16.961 / 15.617 | 3.984 / 4.000 |
| R02MED4.UHA | t | 519,917 | 521,011 | 3.479 / 3.533 | -1.6% | 0.985× | 140.33 | 2.094 / 2.113 | 3.453 / 3.500 |
| R02MED5.UHA | t | 519,917 | 531,669 | 6.171 / 6.127 | +0.7% | 1.007× | 80.92 | 4.712 / 4.608 | 3.602 / 3.641 |

#### Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R02EXE0.UHA | t | 1,754,079 | 1,754,350 | 3.606 / 3.909 | -8.4% | 0.922× | 427.91 | 2.235 / 2.511 | 5.531 / 5.875 |
| R02EXE1.UHA | t | 1,754,079 | 541,818 | 31.599 / 35.605 | -12.7% | 0.887× | 46.98 | 30.116 / 34.096 | 6.359 / 6.938 |
| R02EXE2.UHA | t | 1,754,079 | 540,683 | 31.626 / 35.628 | -12.7% | 0.888× | 46.95 | 30.177 / 34.090 | 6.359 / 6.938 |
| R02EXE3.UHA | t | 1,754,079 | 538,749 | 31.438 / 35.518 | -13.0% | 0.885× | 47.10 | 29.962 / 33.964 | 6.344 / 6.922 |
| R02EXE4.UHA | t | 1,754,079 | 1,689,375 | 5.951 / 5.783 | +2.8% | 1.029× | 289.28 | 4.518 / 4.354 | 5.469 / 5.812 |
| R02EXE5.UHA | t | 1,754,079 | 1,237,408 | 17.469 / 15.152 | +13.3% | 1.153× | 110.41 | 16.080 / 13.700 | 5.219 / 5.500 |
| R02MED0.UHA | t | 519,917 | 520,179 | 3.718 / 4.039 | -8.6% | 0.920× | 122.76 | 2.026 / 2.321 | 3.156 / 3.500 |
| R02MED1.UHA | t | 519,917 | 311,369 | 15.028 / 16.967 | -12.9% | 0.886× | 29.22 | 13.571 / 15.530 | 3.766 / 4.000 |
| R02MED2.UHA | t | 519,917 | 311,357 | 15.110 / 17.127 | -13.3% | 0.882× | 28.95 | 13.671 / 15.697 | 3.766 / 4.000 |
| R02MED3.UHA | t | 519,917 | 311,365 | 15.050 / 17.135 | -13.8% | 0.878× | 28.94 | 13.601 / 15.647 | 3.766 / 4.000 |
| R02MED4.UHA | t | 519,917 | 521,011 | 3.503 / 3.558 | -1.6% | 0.985× | 139.35 | 2.045 / 2.125 | 3.156 / 3.500 |
| R02MED5.UHA | t | 519,917 | 531,669 | 6.977 / 6.134 | +12.1% | 1.137× | 80.83 | 5.527 / 4.653 | 3.359 / 3.641 |

### Existing derived run controls

Six task-3 derived fixtures retain the original 100,000-byte zero file and metadata, with continuing and terminal runs split to expose stable-context batching. Modes 0/1/5 batch; modes 2/3/4 retain scalar updates. These are not original-produced fixtures.

#### Starting Rust

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| run-continuing-mode0.uha | x | 100,000 | 97 | 3.774 / 3.503 | +7.2% | 1.078× | 27.23 | 2.400 / 2.183 | 2.930 / 2.984 |
| run-continuing-mode1.uha | x | 100,000 | 97 | 3.770 / 3.524 | +6.5% | 1.070× | 27.06 | 2.438 / 2.158 | 2.938 / 2.984 |
| run-continuing-mode2.uha | x | 100,000 | 97 | 3.817 / 3.780 | +1.0% | 1.010× | 25.23 | 2.423 / 2.419 | 2.922 / 2.969 |
| run-continuing-mode3.uha | x | 100,000 | 97 | 3.869 / 3.895 | -0.7% | 0.993× | 24.49 | 2.479 / 2.452 | 2.930 / 2.969 |
| run-continuing-mode4.uha | x | 100,000 | 97 | 3.859 / 3.954 | -2.5% | 0.976× | 24.12 | 2.446 / 2.506 | 2.938 / 2.969 |
| run-continuing-mode5.uha | x | 100,000 | 97 | 3.887 / 3.607 | +7.2% | 1.078× | 26.44 | 2.423 / 2.216 | 2.922 / 2.984 |

#### Newer C

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| run-continuing-mode0.uha | x | 100,000 | 97 | 3.239 / 3.618 | -11.7% | 0.895× | 26.36 | 1.891 / 2.224 | 2.484 / 2.984 |
| run-continuing-mode1.uha | x | 100,000 | 97 | 3.482 / 3.638 | -4.5% | 0.957× | 26.22 | 2.066 / 2.219 | 2.484 / 2.984 |
| run-continuing-mode2.uha | x | 100,000 | 97 | 3.474 / 3.905 | -12.4% | 0.890× | 24.42 | 2.044 / 2.477 | 2.484 / 2.969 |
| run-continuing-mode3.uha | x | 100,000 | 97 | 3.438 / 3.830 | -11.4% | 0.898× | 24.90 | 2.024 / 2.454 | 2.484 / 2.969 |
| run-continuing-mode4.uha | x | 100,000 | 97 | 3.394 / 3.801 | -12.0% | 0.893× | 25.09 | 2.017 / 2.401 | 2.484 / 2.969 |
| run-continuing-mode5.uha | x | 100,000 | 97 | 3.345 / 3.698 | -10.5% | 0.905× | 25.79 | 1.935 / 2.301 | 2.484 / 2.984 |

## Confirmations and adverse results

The confirmation rule was saved before primary timing. It repeats named final-gain,
known-cost and unchanged controls; every modern case with both elapsed and CPU regression
above 3%; tiny elapsed outliers above 8%; two largest matching legacy CPU regressions per
version; and named retained legacy paths. Selection and reasons are pinned before repeats.
All primary measurements remain visible; repeats do not replace or erase them.

| Workload | Operation | Primary wall change | Repeat wall change | Primary CPU change | Repeat CPU change |
| --- | --- | --- | --- | --- | --- |
| standard/mz | compress | -1.47% | -1.51% | -1.47% | -1.44% |
| standard/mz | extract | -1.32% | -1.18% | -1.01% | -1.17% |
| standard/mx | compress | +0.61% | +0.58% | +0.62% | +0.57% |
| standard/mx | extract | -0.10% | +0.25% | -0.14% | +0.26% |
| standard/m1 | compress | -8.44% | -7.82% | -8.45% | -7.84% |
| standard/m2 | compress | -6.79% | -6.58% | -6.78% | -6.60% |
| standard/m3 | compress | -6.50% | -6.38% | -6.50% | -6.39% |
| standard/m3-32m-mozilla | compress | -3.97% | -3.90% | -3.96% | -3.89% |
| standard/m3-32m-mozilla | extract | -0.44% | +0.66% | +0.26% | +0.56% |
| rle/mr-runs | compress | -31.30% | -31.07% | -35.32% | -34.89% |
| rle/mr-escapes | compress | -9.91% | -9.03% | -7.80% | -8.14% |
| rle/mr-short-runs | compress | -11.04% | -12.16% | -12.21% | -13.21% |
| match-lzp/repetitive-large-mz | compress | -29.26% | -29.20% | -31.18% | -30.86% |
| match-lzp/heavy-mz | extract | +3.23% | -0.59% | +3.21% | -0.84% |
| executable/sparse-mz | compress | -28.91% | -30.07% | -33.57% | -34.28% |
| executable/sparse-mz | extract | -35.09% | -33.79% | -41.57% | -41.45% |
| executable/table-mz | extract | -1.27% | +2.33% | +1.24% | +0.54% |
| multimedia/stride3-mz | compress | -24.20% | -24.67% | -26.99% | -28.66% |
| multimedia/stride3-mz | extract | -26.67% | -28.10% | -32.28% | -32.68% |
| multimedia/mixed-media-mz | compress | -12.64% | -11.22% | -13.64% | -14.05% |
| multimedia/mixed-media-mz | extract | -6.32% | -8.24% | -8.63% | -10.32% |
| copy-lzp/period31-mz-off | extract | -15.02% | -14.62% | -19.41% | -19.99% |
| copy-lzp/long-mz-off | extract | -28.30% | -27.48% | -34.68% | -34.44% |
| copy-lzp/wrap-mz-off | extract | -22.49% | -25.22% | -31.47% | -33.13% |
| UHA02/R02EXE1.UHA | x | -10.82% | -10.54% | -11.28% | -11.05% |
| UHA02/R02EXE2.UHA | x | -11.02% | -11.40% | -11.52% | -11.57% |
| UHA02/R02EXE3.UHA | x | -10.84% | -10.70% | -11.37% | -10.85% |
| UHA03/filt_fax_mw.uha | x | -4.00% | -2.61% | -5.50% | -4.11% |
| UHA03/filt_fax_mz.uha | x | -8.78% | -7.67% | -11.45% | -10.35% |
| UHA03/single_one_m0.uha | x | +5.50% | +3.00% | +3.27% | -3.83% |
| UHA04/alz2_md64.uha | x | -5.62% | -5.56% | -5.90% | -6.30% |
| UHA04/filt_fax_mw.uha | x | -3.07% | -4.03% | -3.73% | -5.62% |
| UHA04/filt_fax_mz.uha | x | -15.84% | -13.22% | -17.63% | -15.78% |
| UHA04/lzp_md1.uha | x | -13.12% | -13.09% | -16.01% | -18.32% |
| UHA04/ppm_cant.uha | x | -2.37% | -0.46% | -2.37% | -0.40% |

### Complete confirmation samples summary

All confirmations compare against campaign-start Rust. Positive time reductions favor final Rust.

| Workload | Operation | Input bytes | Archive bytes B / R | Wall ms B / R | Rust time reduction | Throughput ratio | Rust MiB/s | CPU ms B / R | RSS MiB B / R |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| standard/mz | compress | 12,582,912 | 4,559,392 / 4,559,392 | 301.660 / 297.108 | +1.5% | 1.015× | 40.39 | 298.974 / 294.678 | 41.078 / 41.141 |
| standard/mz | extract | 12,582,912 | 4,559,392 | 497.139 / 491.276 | +1.2% | 1.012× | 24.43 | 494.513 / 488.745 | 26.375 / 26.422 |
| standard/mx | compress | 12,582,912 | 3,722,562 / 3,722,562 | 2482.293 / 2496.677 | -0.6% | 0.994× | 4.81 | 2479.276 / 2493.457 | 82.000 / 83.672 |
| standard/mx | extract | 12,582,912 | 3,722,562 | 1966.342 / 1971.263 | -0.3% | 0.998× | 6.09 | 1963.389 / 1968.427 | 54.906 / 54.930 |
| standard/m1 | compress | 12,582,912 | 4,164,105 / 4,164,105 | 1644.898 / 1516.293 | +7.8% | 1.085× | 7.91 | 1641.653 / 1512.947 | 84.969 / 86.711 |
| standard/m2 | compress | 12,582,912 | 4,114,519 / 4,114,519 | 1986.412 / 1855.629 | +6.6% | 1.070× | 6.47 | 1983.521 / 1852.591 | 84.922 / 84.953 |
| standard/m3 | compress | 12,582,912 | 4,089,113 / 4,089,113 | 2318.527 / 2170.661 | +6.4% | 1.068× | 5.53 | 2315.588 / 2167.534 | 72.859 / 72.891 |
| standard/m3-32m-mozilla | compress | 51,220,480 | 14,467,287 / 14,467,287 | 14791.146 / 14214.399 | +3.9% | 1.041× | 3.44 | 14783.033 / 14207.276 | 408.344 / 408.359 |
| standard/m3-32m-mozilla | extract | 51,220,480 | 14,467,287 | 1158.707 / 1166.387 | -0.7% | 0.993× | 41.88 | 1155.160 / 1161.582 | 100.781 / 100.844 |
| rle/mr-runs | compress | 16,777,216 | 1,356 / 1,356 | 19.295 / 13.299 | +31.1% | 1.451× | 1203.09 | 16.869 / 10.983 | 37.984 / 38.031 |
| rle/mr-escapes | compress | 16,777,216 | 33,554,506 / 33,554,506 | 61.651 / 56.086 | +9.0% | 1.099× | 285.28 | 56.627 / 52.015 | 69.984 / 70.031 |
| rle/mr-short-runs | compress | 16,777,216 | 12,582,989 / 12,582,989 | 32.045 / 28.147 | +12.2% | 1.138× | 568.45 | 28.738 / 24.940 | 49.984 / 50.031 |
| match-lzp/repetitive-large-mz | compress | 14,680,064 | 955 / 955 | 34.405 / 24.361 | +29.2% | 1.412× | 574.70 | 31.921 / 22.072 | 37.969 / 38.031 |
| match-lzp/heavy-mz | extract | 1,048,577 | 527,068 | 58.511 / 58.164 | +0.6% | 1.006× | 17.19 | 56.270 / 55.797 | 8.969 / 9.031 |
| executable/sparse-mz | compress | 4,194,304 | 2,475 / 2,475 | 14.626 / 10.228 | +30.1% | 1.430× | 391.07 | 12.725 / 8.363 | 17.969 / 18.016 |
| executable/sparse-mz | extract | 4,194,304 | 2,475 | 12.120 / 8.025 | +33.8% | 1.510× | 498.45 | 10.254 / 6.004 | 13.969 / 14.031 |
| executable/table-mz | extract | 1,048,576 | 184 | 8.293 / 8.486 | -2.3% | 0.977× | 117.84 | 6.577 / 6.613 | 8.438 / 8.500 |
| multimedia/stride3-mz | compress | 2,097,155 | 9,287 / 9,287 | 11.873 / 8.944 | +24.7% | 1.328× | 223.62 | 10.053 / 7.172 | 14.031 / 14.078 |
| multimedia/stride3-mz | extract | 2,097,155 | 9,287 | 11.351 / 8.161 | +28.1% | 1.391× | 245.07 | 9.188 / 6.185 | 11.984 / 12.047 |
| multimedia/mixed-media-mz | compress | 1,310,720 | 52,752 / 52,752 | 13.235 / 11.750 | +11.2% | 1.126× | 106.38 | 11.448 / 9.839 | 10.688 / 10.727 |
| multimedia/mixed-media-mz | extract | 1,310,720 | 52,752 | 16.212 / 14.877 | +8.2% | 1.090× | 84.02 | 14.447 / 12.957 | 8.766 / 8.828 |
| copy-lzp/period31-mz-off | extract | 2,097,152 | 268 | 7.508 / 6.411 | +14.6% | 1.171× | 311.97 | 5.676 / 4.542 | 11.453 / 11.516 |
| copy-lzp/long-mz-off | extract | 4,194,304 | 3,272 | 10.953 / 7.943 | +27.5% | 1.379× | 503.59 | 8.977 / 5.886 | 13.969 / 14.031 |
| copy-lzp/wrap-mz-off | extract | 3,145,728 | 418 | 8.655 / 6.473 | +25.2% | 1.337× | 463.47 | 6.808 / 4.553 | 8.938 / 9.000 |
| R02EXE1.UHA | x | 1,754,079 | 541,818 | 43.433 / 38.855 | +10.5% | 1.118× | 43.05 | 41.492 / 36.908 | 6.953 / 7.008 |
| R02EXE2.UHA | x | 1,754,079 | 540,683 | 43.582 / 38.612 | +11.4% | 1.129× | 43.32 | 41.642 / 36.823 | 6.953 / 7.000 |
| R02EXE3.UHA | x | 1,754,079 | 538,749 | 43.534 / 38.876 | +10.7% | 1.120× | 43.03 | 41.484 / 36.983 | 6.938 / 7.000 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.647 / 8.422 | +2.6% | 1.027× | 116.23 | 6.783 / 6.505 | 6.016 / 6.062 |
| filt_fax_mz.uha | x | 1,026,431 | 67,017 | 13.299 / 12.279 | +7.7% | 1.083× | 79.72 | 11.493 / 10.303 | 7.500 / 7.547 |
| single_one_m0.uha | x | 1 | 73 | 4.255 / 4.382 | -3.0% | 0.971× | 0.00 | 2.490 / 2.395 | 5.875 / 5.922 |
| alz2_md64.uha | x | 742,589 | 221,765 | 23.119 / 21.835 | +5.6% | 1.059× | 32.43 | 21.336 / 19.992 | 6.234 / 6.109 |
| filt_fax_mw.uha | x | 1,026,431 | 85,817 | 8.560 / 8.215 | +4.0% | 1.042× | 119.16 | 6.735 / 6.357 | 5.984 / 5.891 |
| filt_fax_mz.uha | x | 1,026,431 | 66,788 | 14.101 / 12.236 | +13.2% | 1.152× | 80.00 | 12.195 / 10.271 | 9.836 / 9.562 |
| lzp_md1.uha | x | 246,461 | 34,066 | 9.839 / 8.551 | +13.1% | 1.151× | 27.49 | 8.176 / 6.678 | 5.938 / 5.844 |
| ppm_cant.uha | x | 2,810,784 | 376,846 | 273.306 / 272.049 | +0.5% | 1.005× | 9.85 | 270.563 / 269.485 | 30.828 / 30.891 |

## Review of every experiment

These are task decisions, with detailed isolated measurements linked. Their percentages
must not be compounded into a campaign speedup. Final results above measure the combined
implementation directly. Rejected candidates and negative/inconclusive results remain in
their original evidence. Many accepted changes remove scalar work or improve layout;
compiler-generated NEON does not explain every gain.

| Task | Outcome | Mechanism / evidence |
| --- | --- | --- |
| 1 | retained | PPM excluded-mass cost only ([report](legacy-neon-01.md)) |
| 2 | retained | UHA02 buffered arithmetic input ([report](legacy-neon-02.md)) |
| 3 | retained | UHA02 stable-context repeated updates ([report](legacy-neon-03.md)) |
| 4 | retained | UHA04 LZP16 suffix groups ([report](legacy-neon-04.md)) |
| 5 | retained | Legacy ALZ initialized plain-copy expansion ([report](legacy-neon-05.md)) |
| 6 | infrastructure | Safe auto-vectorization probes only ([report](legacy-neon-06.md)) |
| 7 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-07.md)) |
| 8 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-08.md)) |
| 9 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-09.md)) |
| 10 | retained | UHA02/03 widened rounded rescale ([report](legacy-neon-10.md)) |
| 11 | retained | Modern ALZ direct encoder totals ([report](legacy-neon-11.md)) |
| 12 | retained | UHA03/04 LZP fused fallback rows ([report](legacy-neon-12.md)) |
| 13 | retained | Legacy LZP detached reductions and ALZ scalar block search ([report](legacy-neon-13.md)) |
| 14 | retained | ALZ bounded16 comparison after firstword ([report](legacy-neon-14.md)) |
| 15 | retained | LZP guarded word comparisons ([report](legacy-neon-15.md)) |
| 16 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-16.md)) |
| 17 | retained | RLE guarded word run counting ([report](legacy-neon-17.md)) |
| 18 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-18.md)) |
| 19 | retained | Modern executable marker word scanning ([report](legacy-neon-19.md)) |
| 20 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-20.md)) |
| 21 | retained | Forward media strides1/2/3 ([report](legacy-neon-21.md)) |
| 22 | retained | Inverse media stride3 ([report](legacy-neon-22.md)) |
| 23 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-23.md)) |
| 24 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-24.md)) |
| 25 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-25.md)) |
| 26 | retained | Scalar batched fax transpose ([report](legacy-neon-26.md)) |
| 27 | retained | Modern LZP initialized library spans and output batching ([report](legacy-neon-27.md)) |
| 28 | rejected | Production restored; tests/evidence retained ([report](legacy-neon-28.md)) |

## Reproduction and resumption

Raw artifacts are under `build/legacy-neon-29-final/` in this worktree; historical
artifacts remain in their original directories. `RESUME.md`, the initial full-source
archive, source/build manifests, per-command logs and per-comparison JSON preserve
completed work. Every timing child is saved before the next starts, including both warmups
and measured samples. Logs and executables are hash-pinned. The serial driver uses a lock
to prevent simultaneous benchmark drivers. Retain all directories when resuming.

The structured evidence embeds the runner sources and exact commands/absolute input
paths. The historical frozen bundle and corpus are required; a fresh checkout alone does
not supply those local reference binaries and inputs. Restore their pinned identities
before replaying, rather than rebuilding a different reference and reusing old timings.

From the worktree root, after verifying the recorded drivers are no longer running:

```sh
python3 build/legacy-neon-29-final/validate.py
python3 build/legacy-neon-29-final/validate-probes.py
python3 build/legacy-neon-29-final/modern.py preflight
python3 build/legacy-neon-29-final/legacy.py preflight
python3 build/legacy-neon-29-final/source-review.py
python3 build/legacy-neon-29-final/run-benchmarks.py
python3 build/legacy-neon-29-final/confirm.py
```

Completed validation and measured samples resume from verified checkpoints. Never overlap
timing with builds, tests, profiling or another timing driver. The full 731 parity replay
keeps completed cases in immutable segments; it does not restart completed cases.
No source changes or new experiments belong in task 30: update README and documentation
from these final measurements, verify tables/links, and commit that task separately.
