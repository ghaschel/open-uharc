# Codec performance task 5: ALZ decoding

Date: 2026-11-24. **Complete: both optimization trials rejected; task-4 production behavior retained.**

Neither removing match-tree iteration counters nor specializing literal lookup without prediction exclusion established a repeatable extraction improvement. Both production changes were removed. The rebuilt CLI exactly matches the task-4 executable. Two focused decoder tests remain: initial zero-distance/output-limit handling, and literal interval boundaries with and without exclusion.

## Measurements and decision

Each trial was measured against the preceding Rust executable, first with two alternating pairs and then with eight. Warmups are excluded. These are end-to-end CLI extraction times from the same pinned C archives. Positive changes mean more time; no averaging across modes is used to conceal regressions.

| Workload | Tree screen (2 pairs) | Tree confirmation (8 pairs) | Literal screen (2 pairs) | Literal confirmation (8 pairs) |
| --- | ---: | ---: | ---: | ---: |
| ALZ fast | +0.32% | +0.16% | +0.92% | +0.87% |
| ALZ normal | -1.42% | -1.65% | -1.97% | -0.73% |
| ALZ best | +2.26% | +0.67% | +0.07% | -0.33% |
| ALZ best, full Mozilla / 32 MiB | -3.12% | +0.09% | +1.67% | -1.36% |

The tree screen's apparent 3.1% full-Mozilla gain disappeared in confirmation. Normal mode improved 1.7%, while other cases were essentially flat or slower. The literal specialization changed direction across runs and its final differences stayed within 1.4%. A two-pair harness control using the **same executable on both sides** varied from −2.1% to +0.7%. That control is not a statistical confidence bound, but reinforces why changes of this scale are insufficient to retain either trial.

The retained result is a justified no-change outcome. The safe plain-match bulk path, per-byte multimedia state updates, iteration bounds and original literal lookup remain in production. No task-5 speed or memory gain is added to previous results.

## Fresh comparison with C

Eight alternating pairs plus one excluded warmup per binary were run against the frozen C executable after restoration:

| Workload | C extraction (s) | Retained Rust (s) | Wall change | CPU change | Peak RSS C → Rust (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| ALZ fast | 0.3882 | 0.3600 | -7.3% | -7.4% | 25.70 → 26.15 |
| ALZ normal | 0.3976 | 0.3515 | -11.6% | -10.9% | 25.66 → 26.11 |
| ALZ best | 0.3900 | 0.3487 | -10.6% | -10.6% | 25.62 → 26.06 |
| ALZ best, full Mozilla / 32 MiB | 1.3594 | 1.2265 | -9.8% | -9.8% | 100.39 → 100.80 |

The retained Rust CLI uses approximately **7–12% less extraction time** than C on these four workloads. That reflects existing improvements, not a benefit of the rejected task-5 experiments. Extraction RSS is slightly higher than C; these figures describe extraction, not the creation-memory reduction from task 4. Compression was not retimed: its executable is unchanged, and the [task-4 report](codec-performance-04.md) remains the latest compression comparison and accepted memory/time tradeoff.

All measurements used the mixed twelve one-MiB Silesia prefixes and full Mozilla (51,220,480 bytes) with a 32-MiB dictionary. They use ordinary portable release CLIs, warm caches, sequential alternating child processes, per-child wall/CPU/peak RSS and verification outside the timed interval. No controlled build, test, profile or other benchmark ran concurrently. No affinity, cache flush or fsync was imposed. Uncontrolled host activity/frequency variation remains a limitation.

## Profiling and hypotheses

An isolated copy of the starting core recorded preparation, token/literal/match models, plain/multimedia copying, output/state updates and range operations separately. A second profile added counts for literal lookup with and without an excluded prediction. Each profile ran four decodes with a warmup and one sample, giving **16 independently verified outputs** in total.

Counts below are per decode; the raw counters include both calls:

| Workload | Literal bytes | Plain match bytes | Multimedia match bytes | Literal-tree lookups without exclusion |
| --- | ---: | ---: | ---: | ---: |
| ALZ fast | 4,276,494 | 7,956,162 | 350,256 | 91.1% |
| ALZ normal | 4,166,146 | 8,068,072 | 348,694 | 91.4% |
| ALZ best | 4,207,601 | 8,022,562 | 352,749 | 91.6% |
| ALZ best, full Mozilla / 32 MiB | 9,901,304 | 39,935,212 | 1,383,964 | 66.2% |

Multimedia matches account for only about 2.7–2.8% of output on these workloads. Plain matches already use contiguous copying; logical overlap affects under 0.4% of mixed output and about 1.4% of full Mozilla. Two plain match spans wrap a dictionary edge on the large workload. This did not justify another copying implementation. Multimedia literals and matches still require predictor transitions for each byte.

Match decoding invokes millions of adaptive range-bit operations (about 6.2–6.4 million on mixed input and 28.1 million on full Mozilla), motivating the first trial. The second profile shows that 91% of mixed-input literal-tree lookups and 66% on full Mozilla have no excluded prediction, motivating a separate simpler traversal. These are proportions of tree lookups, not all literals: raw/fallback paths can bypass that lookup.

The profiler samples every 1,024th call except preparation, which is always timed. Tiny samples frequently approach the 20–40 ns clock floor. Range spans nest inside model spans and their probes perturb the enclosing measurements. **Do not sum inclusive times or extrapolate them into exclusive CPU percentages.** Exact path counts and raw sampled spans are retained in the [JSON evidence](codec-performance-05.json); they do not establish a production speed gain.

**Tree trial.** The immutable short-distance, full-distance and length transitions all terminate within the original iteration limits, even when enumerating both choices at every node. A test verified this before changing the loops. The trial used the terminal node directly instead of an additional iteration counter; probability updates, distance validation, output checks and match copying were unchanged. Its proof test and source are preserved with the rejected trial, not in active code.

**Literal trial.** When no byte was excluded, the trial used a simpler Fenwick-tree traversal without per-node optional-prediction checks. The exclusion path, wrapping arithmetic, interval removal, cost accumulation and model update order were unchanged. The branch frequency was high, but the paired measurements did not demonstrate a useful gain, so the original traversal was restored.

## Correctness and validation scope

- **17 focused checks pass in debug and 17 in release** on the final restored source: one literal-lookup unit test, five ALZ decoder tests, two encoder tests and nine state tests. Existing decoder coverage includes 21 independent frozen payloads spanning all levels, overlap, dictionary wrap, multimedia and solid-member rebuilds, plus truncation, corrupt data, invalid distances, concurrency and reuse after errors.
- The new zero-distance test constructs a stream from explicit wire intervals and a fixed length path. It checks that the initial sentinel expands to 255 zero bytes, a 254-byte output slice rejects before writing, guard bytes survive, and reuse then succeeds. Expected output is not generated by the candidate encoder.
- The new literal test constructs expected intervals linearly from sparse, unit-frequency and near-16-bit-total rows, independently of the literal encoder and Fenwick traversal. It checks both interval edges for every eligible symbol with no exclusion and six excluded-byte choices, including an excluded zero-frequency byte, and verifies that lookup preserves the prediction and frequencies.
- These behavior tests pass on the old implementation as well as the trials. They protect existing contracts; no pre-existing correctness bug or failing-test claim is made. Both rejected variants also pass their 17 focused release checks.
- The six measurement runs verify **288 extracted trees**, including warmups. The isolated Rust harness reuses `uharc-dev`'s measurement, alternating schedule, summary and tree comparison functions. It checks source input trees, archive sizes and normalized hashes before measuring, and binary/archive identities afterward. Additional checks reject odd repetition counts, unknown cases and a tampered archive before creating measurement output.
- Workspace Clippy with warnings denied, formatting and whitespace checks pass. Production source matches the task-4 baseline after excluding the new test module, and rebuilding reproduces its exact executable hash. No unsafe code, dependencies, build flags, APIs, model ownership or workflow settings changed.

No new 290-case archive replay was needed after restoration. The [task-4 replay](codec-performance-04.md) applies to the identical retained executable and remains explicitly historical evidence; this report does not claim those 290 cases were rerun. Fresh focused tests and the extraction comparisons above are this task's validation. A newly retained shared-model change would have required fresh encoder controls and relevant reference replay; neither trial was retained.

## Identity and reproduction

Branch `perf/codec-throughput` is based on main `9a9606fff37aab08201fc015e123b4d64e3e2734`, retaining the uncommitted task-2 and task-4 production improvements. Measurements were made on macOS 27.2.1 ARM64 with Rust 1.98.1 / LLVM 22.1.8, thin LTO and one codegen unit.

| Executable | SHA-256 |
| --- | --- |
| Starting and restored Rust | `c6dd3e35253a38ec5470fdfbd9423959e350b6ff14cec7a71028f97621d10ba0` |
| Rejected tree trial | `3375a3105474d2160c0de3f1c6e3f5051a1a2c1fbe3c3e28e8a0353410d8102c` |
| Rejected literal trial | `c50775b4bd5ed98401ff604bea756b507c60f66990a1f28caa67a003b92fc8a1` |
| Frozen C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |

The JSON contains baseline/trial/restored sources, profiler and extraction-harness sources/manifests/lockfiles, every timing sample, commands, CPU/RSS values, input/archive pins and validation logs. Restore sources with fresh modification times and verify executable hashes after rebuilding.

Build ordinary CLIs with `cargo build --release --locked -p uharc-cli`. Build the preserved isolated Rust harness, then run `alz-extract-bench PINNED_C_BENCH_DIR BASELINE CANDIDATE NEW_OUTPUT 8`; use `2` for screens. Its input directory contains the completed task-4 C benchmark report, immutable C-produced archives and independently verified source inputs. Exact paths and identities are recorded in the evidence. The harness only extracts those existing archives and does not manufacture new expected outputs.

No commit, push, release or hosted workflow was performed. GitHub Actions remain disabled. **Task 6 is next: LZP encoding and decoding.**
