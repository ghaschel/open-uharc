# Codec performance task 4: ALZ models and state

Date: 2026-11-24. **Complete: retain bounded density storage; reject fixed-size histogram views.**

The encoder now keeps density costs for the most recently selected block, at most **19,200 `u32` entries (75 KiB)**, instead of four bytes for every input byte. The final measurements below establish a memory reduction; this task does not claim a general speedup. All selected normalized archives and extracted content remain identical. The production change is confined to `shared/alz/live.rs` and the corresponding read in `shared/alz/parser.rs`.

**Accepted tradeoff:** peak creation memory falls 32–39%, while normal-mode creation takes about 3% more time in both eight-pair comparisons with previous Rust. This is retained as a memory improvement, with that time cost explicit.

## Paired measurements and decision

Both final comparisons use eight alternating measured pairs plus excluded warmups, independently timing creation and extraction. The mixed workload consists of twelve one-MiB Silesia prefixes; the large workload is all 51,220,480 Mozilla bytes with a 32-MiB dictionary. No controlled build, test, profile, parity replay or other benchmark overlapped timing. Positive time changes mean more time. These are local macOS ARM64 results; warm caches, uncontrolled host activity and frequency variation remain limitations.

Against the immediately preceding Rust implementation (task 2, unchanged by task 3):

| Workload | Baseline creation (s) | Candidate creation (s) | Wall change | CPU change | Extraction wall change |
| --- | ---: | ---: | ---: | ---: | ---: |
| ALZ fast | 2.1174 | 2.0942 | -1.1% | -1.1% | -1.6% |
| ALZ normal | 2.5515 | 2.6273 | +3.0% | +2.7% | -0.4% |
| ALZ best | 2.9645 | 2.7774 | -6.3% | -6.3% | -1.4% |
| ALZ best, full Mozilla / 32 MiB | 18.8407 | 19.1110 | +1.4% | +1.5% | +0.2% |

Against the frozen C executable, in a separate run:

| Workload | Baseline creation (s) | Candidate creation (s) | Wall change | CPU change | Extraction wall change |
| --- | ---: | ---: | ---: | ---: | ---: |
| ALZ fast | 2.2654 | 2.0029 | -11.6% | -11.6% | -9.6% |
| ALZ normal | 2.5672 | 2.4860 | -3.2% | -3.3% | -11.4% |
| ALZ best | 2.7601 | 2.5432 | -7.9% | -7.9% | -10.8% |
| ALZ best, full Mozilla / 32 MiB | 17.7677 | 17.6236 | -0.8% | -0.8% | -11.5% |

| Workload | Previous Rust → candidate peak RSS (MiB) | Reduction | C → candidate peak RSS (MiB) | Identical archive bytes |
| --- | ---: | ---: | ---: | ---: |
| ALZ fast | 132.92 → 84.95 | 36.1% | 140.50 → 86.65 | 4,164,105 |
| ALZ normal | 133.69 → 85.60 | 36.0% | 141.91 → 85.59 | 4,114,519 |
| ALZ best | 123.17 → 74.99 | 39.1% | 126.83 → 73.54 | 4,089,113 |
| ALZ best, full Mozilla / 32 MiB | 603.66 → 408.37 | 32.4% | 619.59 → 408.31 | 14,467,287 |

The normal-mode slowdown was investigated with a separate eight-pair repeat against the same preceding Rust executable. Creation medians were **2.2522 → 2.3170 seconds (+2.9% wall, +2.9% CPU)**; peak RSS fell **133.60 → 86.82 MiB (35.0%)**, and extraction changed −0.1%. This adds 36 verified child runs including warmups. The first run's +3.0% result remains in the main table; the repeat does not replace it.

Individual pairs vary substantially: the candidate took less time in five of eight original normal-mode pairs and four of eight repeat pairs, despite the higher candidate median in both runs. Thus the data do not establish a precise universal 3% penalty, but the repeated median cost is sufficient to record a tradeoff rather than dismiss it. Retaining it is justified by the much larger 35–36% normal-mode peak-memory reduction and the proven removal of input-sized state. Fast/full-Mozilla changes around 1–2% remain provisional. Best mode improved 6.3% in the final Rust comparison, but its two-pair screen went the other direction; no general speedup is claimed from this task.

