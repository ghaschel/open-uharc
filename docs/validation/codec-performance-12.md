# Codec performance task 12: CRC, filters and encryption

Date: 2026-11-25. **Complete: retain multimedia stride specialization.**

The multimedia filter now dispatches once to a loop specialized for its one-, two-, three- or four-byte channel stride. The predictor, packed history, direction changes, header classification and byte order remain unchanged. This gives the compiler a constant divisor, shift and channel bound inside the loop. No allocations, dependencies, unsafe code or new archive format are introduced.

The retained CLI is `f21ef311580c8413acbc2dec17054a93e33dd2c14c289dbb9727ba9cabd8e989`. The preceding Rust baseline is `1062bfb33ea399663c1fb52a589b882bd4e9b7f2d5d83d9db1144f9855257148`. Earlier campaign improvements remain in place. CRC, byte readers, executable/fax filters, encryption, archive serialization and build settings are unchanged.

## Shared-component review

An isolated component harness measures fresh buffers outside filesystem operations. Copies and output hashes are outside timing; each timed sample contains 32 operations on approximately one MiB, except fax (513,216 bytes) and password setup (4,096 keys plus 32-byte application). The single initial diagnostic gives these approximate costs; confirmed improvements are reported separately below.

| Component | Baseline diagnostic | Decision |
| --- | --- | --- |
| CRC update | 0.269 ms/MiB, about 3,720 MiB/s | Keep the existing safe slicing-by-16 IEEE implementation and UHARC final XOR |
| Executable filtering | 0.42–0.44 ms/MiB in either direction, DOS and ordinary executable fixtures | Keep the current bounded scanner and relocation handling |
| Multimedia filtering | 1.04–1.18 ms/MiB across sampled formats/directions | Specialize stride; confirm against previous Rust and C |
| Fax restoration | 0.449 ms per 513,216-byte fixture, including temporary allocation/copy | Keep; legacy end-to-end prioritization belongs to task 13 |
| Cipher application | 0.555 ms/MiB | Keep its sequential table-update stream and section resets |
| Password setup | About 2 microseconds per key plus short application | Keep; negligible in profiled CLI cases |
| Bounded readers | Synthetic byte and word scans about 0.019/0.085 ms/MiB | Keep; synthetic scans do not estimate actual codec parsing cost |

Instrumented baseline CLI profiles use the same five-file, 10 MiB workload as the option comparisons: extended, deterministic bodies from independent C filter fixtures for executable, BMP, mono WAV, stereo WAV and VOC members. Each member is 2 MiB + 3 bytes, deliberately exercising partial frames. This is a synthetic transform-heavy workload, not a representative collection of real applications or recordings.

On filtered LZP, multimedia spans take 22.8% of instrumented creation time and 15.5% of extraction time; CRC takes 4.8%/4.2%, and executable filtering 1.5%/1.2%. Encrypted LZP payloads are highly compressible, so stream encryption takes only about 0.2% of these runs. This does not imply encryption is negligible for STORE or incompressible payloads. PPM uses family 1 and does not invoke this multimedia delta transform, even when `-mm+` is requested. Those runs are controls. Timing spans include timer overhead; CRC inside key setup overlaps the key span, so these are not exclusive additive totals.

## Trials and component confirmation

The constant-stride loop was the first trial. A second trial replaced packed history with per-channel frame processing; a third also specialized the forward/inverse direction. Both improved BMP but slowed mono/VOC forward filtering by roughly 41–47%. Both were rejected. The retained implementation is the simpler first trial, preserving the original predictor loop.

Eight alternating component pairs, each with excluded warmup batches, confirm the following time changes against preceding Rust:

| Fixture | Forward | Inverse |
| --- | ---: | ---: |
| BMP, stride 3 | -23.45% | -12.72% |
| Mono WAV, stride 1 | -2.16% | -44.05% |
| Stereo WAV, stride 4 | -64.61% | -69.84% |
| VOC, stride 1 | -1.59% | -43.81% |

Mono/VOC forward results are near flat; no established gain is claimed for those small differences. Stride 2 is covered by independent equivalence tests but has no separate performance claim. CRC and cipher component timings are effectively unchanged. All compared component outputs match the preceding build; pinned C transform/cipher fixtures provide the independent correctness oracle.

## End-to-end comparisons

Each table row has eight alternating measured pairs and one excluded warmup per executable/operation. Negative percentages mean less time. Fresh C comparisons use the immutable `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` binary. C comparisons describe the complete accepted Rust build, including earlier tasks; they do not attribute the entire difference to this change.

| Workload | Creation vs previous Rust | Extraction vs previous Rust | Creation vs C | Extraction vs C |
| --- | ---: | ---: | ---: | ---: |
| LZP, multimedia off | -0.09% | +0.77% | -42.40% | -22.71% |
| LZP, multimedia on | -6.06% | -10.13% | -41.89% | -25.75% |
| LZP, multimedia + payload encryption | -6.05% | -9.18% | -40.81% | -22.46% |
| LZP, multimedia + payload/header encryption | -13.27% | -10.32% | -41.72% | -23.41% |
| PPM control (`-mm+`, family 1) | -0.36% | +0.28% | -49.24% | -23.18% |
| LZ78, multimedia on | -3.58% | -5.78% | -5.97% | +5.84% |

