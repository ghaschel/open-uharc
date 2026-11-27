# Codec performance task 3: ALZ parsing and literal costs

Date: 2026-11-24. **Complete: both experiments rejected; task-2 production code retained.**

Two safe, byte-preserving alternatives were tested independently: selected-block prefix sums in the existing density buffer, and skipping match-cost evaluation when lookahead has already deferred a match. Neither screen established a consistent improvement. Both changes were removed; the rebuilt release executable exactly reproduces the task-2 SHA-256.

## Measurements and decision

Each screen used two alternating measured pairs plus one excluded warmup per binary and operation, covering all three ALZ levels on twelve one-MiB Silesia prefixes and full Mozilla (51,220,480 bytes) with a 32-MiB dictionary. Compression and extraction were timed separately, with CPU time and peak RSS. No build, test, profile or other controlled benchmark ran concurrently with timing.

Positive time changes mean slower. These are screening results, not eight-pair acceptance measurements; small changes are inconclusive. They provide no basis for claiming either a new speed gain or a precise general regression.

| Workload | Prefix sums: creation time change | Skip deferred evaluation: creation time change |
| --- | ---: | ---: |
| ALZ fast | +0.8% | +0.1% |
| ALZ normal | -2.5% | -0.5% |
| ALZ best | +0.7% | +0.7% |
| ALZ best, full Mozilla / 32 MiB | +2.4% | +1.8% |

Prefix sums showed a modest normal-mode improvement, but fast and best did not improve and full Mozilla took more time. Skipping deferred evaluation was within 1% on mixed inputs and also took more time on full Mozilla. Neither warranted retention or an eight-pair gain claim. The [JSON evidence](codec-performance-03.json) preserves every sample, range, command, CPU/RSS value and archive hash for both experiments, including extraction controls.

All screened archives have the same sizes and normalized hashes as the independent C archives from task 2. Every extracted tree matches pinned inputs: **96 checked child runs** across the two screens, including warmups. Allowed archive normalization is unchanged: creation time/date and its dependent header checksum only.

Both trials kept allocation sizes unchanged. No memory improvement is claimed; raw RSS variation is retained. Because final production code and the executable are unchanged, no fresh C comparison or full reference replay was run. The [task-2 eight-pair results](codec-performance-02.md) remain the latest accepted C/Rust and Rust/Rust comparisons. No task-3 gain is added to them.

## Profile after the task-2 search optimization

An isolated copy of the task-2 core collected exact work counts and independently checked all four payloads against C. Counts below are per encode; raw counters include one warmup plus one measured encode. Tree search and model updates were unchanged.

| Workload | Match-cost evaluations | Discarded after deferral | Density queries | Mean query length | Cells summed | Cells in selected blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| ALZ fast | 1,171,038 | 15.0% | 1,111,804 | 9.90 | 11,009,332 | 12,491,060 |
| ALZ normal | 1,254,494 | 15.5% | 1,185,045 | 10.01 | 11,861,986 | 12,490,890 |
| ALZ best | 1,851,599 | 16.7% | 1,787,255 | 9.08 | 16,231,313 | 12,486,429 |
| ALZ best, full Mozilla / 32 MiB | 5,106,126 | 22.5% | 4,527,805 | 10.09 | 45,698,380 | 50,552,338 |

Every density query stayed within the most recently selected block. This supports a bounded prefix calculation in that block without another input-sized array. However, queries average only 9–10 entries. Except in mixed best mode, the prefix pass would process more cells than all original queries combined; it also has a serial accumulation dependency. That provides a plausible explanation for the weak screen, rather than proof of a particular instruction-level cause.

Overlap with the previous query was about 2.04, 2.86, 7.17 and 10.03 million cells per encode. Deferral discarded 15–23% of match-cost evaluations and 1.59, 1.77, 2.49 and 8.43 million summed cells. This identified real avoidable work, but reducing its count did not establish an end-to-end speed benefit in this trial.