The C comparison includes prior Rust work. In particular, this task changes no decoder code, so extraction differences against C are not gains caused by the density change. The [JSON evidence](codec-performance-04.json) retains all samples, ranges, CPU measurements, peak RSS, warmups, effective flags, commands and hashes. Small changes around 1–2% are provisional, and medians from the two separately timed campaigns should not be mixed to manufacture a comparison.

The bounded buffer saves 47.93 MiB of density allocation for the mixed input and 195.32 MiB for full Mozilla. Process peak RSS includes the rest of the codec and allocator behavior, so it need not exactly equal that calculation. The new maximum concerns this buffer only, not total operation memory. Allocations remain private to each operation.

## Why the lifetime reduction is valid

`Parser::accept` receives the base and length of the most recent completed `Live::select`. Its dictionary-relative offset is unchanged. A density read occurs only when `offset < key <= block_len`, so every read belongs to that selected block. Every selection copies the complete selected range from the existing costs workspace. All five writes now begin at density offset zero, and the reader uses the corresponding block-local slice. Selection length never exceeds 19,200 or the input length.

Matches may skip beyond the selection boundary. The old selected block must remain available until an actual new selection occurs, even after such a skip; this implementation preserves that lifetime. Task-3 diagnostics observed no reads outside the latest selected block, and the parser guards establish the bound independently of those measured inputs.

The separate simulation costs workspace, every copy/fallback order, wrapping sum, integer division, class score, model update and reset remain unchanged. In particular, failed simulations can leave partial costs and fallback arithmetic can wrap; swapping buffers or eliminating those copies would require another proof. This task makes neither change.

## Profile and rejected experiment

An isolated copy of the starting core timed eight payload operations, with one warmup and one measured sample each. All **16 outputs** matched independent C payloads or prepared input. The following diagnostic averages include both calls; they are not paired production speed measurements:

| Stage, milliseconds per encode | Fast | Normal | Best | Full Mozilla |
| --- | ---: | ---: | ---: | ---: |
| Density/classifier preparation | 1.726 | 0.519 | 0.471 | 9.039 |
| Five-transform histogram | 96.836 | 97.638 | 98.067 | 414.242 |
| Frequency-row copies (nested) | 18.775 | 17.279 | 18.363 | 96.312 |
| Literal simulations (inclusive) | 171.965 | 236.388 | 238.993 | 958.219 |
| Multimedia simulations (inclusive) | 46.698 | 47.063 | 46.705 | 83.638 |
| Selection total (inclusive) | 316.673 | 382.239 | 384.934 | 1466.999 |
| Byte-model preparation | 0.043 | 0.053 | 0.043 | 0.049 |
| Byte-model rebuild (inclusive) | 0.727 | 0.771 | 0.871 | 0.000 |
| Byte-model rescale | 9.165 | 10.349 | 10.496 | 82.668 |
| Codec preparation (inclusive) | 0.218 | 0.104 | 0.112 | 0.440 |

The spans overlap: row copies run inside literal/multimedia simulations, which run inside selection; byte-model preparation runs inside codec preparation, and rescale can run inside rebuild. **Do not add nested times.** Every call was timed, making clock overhead material for short rescale calls. Histogram and simulation work counters describe offered lengths and can include unprocessed tails after early exits; rebuild work records declared capacity, not exact rows touched.

The current archive codec uses 1,056 fixed indexed byte-model rows, totaling 1,089,792 bytes on this host. Copy simulations moved about 0.93 million 256-frequency rows per mixed encode and 3.71 million on full Mozilla. Model rescaling occurred 57,008 / 64,851 / 64,842 / 504,004 times per encode, with matching decode counts; rebuild occurred eleven times per mixed operation and zero on full Mozilla. Exported `DeltaArena`, `LiteralArena` and `ArenaStorage` helpers are not called on the current archive codec path. Per-index arena access was not separately timed, and unused APIs were left unchanged.

