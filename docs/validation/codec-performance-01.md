# Codec performance task 1: baseline and profiling

Date: 2026-11-24. **Complete.** This establishes the next performance baseline; production codecs, engine, CLI, Cargo settings and GitHub workflow files are unchanged.

The fresh Rust CLI has the same SHA-256 as the previously accepted step 6 executable. The new work is an expanded diagnostic tool, independent preparation fixtures, isolated stage instrumentation and reproducible evidence. GitHub Actions remain disabled; no hosted workflow, push or release was invoked.

## Baseline comparison

Nine workloads completed with eight alternating C/Rust measured pairs and one excluded warmup per executable and operation: **324 child runs**, including warmups. All normalized archives and sizes match, and every extracted tree matches independently hashed inputs. Only the established creation timestamp/header-checksum normalization is allowed.

The first eight workloads use twelve one-MiB Silesia prefixes. The last uses all 51,220,480 Mozilla bytes and a 32-MiB dictionary. Negative time changes mean less time, not a percentage increase in throughput. These are results for this host/run, not universal rankings.

| Mode | C creation s | Rust creation s | Time change | C extraction s | Rust extraction s | Time change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| STORE | 0.01340 | 0.01294 | -3.4% | 0.01442 | 0.01549 | +7.4% |
| RLE | 0.03996 | 0.03976 | -0.5% | 0.02078 | 0.01753 | -15.6% |
| LZ78 | 0.33532 | 0.34187 | +2.0% | 0.12584 | 0.12537 | -0.4% |
| LZP | 0.53015 | 0.40893 | -22.9% | 0.52338 | 0.51967 | -0.7% |
| PPM | 5.99326 | 3.39008 | -43.4% | 2.55954 | 2.56794 | +0.3% |
| ALZ fast | 2.30555 | 2.24288 | -2.7% | 0.41620 | 0.37304 | -10.4% |
| ALZ normal | 2.77816 | 2.70230 | -2.7% | 0.41235 | 0.36219 | -12.2% |
| ALZ best | 3.04343 | 3.19977 | +5.1% | 0.40769 | 0.37053 | -9.1% |
| ALZ best, full Mozilla / 32 MiB | 20.38489 | 21.34757 | +4.7% | 1.36883 | 1.20517 | -12.0% |

ALZ best creation remains the clearest codec target: +5.1% time on mixed input and +4.7% on full Mozilla. ALZ fast/normal creation is modestly ahead of C, and ALZ extraction takes 9–12% less time. LZP/PPM creation retains substantial advantages. RLE creation and LZ78/LZP/PPM extraction are near parity in this run; their small differences do not establish consistent wins or regressions. LZ78 creation is a modest follow-up candidate (+2.0% wall, +2.6% CPU time).

STORE extraction is +7.4% wall time, about 1.1 ms, on the 12-MiB workload. Its CPU time is +12.5%. Test larger and many-member inputs before attributing that difference to any particular I/O stage; these short process measurements include startup.

| Mode | Creation peak RSS MiB, C → Rust | Extraction peak RSS MiB, C → Rust | Archive bytes, both |
| --- | ---: | ---: | ---: |
| STORE | 42.19 → 30.16 | 29.66 → 30.08 | 12,583,106 |
| RLE | 53.08 → 41.65 | 29.06 → 29.46 | 11,989,041 |
| LZ78 | 41.18 → 35.61 | 23.05 → 23.47 | 5,650,362 |
| LZP | 46.33 → 41.34 | 25.98 → 26.43 | 4,559,392 |
| PPM | 97.72 → 82.01 | 54.51 → 54.91 | 3,722,562 |
| ALZ fast | 139.98 → 133.56 | 25.74 → 26.16 | 4,164,105 |
| ALZ normal | 140.94 → 133.54 | 25.68 → 26.14 | 4,114,519 |
| ALZ best | 128.39 → 120.98 | 25.68 → 26.08 | 4,089,113 |
| ALZ best, full Mozilla / 32 MiB | 619.59 → 606.02 | 100.38 → 100.80 | 14,467,287 |