Cost evaluation was sampled every 1,024 calls; block selection was timed on every call. Sampled acceptance spans were only about 28–34 ns each and include instrumentation overhead. The clock floor measured in task 1 is substantial at that scale. The raw values are preserved, but are not presented as a precise CPU percentage. Whole block-selection spans were about 0.30–0.37 seconds on mixed input and 1.35 seconds on full Mozilla in the instrumented run, supporting task 4's model/classification review. These diagnostic times are not paired production timings or promised savings.

## Experiments and correctness

**Prefix sums.** After selecting a block's final costs, convert only that block in the existing density buffer to wrapping cumulative sums. Each query uses wrapping subtraction before the original integer division and cost calculation. No full-input cache, new allocation, changed model-update order or parse horizon was introduced. The original full-input density allocation was retained; reducing its lifetime/storage remains a separate task-4 question.

Two focused tests checked literal expected wrapping sums, empty ranges, every block offset, overlapping block replacement, maximum block lengths, short tails and dictionary-wrapped offsets against the original scalar sum. Both passed in debug and release (the release version includes expanded full-offset coverage). All 15 existing ALZ encoder/decoder/state tests passed in release, including frozen independent payloads and reuse/concurrency checks. The initial test source preceded its helper methods and therefore failed compilation; that is not evidence of a pre-existing codec bug. The experiment and tests are preserved in the evidence, not in active production source.

**Deferred evaluation.** The original parser computes `accept` even when `defer` already guarantees literal emission. `accept` reads state without mutating it; its result is discarded in that path. The trial guarded the evaluation with `!defer` and retained the same pending/carried-match updates otherwise. It did not skip dictionary-disabled paths or change search decisions.

An isolated Rust harness extracted the before/after decision blocks and exhaustively compared their resulting literal-emission, pending and carried state over **55,296 combinations** of flags, all three levels, lengths 0–255 and representative prior state. Acceptance results were supplied as both possible Boolean values because the unchanged function is pure. Every outcome matched. This is a bounded control-flow equivalence check, not a substitute for testing the codec. All 15 existing ALZ integration tests also passed in release, and the CLI screen verified every archive and extraction.

The starting task-2 implementation passed 15 ALZ integration tests in debug during this task. After rejection, parser, live-state and search sources were checked byte-for-byte against the pinned starting snapshots. Rebuilding reproduced the exact starting executable. Workspace Clippy with warnings denied, formatting and whitespace checks pass. No final production changes remain from task 3.

## Identity and reproduction

The local branch is `perf/codec-throughput`, based on main `9a9606fff37aab08201fc015e123b4d64e3e2734` with the retained uncommitted task-2 search change. Host/compiler settings remain macOS 27.2.1 ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO, one codegen unit. The input pins and frozen C binary are unchanged.

| Executable | SHA-256 |
| --- | --- |
| Starting and restored Rust | `55551ae6964814c59cd5657aa2255d7728a90277cc083237b1b64b81916a502a` |
| Rejected prefix | `69186b31abccbcff3a27bcabdfc21d56870cc751462507fb49151be6aae6b305` |
| Rejected skip_deferred | `22196d0d459eee05b4b59e62a4e717aafae6be156777c7e626204ee6a7c4bfc3` |

The JSON preserves complete baseline and trial sources, the extracted equivalence harness, isolated profiling sources/manifest/lockfile, raw profile/screen reports, compiler identity, input pins and validation logs. Use the same portable release build and paired benchmark commands as task 2, with `--repetitions 2` for these screens and new output paths. Run trials separately; do not time a build with diagnostic hooks.

When restoring saved source files, refresh their modification times or use a fresh target directory. The first restore preserved old timestamps, so Cargo reused the trial executable; the hash check caught that, and a forced source refresh/rebuild reproduced the correct baseline. Both build logs are retained. The final executable, rather than Cargo's successful exit alone, establishes restoration.

No commit, push, release or hosted workflow was performed. GitHub Actions remain disabled. **Task 4 is next:** review ALZ model/classification work, state and memory behavior against the retained task-2 implementation. Revisit these parsing ideas only if later changes materially alter the query workload or generated code.
