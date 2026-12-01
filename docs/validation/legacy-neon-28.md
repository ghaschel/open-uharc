# Legacy/NEON task 28 — LZ78 phrase emission

Date: 2026-12-01. Native Apple M3 Max / macOS ARM64, Rust 1.98.1 / LLVM 22.1.8.

Rejected. Existing modern and legacy phrase emission is restored exactly. Bounded zip
reversal improves some long-phrase cases, but regresses common short-phrase controls.
Manual sixteen-byte reversal offers no broad kernel advantage. Both production baselines
already emit NEON reversal instructions. Two new tests remain, exercising actual decoder
output limits against independent original vectors.

[Structured evidence](legacy-neon-28.json) preserves 81 valid archive comparisons, 50
kernel comparisons, all negative results and C-reference limitations. Task 29 now
repeats full acceptance and four-way benchmarking on the completed experiment source;
task 30 updates the README afterward.

## Decision and mechanism

Only phrase reversal/emission was changed. Dependent dictionary walking, code reading,
special next-code/root appending, reset/rebuild, allocation and progress logic were kept
in place. Modern decoding checks the entire phrase plus special byte against remaining
output before emission. Legacy decoding can skip a pending root byte and clips emitted
output, then still updates its dictionary. The experiments preserved both contracts.

The bounded zip candidate prepares exact source/destination slices and zips the reversed
source into output. The manual candidate reverses fixed 16-byte arrays, copies them into
bounded output and handles the tail separately. Both were measured on captured phrase
stacks before integration. Zip was then integrated separately into modern and legacy
decoding; the manual variant was closed at the kernel stage because its short-phrase
regressions and mixed long-phrase results gave no broad advantage.

Actual profiles contain 11 modern workloads and 14 original UHA03/UHA04 archives, all
verified against expected file trees. Under-16-byte phrases account for 98.96% of the
normal modern mixture, 99.99% of text, 99.66% of executable input and 100% of
incompressible input. Legacy full-mixture and 1 KiB-dictionary cases are 98.46% and
99.94% short. Long period-7/31 phrases have more emission work, but dictionary traversal
dominates their sampled emission time. Instrumentation adds overhead and some samples
are at timer resolution; no precise total-CPU share is claimed.

The 25 captured datasets preserve representative bytes for every observed
length/skip/visible/special shape and its call frequency. Kernel inputs sample those
shapes with the recorded weights; they do not reproduce the full original
cache/dictionary traversal. All samples compare complete output and guards against
independent byte coordinates before timing. Captures contain special next-code and
pending-skip cases, but no naturally clipped phrase; explicit boundary tests cover
clipping.

## Kernel results and assembly

Modern zip kernels improve the period-7/31 cases by 36.51%/46.40% CPU, but cost 15.98%
more on text, 18.01% on executable input, 19.10% on incompressible input and 23.29% on
the normal mixture. Manual chunks reduce period-7/31 CPU by 8.73%/36.45% and long-source
CPU by 6.72%, but regress ordinary short-phrase controls. Legacy zip improves captured
fax/text kernels while costing roughly 14–15% more on one-byte/random/zero controls. The
manual legacy fax kernel improves 22.56%, but one-byte/random controls cost about 25–26%
more. Every individual result remains in the JSON.

The exact accepted baseline and both integrated candidates have saved disassembly.
Baseline modern and legacy decoder loops already contain four `rev64.16b` and four
`ext.16b` instructions. The standalone baseline and both candidates also vectorize. This
experiment is not a scalar-versus-NEON comparison, and kernel percentages are not
archive speedups.

## Archive results

Ordinary release builds use thin LTO and one codegen unit, with no native CPU flags or
PGO. Each comparison excludes one warmup per binary/operation, then runs eight
alternating measured pairs. No builds, tests or profilers overlap timing. CPU is user
plus system time. Negative deltas mean less time: `100*(candidate/reference - 1)`. Full
extracted trees and normalized compressed bytes are verified outside timing. RSS,
throughput, size and raw samples are preserved in the structured evidence.

Modern `-mw -mm-` changes against accepted task-27 Rust:

| Input | Compression CPU | Extraction CPU | Extraction elapsed |
| --- | ---: | ---: | ---: |
| tiny | +1.14% | -0.33% | +1.48% |
| normal | +0.14% | +0.82% | +0.22% |
| incompressible | -0.31% | +5.16% | +4.38% |
| text | +0.01% | +1.01% | +1.07% |
| binary | -0.17% | -0.99% | -1.47% |
| executable | -0.81% | +4.02% | +3.91% |
| period1 | -2.32% | -1.86% | -1.39% |
| period7 | -0.40% | -2.22% | -2.32% |
| period31 | +0.68% | -3.09% | -2.06% |
| long | -0.16% | -2.02% | -1.81% |
| wrap | +0.62% | -0.71% | -0.61% |

The 2–3% repetitive extraction gains do not justify the 5.16% incompressible and 4.02%
executable CPU costs. Compression is unchanged in source; its small movements are
controls, not retained gains. The modern candidate is rejected without further tuning.

Legacy extraction changes against accepted task-27 Rust:

| Version | Original archive | CPU | Elapsed |
| --- | --- | ---: | ---: |
| UHA03 | filt_fax_mw.uha | -3.92% | -3.12% |
| UHA03 | single_one_mw.uha | -1.31% | +0.33% |
| UHA03 | single_random_mw.uha | +1.07% | +1.73% |
| UHA03 | single_text_mw.uha | +1.09% | +0.84% |
| UHA03 | single_zeros_mw.uha | +2.37% | +0.52% |
| UHA04 | full_mw.uha | -0.18% | -0.21% |
| UHA04 | lz78_md1.uha | +4.47% | +1.03% |
| UHA04 | lz78_md4.uha | +2.60% | +2.69% |
| UHA04 | lz78_md64.uha | +2.32% | +2.26% |
| UHA04 | lz78_md1024.uha | +1.80% | +0.30% |
| UHA04 | single_text_mw.uha | -0.56% | -1.47% |
| UHA04 | single_zeros_mw.uha | -3.02% | -0.98% |
| UHA04 | filt_exe_mw.uha | +1.49% | +1.53% |
| UHA04 | filt_media_mw.uha | +0.39% | -0.73% |

The 3.92% UHA03 fax CPU reduction is outweighed by costs across the dictionary controls
(up to 4.47% CPU) and mixed ordinary-data results. The legacy candidate is rejected.
Both candidates are rejected; no additional confirmation runs were performed.

## C reference validity

The frozen historical C reference passes all 11 modern workloads. The pinned newer C
reference (`dde87c26501855069580ea44359b00519f9e4eaf`) passes all 11 of its own
compression/extraction round trips, but Rust cannot decode those newer-C `mw` streams,
and newer C fails to extract the corresponding frozen-C streams correctly. All 22 modern
timing comparisons against newer C are excluded. These are cross-compatibility failures,
not failures of its own round trips. No C source or binary was patched.

For legacy extraction, frozen C fails preflight on the five selected UHA03 archives;
those timings are excluded. Both C references pass the nine selected UHA04 archives, and
newer C passes the five selected UHA03 archives. This task therefore has 44 valid modern
and 37 valid legacy comparisons, with separate reference series. Exact logs and failed
extracted trees remain in the JSON.

## Validation and preservation

Four independent checks passed on baseline behavior before integration: 852 modern
reversal-coordinate cases, 13,584 legacy skip/clipping-coordinate cases, four original
modern next-code output sizes, and 524 prefixes/end tails from the independent original
`lz78_md1` payload. Alignment, odd lengths, 16-byte edges, tails, empty spans, special
codes, pending skips and output canaries are covered. Existing tests additionally cover
all dictionary caps, resets/reuse, malformed/truncated input and original compressed
vectors.

Each integrated candidate passes 112 focused tests in debug and release, all 74 frozen
modern manifest cases explicitly naming `mw`, all 219 original archives, formatting and
Clippy with warnings denied. Final restored production passes 284 release-workspace
tests (two intentionally ignored subprocess fixtures) and 110 focused completion tests.
Full 731-case parity and debug/release workspace acceptance are repeated in task 29.

Only the two tests that invoke actual decoders are retained: the original next-code
guard test and the original legacy prefix/clipping test. The two helper-coordinate tests
remain in the candidate/kernel checkpoints; leaving them as test-only copies
disconnected from restored production would not protect future decoder changes. Both
production source prefixes are byte-for-byte identical to task 27. The final CLI SHA-256
and size exactly match the accepted baseline.

Source archives, manifests and working diffs were saved before lengthy
validation/timing. Per-check statuses, immutable parity segments and per-pair JSON allow
resuming without repeating completed work. 2667 raw artifact hashes are preserved under
`build/legacy-neon-28/`; `RESUME.md` identifies each stage. Actions remain disabled, and
no dependency, unsafe code, workflow or public API change is retained. Original-format
and other-platform coverage limits remain unchanged.

## Identities and reproduction

| Executable | SHA-256 | Bytes |
| --- | --- | ---: |
| previous-rust | `7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42` | 1435360 |
| frozen-c | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` | 763480 |
| newer-c | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` | 1107304 |
| final-rust | `7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42` | 1435360 |

Accepted baseline commit: `7ee74e47f5491c02e3be9a399c1130ecefeefdf9`. The final source
manifest differs only by the two new direct decoder tests. Source hashes, compiler/build
commands, fixture hashes and all measurements are in the structured evidence.

```sh
export CARGO_HOME="/Users/guilhermehaschel/Documents/Workspace/Personal/uharc/.worktrees/rust/build/cargo-home"
export CARGO_NET_OFFLINE=true
cargo test --release --workspace --all-features --locked
cargo test --release --locked -p uharc-core --lib --test transforms --test lz78 --test legacy04_basic
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
```

Candidate reconstruction is preserved in `implement.py`, `implementation-modern-zip/`
and `implementation-legacy-zip/`. Revalidate the chosen candidate with
`validate-stage.py`, then use `benchmark.py` (modern) or `benchmark-archives.py`
(legacy). Saved scripts check identities and reuse completed evidence. Use a fresh
result label for new timing, preserving prior measurements and running only one timing
series at a time.
