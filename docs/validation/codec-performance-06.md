# Codec performance task 6: LZP

Date: 2026-11-24. **Complete: retain contiguous escape sums in the encoder; retain the original decoder.**

The encoder now sums the eligible frequencies above and below the current symbol in two contiguous ranges. This removes a per-frequency symbol comparison without constructing a temporary weight table. Probability values, exclusions, adaptive update order, existing Fenwick queries and wire ordering remain unchanged. No allocation, frequency cache or unsafe code is introduced.

## Confirmed measurements

Eight alternating pairs, with one excluded warmup per binary and operation:

| Comparison | Operation | Baseline → retained Rust (s) | Wall change | CPU change | Peak RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: |
| Previous Rust | Creation | 0.4093 → 0.3182 | -22.25% | -22.44% | 41.11 → 41.11 |
| Previous Rust | Extraction | 0.5354 → 0.5197 | -2.92% | -2.75% | 26.42 → 26.41 |
| Frozen C | Creation | 0.4763 → 0.3072 | -35.50% | -35.71% | 44.98 → 41.11 |
| Frozen C | Extraction | 0.4906 → 0.5051 | +2.96% | +3.21% | 25.98 → 26.41 |

Creation takes **22.3% less time than preceding Rust** and **35.5% less than frozen C** on this mixed workload; all eight creation pairs favor the candidate in both comparisons. Creation RSS is unchanged versus Rust and about 8.6% below C. The existing Fenwick prefix-query improvement was present in the baseline, so these creation gains are additional to it.

There is **no retained decoder optimization**. Its Rust/Rust control measured 2.9% less time, but the fresh C comparison measured Rust 3.0% slower and roughly 0.43 MiB higher in peak RSS. Code layout and host variation may affect controls; this task does not claim a new extraction improvement or that Rust wins every direction.

All measurements use the twelve one-MiB Silesia prefixes, 12,582,912 bytes total, ordinary portable release builds and warm caches. Wall time, child CPU time and peak RSS are recorded independently; verification runs outside the timed interval. Builds, tests, profiles, parity and other benchmarks were not run concurrently with timing. There was no affinity, cache flush or fsync control. Host activity and frequency variation remain limitations; results do not imply the same percentage on every input or platform.

## Profile and experiment decisions

The isolated baseline profiler verifies the frozen-C payload in both directions. Counts below are per pass; the raw report includes a warmup and one measured pass:

| Work | Count |
| --- | ---: |
| Candidate lookups | 7,035,719 |
| Candidate hits / misses | 5,772,692 / 1,263,027 |
| Accepted matches / copied bytes | 866,720 / 6,413,913 |
| Literal symbols | 6,168,999 |
| Common literals / escaped literals | 5,860,910 / 308,089 |
| Encoder common-prefix tree entries | 27,724,797 |
| Escape frequency entries, each direction | 78,870,784 |
| Decoder common-tree steps | 46,887,280 |
| Decoder final escape-block search entries | 2,587,246 |
| Model rescales | 22,023 |

Escapes are only 5.0% of literals but inspect all 256 frequencies. Match lengths average 7.4 bytes; 4,535 matches overlap and 3,403 have distance one. No dictionary-edge match wraps occur on this particular mixed input; frozen fixtures separately cover wrap. These findings prioritize escape calculations over a bulk-history-copy trial. The history, candidate layout and model ownership were left unchanged.

Timers sample every 1,024th call, except preparation/rescaling/reset. Tiny spans approach clock resolution, nested spans overlap, and probes perturb their parents. Raw inclusive spans are diagnostic evidence, not exclusive CPU percentages. Retained speed claims come from uninstrumented CLI measurements.

| Trial | Creation screen | Extraction screen | Decision |
| --- | ---: | ---: | --- |
| Encoder: materialize masked weights, then sum | +2.04% | -2.36% | Reject; no useful creation improvement |
| Decoder: materialize weights, then sum blocks | +4.89% | +6.94% | Reject; unfavorable extraction screen |
| Encoder: sum two contiguous ranges directly | -15.37% | -2.46% | Retain after eight-pair confirmation |

Screens use two pairs and are not precise regression estimates. Each trial started from the same baseline; rejected changes are not combined into the retained implementation. The last trial still visits each eligible frequency once; it changes the calculation layout, not the model or symbol choices. The original decoder and shared probability kernels remain intact.

## Correctness and scope

- **98 independent frozen-reference cases pass**: all 91 explicit LZP cases from the pinned manifests, plus seven encrypted-header controls for other compression modes. Selection follows effective mode flags, not only case-name patterns. Cases cover dictionaries, automatic sizing, buffers, filters, encrypted headers/data, member ordering, repetitive/noise input, full Silesia files and solid archives.
- These cases compare 98 normalized archives and execute **196 Rust archive tests and 196 extractions**, covering both C-produced and Rust-produced archives. Normalization follows the existing contract for incidental archive metadata; payload bytes remain exact. The full 731-case campaign replay is reserved for final acceptance.
- **18 focused checks pass in debug and 18 in release**: two LZP model unit tests; three LZP integration tests; the existing member-priority helper check; five archive-writer, five metadata-format and two operation-isolation tests. Existing LZP coverage includes seven frozen payloads, overlap, ring wrap, solid resets, incompressible data, truncation, invalid streams, output guards, concurrency and reuse after errors.
- The new independent linear oracle checks encoder bytes and both decoder interval edges for every eligible symbol, with and without endpoint/interior exclusions, before and after rescaling/reset. It passes on the baseline and all trials; this is contract protection, not a claimed pre-existing failure.
- The five benchmark runs verify **54 normalized archives and 54 extracted trees**, including warmups. All remain **4,559,392 bytes**, normalized SHA-256 `811d64fb4d07091d7f48b4dc20d4b3ce5ab2240ea8b396241aa76adcff10fe09`. The profiler independently verifies four outputs.
- Workspace Clippy with warnings denied, formatting and whitespace checks pass. No dependencies, build flags, public APIs, ring handling or workflow settings changed.

## Identity and reproduction

Branch `perf/codec-throughput` is based on main `9a9606fff37aab08201fc015e123b4d64e3e2734`, preserving prior uncommitted work. Host: macOS 27.2.1 ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO and one codegen unit.

| Executable | SHA-256 |
| --- | --- |
| Preceding Rust | `c6dd3e35253a38ec5470fdfbd9423959e350b6ff14cec7a71028f97621d10ba0` |
| Retained encoder | `78332f83c2cd20f53c04853ae896bedc9516f7ae961b36a209bcafd2279112f9` |
| Rejected encoder masked row | `4c9f10dea0499897224f92cbe17e76021eee75ee697dfa70b00aa55965d72fc3` |
| Rejected decoder masked row | `fce53647ed6fe9721666b1237e8e2441647e2ac9bab72459253bb296883d3c56` |
| Frozen C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |

The [JSON evidence](codec-performance-06.json) preserves baseline and trial sources, profiler sources/manifests/lockfile, all timing samples and commands, input/archive identities, explicit parity selection and full results, and validation logs. Build ordinary CLIs with `cargo build --release --locked -p uharc-cli`; use the existing `uharc-dev benchmark` with `--case mz --repetitions 8`. Exact paths and profiler reproduction commands are in the JSON. Restore files with fresh modification times and verify executable hashes to avoid stale Cargo artifacts.

No commit, push, release or hosted workflow was performed. GitHub Actions remain disabled. **Task 7 is next: PPM prediction and model maintenance.**