The [JSON evidence](codec-performance-01.json) contains every wall/CPU/RSS sample, warmup, range, command, input pin and archive hash. RSS is per child, not cumulative. Creation uses less peak memory than C in every measured workload; extraction has a small additional process-memory footprint. These differences belong to the existing implementations, not to this diagnostic-tool change.

## Extended payload coverage

The timing example now supports **16 operations**: encoding and decoding for ALZ 1/2/3, LZP, PPM, LZ78 and RLE on mixed input, plus both directions for full Mozilla ALZ. STORE stays an end-to-end archive measurement. All 16 passed four ordinary release timing samples plus one excluded warmup (**80 independently checked outputs**).

Preparation checks completed report/schema status, distinct known selectors, normalized C archive identity, exact supported benchmark flags, header options, flat/distinct member names, member order, input hashes, sizes and coverage. Full Mozilla uses its own input directory. PPM classifies original members before reversible filtering, as archive creation does; its encoder receives that preserved classification.

Each sample includes fresh codec state, output allocation and state cleanup. File I/O, filter preparation, PPM preclassification, checksums, output verification and returned-buffer deallocation are outside payload timing. These samples measure wall time only. They are diagnostics, not paired C/Rust speedup measurements, and cannot be subtracted from a separately run CLI time to estimate I/O cost.

## Stage findings and next priorities

The new `bench/diagnostics/codec-stages.patch` instruments an isolated copy of core commit `9a9606f`. Normal builds contain no hooks. All 16 instrumented operations matched the same independent outputs, with two samples plus one warmup (**48 checked outputs**). Sixty stage probes cover setup, ALZ search/parsing/classification, model operations, copies, other codecs and range coding.

ALZ search is the strongest finding. The table uses exact work counts per encode and rough inclusive sampled search time relative to the instrumented outer encoder. Search includes tree insertion; those nested timings must not be added together.

| ALZ workload | Tree nodes visited per encode | Rough inclusive search share |
| --- | ---: | ---: |
| alz1-encode | 52,599,060 | ~63% |
| alz2-encode | 83,515,018 | ~64% |
| alz3-encode | 141,537,422 | ~70% |
| alz3-32m-mozilla-encode | 692,163,840 | ~85% |

This supports **task 2 next**: investigate candidate comparison and traversal while preserving visited matches, search depth and tie breaking. Classification (`Live::select`) is another measurable ALZ cost, about 13% of instrumented best-mode encoding on mixed input and 7% on full Mozilla. Eager setup spans are small on these workloads; dynamic model growth and total memory layout need their own review. Literal-cost summation visits 16,231,313 density entries per best-mode mixed encode, but its short sampled calls do not justify claiming a precise time share or immediately adding a full-input prefix array.

| Follow-up | Evidence and direction |
| --- | --- |
| ALZ parsing / models (3–4) | Reprofile after search changes; prioritize measured classification work over speculative setup rewrites. Keep cost-query and memory-layout experiments separate. |
| ALZ decoding (5) | Review literal/model work and plain versus multimedia matches separately. Cheap nested range probes cannot quantify their independent cost. Preserve the existing bulk plain-match path. |
| LZP (6) | Separate history-candidate, match and literal-model paths in both directions. Mixed encoding makes about 6.17 million literal-model calls and 7.04 million history-candidate calls. Encoding is already ahead of C; decoding is near parity. |
| PPM (7) | Encoder selection and shared record/cost work remain candidates. There are about 9.49 million cost evaluations and 8.28 million first-record updates per mixed operation. Decode is near C; profile remaining contexts/maintenance before choosing a replacement. Existing probes do not attribute the whole PPM runtime. |
| LZ78 (8) | About 12.28 million child lookups reject 62.80 million sibling entries per encode; test a lookup-layout hypothesis while preserving dictionary order. Rebuilds are separately timed and occur 136 times per operation here. |
| RLE (9) | About 11.41 million append calls per mixed encode support investigating bulk literal emission. Decoder payload time is already short; retain its existing literal fast path pending contrary evidence. |
| STORE / I/O (10) | Investigate the extraction gap on larger and many-member workloads. No payload kernel is fabricated for STORE. |
| Range / transforms (11–12) | Range calls are numerous but very short; use coarser measurements or generated-code inspection before redesigning them. Filter preparation is recorded separately. CRC/encryption need their own option-specific measurements; the default unencrypted benchmark does not establish their cost. |
| Legacy / build tuning (13–14) | Keep these separate later investigations. This current-mode baseline does not benchmark 0.4 or establish PGO/native-build gains. |