| Workload | Rust creation baseline → retained (ms) | Rust extraction baseline → retained (ms) | Creation CPU change | Extraction CPU change |
| --- | ---: | ---: | ---: | ---: |
| LZP, multimedia off | 38.97 → 38.93 | 45.83 → 46.18 | -0.13% | +0.66% |
| LZP, multimedia on | 54.00 → 50.72 | 63.39 → 56.97 | -6.30% | -10.90% |
| LZP, multimedia + payload encryption | 56.33 → 52.92 | 59.30 → 53.85 | -6.01% | -9.33% |
| LZP, multimedia + payload/header encryption | 55.37 → 48.03 | 62.01 → 55.61 | -13.47% | -10.62% |
| PPM control (`-mm+`, family 1) | 331.00 → 329.79 | 187.96 → 188.49 | -0.37% | +0.32% |
| LZ78, multimedia on | 145.91 → 140.69 | 98.75 → 93.04 | -3.62% | -5.84% |

Rust still trails C on LZ78 extraction here. Multimedia-off and PPM controls establish no speed improvement from this task. Header encryption does not receive a new algorithm: differences among the encrypted rows include measurement variability, not a separate cipher optimization. Short CLI runs are sensitive to host activity.

No memory reduction is claimed. The Rust comparison reports filtered-LZP creation RSS of 30.80 → 31.83 MiB; the separate C comparison measures retained Rust at 30.80 MiB on that case. Other option cases have near-flat Rust RSS, with full per-operation values and raw samples preserved in JSON. There is no additional heap allocation in the changed loop.

Two-pair all-mode controls on twelve one-MiB Silesia prefixes, plus full Mozilla with a 32 MiB dictionary, are diagnostic screens rather than confirmed speed claims:

| Mode | Creation wall change | Extraction wall change |
| --- | ---: | ---: |
| m0 | +4.95% | +0.02% |
| mr | -12.82% | -6.61% |
| mw | +1.92% | +2.13% |
| mz | +2.73% | -0.61% |
| mx | -1.74% | +5.71% |
| m1 | +3.42% | +0.70% |
| m2 | +1.86% | -0.03% |
| m3 | -4.00% | +1.14% |
| m3-32m-mozilla | +1.66% | +0.42% |

The PPM extraction screen warranted an eight-pair follow-up: creation +0.68%, extraction +0.06% (CPU +0.06%). The initial extraction slowdown did not reproduce; no PPM speed change is established. The raw follow-up is retained separately.

These controls retain unfavorable samples as well as favorable ones. The synthetic multimedia measurements are not generalized to all archives or codecs.

## Compatibility and validation

- All 731 independent C archive cases pass the full modern parity replay, including normalized archive bytes, archive tests and extracted hashes. Candidate and oracle identities remain unchanged.
- 33 focused checks pass in debug and the same number in release: CRC, transforms, legacy basic/models, archive writing/reading, metadata and operation isolation. The legacy suites include 78 independent raw UHARC 0.4 payloads; this is distinct from modern archive parity and does not establish UHA02/UHA03 support.
- New multimedia tests compare an independent per-channel scalar model for strides 1–4, every length 1,024–1,088 plus 4,097/65,539, eight buffer alignments, wrapped byte arithmetic, sign changes, arbitrary inverse input and partial frames. Existing frozen C cases cover executable/PPM swaps, multimedia and fax. Crypto tests cover empty/short/long passwords, empty applications, stream index wraps, arbitrary chunks and section resets.
- These behavioral preservation tests passed before optimization. No pre-existing correctness bug or artificially failing test is claimed.
- Benchmarks validate 360 normalized archives and 360 extracted trees, including warmups. Isolated CLI profiling validates another 30 archive/tree pairs. Component batches verify every output outside timing.
- Workspace Clippy with warnings denied, formatting and whitespace checks pass. Source identities verify prior task changes and the frozen C binary remain intact. GitHub workflows/settings were not changed or dispatched.

## Reproduction and limits

See [raw evidence](codec-performance-12.json) for binary/source/build identities, host/compiler, input hashes, commands, complete per-child wall/CPU/RSS samples, parity results, component/profile data, test logs and reproducible diagnostic sources. Scratch runners live under `build/codec-performance-12/`; their source is embedded in the report so ignored scratch files are not the only record.

Ordinary portable Cargo release, thin LTO, one codegen unit; macOS ARM64. Warm OS caches; no affinity, fsync or cache flushing. No controlled benchmark overlaps builds, tests, profiles, parity or another benchmark. Component timing excludes preparation, hashing and filesystem I/O. Baseline diagnostic profiles are isolated from production sources. The initial invalid `-me-` harness attempt failed before measurement and is excluded; actual recorded `-ed` flags control empty directories only and have no effect on this file-only input. The “plain” row disables multimedia, but family 1 still applies executable filtering.

Task 13 is next: version-specific UHA02, UHA03 and UHA04 compatibility and decoder-family review. UHA02/UHA03 implementation has not started. No commit or push was made.