The first bounded-storage screen used two pairs on all four workloads. Creation changed +3.0%, −2.6%, +4.1% and +2.1%, with substantial sample variation; it was used to choose the final eight-pair memory/time investigation, not to claim speed.

A separate trial borrowed the five existing histogram/buffer/mirror rows as fixed-size array views without changing their representation or update order. Its two-pair screen suggested an 8.5% full-Mozilla improvement, but one unusually slow baseline sample drove that result. An eight-pair confirmation measured **16.5213 → 16.5616 seconds (+0.24%)** against the bounded-storage version. The apparent gain did not reproduce, so the extra histogram change was removed. Both screens and the confirmation, including rejected sources, remain in the evidence.

## Correctness and validation scope

- Two new tests verify bounded storage and complete clearing across reuse, and translated selected costs at nonzero input offsets across short/block-boundary lengths, multimedia settings and levels 1/3. Both failed against the original storage representation and passed after the change; they assert new storage contracts, not a previously broken archive format.
- The selected source passes **20 checks in debug and 20 in release**: the two new tests; existing ALZ encoding, decoding and state tests; the plan's member-priority helper (PPM); and engine operation isolation. Coverage includes independent payloads, reset/reuse, interleaving, concurrency and reentrant progress callbacks.
- **290 selected frozen ALZ cases pass**: 143 expanded cases, 104 gate cases and 43 corpus cases, including all ALZ levels, dictionaries, multimedia, match-disabled, encrypted, solid/member/tail boundaries and full Mozilla/Samba/ZIP witnesses. The replay contains **580 Rust test/extract checks** against frozen C and candidate archives; this is not a C-decoder cross-run. The other 441 frozen cases were not rerun for this local ALZ encoder change.
- Every benchmark archive has equal normalized bytes and every extraction matches pinned input. The two final four-workload comparisons verify 288 child runs including warmups; screens and histogram confirmation are retained separately. Normalization remains limited to creation date/time and its dependent header checksum.
- Workspace Clippy with warnings denied, formatting and whitespace checks pass. The restored sources match the retained snapshots and rebuilding reproduces the exact measured CLI hash. No unsafe code, dependencies, compiler flags, workflow configuration or public API changed.

## Identity and reproduction

Branch `perf/codec-throughput` starts at main `9a9606fff37aab08201fc015e123b4d64e3e2734`, with the retained task-2 search change and this task's bounded density change. Host settings are macOS 27.2.1 ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO and one codegen unit. The existing Silesia lock and C binary pins are unchanged.

| Executable | SHA-256 |
| --- | --- |
| Previous Rust | `55551ae6964814c59cd5657aa2255d7728a90277cc083237b1b64b81916a502a` |
| Retained bounded density | `c6dd3e35253a38ec5470fdfbd9423959e350b6ff14cec7a71028f97621d10ba0` |
| Rejected histogram views | `7a5973dceddcdeed4f5390fa1e8de3d941893a06aee958da02e765d336548e89` |
| Frozen C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |

The JSON preserves baseline and candidate source snapshots, the production diff, profiler source/manifest/lockfile, full raw reports, input pins and validation logs. Build ordinary release binaries with `cargo build --release --locked -p uharc-cli -p uharc-dev`. Run `uharc-dev benchmark` separately against the previous Rust and frozen C executables, using `--repetitions 8 --case m1 --case m2 --case m3 --case m3-32m-mozilla` and a fresh output directory. The normal-mode confirmation uses the same executables with `--repetitions 8 --case m2`. Exact paths and the 290-case parity command are retained in the evidence. Restoring a source snapshot requires fresh modification times (or a fresh target directory), followed by checking the rebuilt binary hash.

No commit, push, release or hosted workflow was performed. GitHub Actions remain disabled. **Task 5 is next: ALZ decoding.**