The numbered plan remains intact. Task 2 is the immediate next step; later tasks should refresh their own profile after preceding optimizations rather than assume these relative costs remain fixed.

### Instrumentation limits

Counters include warmups, are reset per case, and retain the raw `[name, calls, work, timed_calls, inclusive_sampled_nanoseconds, interval]` rows. Setup/outer spans are timed every call, hot spans every 1,024 calls, and some classification spans every 64 calls. Periodic sampling can align with codec phases. Work counts are exact within these runs; scaled times are estimates from instrumented code.

Tiny-call timing is visibly distorted: scaled LZ78 child lookup exceeds its enclosing encoder time, and scaled RLE append time is about three times its enclosing encoder time. Those are **invalid cost shares**, not evidence that a subroutine consumes more than the total. An isolated 100,000-sample empty-timer calibration measured a 41-ns median (24.3-ns mean), comparable to or larger than many short sampled spans. No timer correction is subtracted; the JSON flags short spans heuristically and preserves the calibration source/histogram.

Instrumentation also changes inlining and overhead: it makes RLE encoding much slower, while some other instrumented codecs measure faster than the ordinary harness. Neither effect is a production speed change. Inclusive spans overlap, so no rows are summed into a CPU breakdown. The search evidence ranks experiments; only future ordinary release paired measurements can establish an optimization gain.

## Identity, validation and reproduction

- Starting revision: `9a9606fff37aab08201fc015e123b4d64e3e2734` on `perf/codec-throughput`; initial changes were documentation only.
- Rust CLI SHA-256: `34c33cdedf484984044413954e496caca5653760069c9195e9066940fb97e6eb`. A read-only baseline copy is retained at `build/codec-performance-01/baseline/uharc` for future Rust/Rust pairs.
- Frozen C SHA-256: `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000`; source/compiler/flags remain in [baseline.json](../../references/c/baseline.json). The reference executable was not rebuilt or replaced.
- Audit: **741 artifacts / 731 reference cases verified**. All twelve full Silesia members match their independently pinned hashes and sizes. The separate frozen bundle remains intact.
- Host: macOS 27.2.1 ARM64; Rust 1.98.1, LLVM 22.1.8; thin LTO, one codegen unit. CPU-model querying was unavailable in the sandbox, so no newly measured CPU model is asserted.
- **8 focused tests pass in debug and 8 in release.** They cover all codec dispatch families with independent payloads, PPM preparation, full-Mozilla workload routing, and rejecting changed/incomplete inputs. Two tiny preparation archives were generated by the frozen C binary, with provenance under `tests/fixtures/rust-native/codec-timing/`.
- `cargo clippy --locked -p uharc-dev --all-targets -- -D warnings`, workspace formatting and whitespace checks pass. Production source/build/workflow paths have no diff from the baseline.
- The full 731-case codec replay was **not rerun**: production implementation and CLI identity are unchanged. The fresh nine-workload benchmark verifies archive parity/extraction, and new diagnostic directions verify independent payloads. Broader codec replay remains a gate for later production changes.
- Benchmarks, builds/tests and instrumented profiles ran in separate phases. CLI measurements use warm caches with no affinity, cache flush or fsync; uncontrolled host activity and short-process timing remain limitations. No native Windows/Linux runtime result is implied.

Reproduction commands are in the [profiling guide](../../bench/profiling.md) and [developer tooling guide](../../tools/uharc-dev/README.md). The JSON retains exact commands, compiler/binary/corpus identities, raw reports, validation logs, instrumented package lockfile, and complete pinned harness/test/patch source text. Choose new output paths for repeats. Historical patches and validation reports remain unchanged; their guide now reads the historical timing harness from its pinned Git revision.
