# Legacy/NEON task 18 — UHA02 executable-marker scanning

Date: 2026-11-30. Task 18 complete; task 19 pending.

Reject the UHA02 marker-scanning integrations and keep the existing scalar production
scan. The detached predicate emits real NEON and reduces whole-transform kernel CPU time
by 14.33–44.35% on six original executable members, but archive-level gains are small or
inconsistent. RLE executable extraction changes from −0.67% to +1.16% CPU; LZ78
extraction changes from −0.58% to −2.33%. Dense-marker kernels cost 12.43–20.17% more
CPU. Two independent integration tests and 15,527 frozen full-transform cases remain,
together with all experimental evidence.

The word control improves original-member kernels by 22.70–52.41%, but its RLE
extraction changes from +1.64% to −5.38%; RLE archive testing improves a repeatable
3.49–3.74%, which alone does not justify the integration. Word STORE extraction, which
bypasses restoration, costs 2.56–2.65% more CPU, while other controls vary. The detached
candidate’s UHA03 text control costs +4.21% then +3.14% CPU despite an unchanged
decoding path; its random-input cost +5.45% reverses to −3.72%. These unchanged-path
costs remain part of the candidate tradeoff. Code layout and system variation are
possible explanations; this experiment does not distinguish them. Most arithmetic-mode
executable changes stay near 1–2%. All favorable and unfavorable samples remain visible;
no end-to-end speedup is retained or claimed. The final executable exactly reproduces
the previous accepted Rust build.

## Scope and method

Only UHA02 inverse-executable candidate discovery was evaluated. Relocation arithmetic,
signed target classification, the special self-target rule, four/five-byte skips, MZ/ZM
gating and the unscanned final fifteen bytes remain exact. Dispatch still applies
restoration separately to qualifying non-STORE members of at least 1,024 bytes.
Progress, allocation/error contracts, modern executable transforms and other codecs are
unchanged. No unsafe code, dependencies, CPU dispatch or workflows are added.

Base `7db591d5a16eb2c6aa32fe0ad92e52eedd5d3701`, branch `codex/legacy-neon-experiments`.
Task 17 was pushed and its remote hash verified before task 18; GitHub Actions were
disabled before and after. Task 18 receives its own local commit and is not
automatically pushed.

Native Apple M3 Max, ordinary Rust 1.98.1 / LLVM 22.1.8 release with thin LTO and one
codegen unit, no native target flags or PGO. Newer C remains pinned at upstream
`dde87c26501855069580ea44359b00519f9e4eaf`. Results do not establish performance on
other architectures.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 9a66faeff47557a3edafd918db12b6c4b6ffb7eb09158ddaa294eb0e5633fe40 | 1418896 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| words | 948c208e0b30ba22d5ebccae36a2f41534c84cdd9f29d845608526f785c24050 | 1419024 |
| vector | bfa71d288f484f832e71774bc5ec95829361378699fad223e9fe219229b092b5 | 1419024 |
| detached | cdafd0cfd007bc099cedd30955b2f9dd59cff72f7073bb1331b8f6597b41aba5 | 1435584 |
| final Rust | 9a66faeff47557a3edafd918db12b6c4b6ffb7eb09158ddaa294eb0e5633fe40 | 1418896 |

Comparisons exclude one warmup per executable/operation and use eight alternating
measured pairs. Builds, tests and profiling do not overlap timing runs. Raw process
wall/CPU time, peak RSS, archive sizes, commands and verification are retained.
Extraction trees are hashed outside timing. Negative values mean less time, calculated
as `100 * (candidate/reference - 1)`; they are not throughput percentages. Small changes
around 1–2% are provisional.

The evidence contains 108 valid archive comparisons, 50 explicitly rejected reference
comparisons and 56 kernel comparisons.

## Profiles and generated code

An isolated baseline build profiles six archive cases and verifies every extracted tree
against original-fixture hashes. Span timings include instrumentation and are
diagnostic. STORE bypasses restoration; text/random inputs fail its executable signature
gate. Six MZ/ZM members are transformed in each compressed executable archive.

| Archive | CLI span (ms) | Executable restoration (ms) | Active members |
| --- | --- | --- | --- |
| R02EXE0.UHA | 12.353 | 0.000 | 0 |
| R02EXE1.UHA | 51.350 | 1.079 | 6 |
| R02EXE4.UHA | 6.979 | 0.964 | 6 |
| R02EXE5.UHA | 17.405 | 0.901 | 6 |
| R02RAND1.UHA | 1.836 | 0.000 | 0 |
| R02TEXT1.UHA | 4.048 | 0.000 | 0 |

The word candidate searches eight bytes at a time with a masked zero-byte existence
test, then resolves the first marker in input order. A scalar current-byte check avoids
the helper when a marker is already at the cursor. Each helper returns only the first
candidate; the next search reads the current bytes after relocation or its skip. There
is no reusable candidate mask across modifications.

The first sixteen-byte Boolean fold and a mapped-array/u128-lane-mask probe both compile
to scalar byte comparisons. Their sources, assembly, correctness results and kernel
timings are preserved; the mapped-mask probe is named `neon` in the raw artifacts but
does not emit NEON. The folded integration (`vector`) passes the full focused/legacy
checks but is screened out before archive timing.

The final `detached` candidate isolates a fixed sixteen-byte predicate from scalar
first-marker resolution. The ordinary CLI predicate contains a vector load, `movi.16b`,
`and.16b`, `cmeq.16b` and `umaxv.16b`: nine instructions total. Its discovery loop
retains scalar relocation and reloads after every skip. The baseline and word scanner
use scalar integer operations for marker discovery.

Whole-transform kernel probes use six captured pre-restoration members whose restored
hashes equal independently supplied original file hashes. Additional controls cover
marker-free, sparse, dense valid/invalid markers, deterministic random, tiny, final-tail
and non-executable buffers. Each iteration resets a preallocated buffer, then restores
it; reset cost, input/expected-file reads and process startup are included in the
recorded process metrics. The final transformed buffer must exactly match its pinned
baseline output. Iterations are `max(4, min(20000, 16,777,216 / max(length, 1)))`. These
are not pure scan-throughput figures.

| Input | Word CPU | Fold CPU | Mapped-mask CPU | Detached NEON CPU |
| --- | --- | --- | --- | --- |
| original-0 | -22.70% | -0.02% | +4.35% | -14.33% |
| original-1 | -47.10% | -21.37% | -13.70% | -36.85% |
| original-2 | -51.04% | -25.39% | -18.15% | -40.03% |
| original-3 | -52.41% | -26.47% | -19.99% | -40.36% |
| original-4 | -52.21% | -29.41% | -21.98% | -44.35% |
| original-5 | -45.09% | -22.96% | -16.02% | -30.25% |
| marker-free | -50.99% | -34.92% | -24.87% | -49.98% |
| dense-valid | +12.16% | +12.61% | +13.24% | +12.43% |
| dense-invalid | +19.25% | +19.76% | +18.57% | +20.17% |
| sparse | -49.73% | -35.09% | -24.76% | -50.23% |
| random | -40.22% | -27.77% | -21.49% | -32.85% |
| tiny | +0.45% | -0.94% | -1.42% | +0.10% |
| tail | -8.53% | -6.62% | -4.41% | -11.11% |
| non-executable | -0.45% | +1.73% | +0.84% | +0.58% |

## Archive results and reference limitations

The original UHA02 executable set contains nine members totalling 1,754,079 bytes: six
MZ/ZM executables plus non-executable controls. The six archive variants cover STORE,
three arithmetic modes, RLE and LZ78. Other original archives cover one-byte,
zero-filled, random, text and multimedia inputs, with UHA03/UHA04 extraction controls.
Existing solid-member boundaries remain in the independently hashed trees. The transform
has no dictionary to wrap; codec state is outside this task.

`x` measures extraction and requires the exact expected directory/file tree. `t`
measures archive testing, including decode/verification without output-file writes, and
requires success on the immutable valid original archive. The two operations are
reported separately. Before timings the candidate also extracts all 219 originals to
their independently supplied expected trees.

Newer C writes three executable-set members at incorrect paths, matching the already
documented `reference_c_files_sha256` tree rather than the original tree. Its six UHA02
executable extraction comparisons are invalid and excluded from speed claims; their raw
results remain in the evidence. Its corresponding `t` comparisons are valid and
retained. Frozen C rejects UHA02/UHA03 headers, so those comparisons are also recorded
as invalid. Both C references pass the selected UHA04 controls. No path normalization is
used to turn a failed extraction into a passing one.

### words-primary-results.json

| Archive / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| R02EXE0.UHA / x | previous-rust | +3.73% / +2.65% |
| R02EXE0.UHA / t | previous-rust | +0.08% / +3.62% |
| R02EXE0.UHA / t | newer-c | +8.33% / +14.16% |
| R02EXE1.UHA / x | previous-rust | -1.00% / -0.88% |
| R02EXE1.UHA / t | previous-rust | +0.04% / -0.16% |
| R02EXE1.UHA / t | newer-c | +12.29% / +12.86% |
| R02EXE2.UHA / x | previous-rust | -0.43% / -0.06% |
| R02EXE2.UHA / t | previous-rust | +0.29% / -0.36% |
| R02EXE2.UHA / t | newer-c | +10.43% / +10.46% |
| R02EXE3.UHA / x | previous-rust | -0.92% / -0.91% |
| R02EXE3.UHA / t | previous-rust | +0.32% / +0.46% |
| R02EXE3.UHA / t | newer-c | +11.78% / +13.10% |
| R02EXE4.UHA / x | previous-rust | +0.75% / +1.64% |
| R02EXE4.UHA / t | previous-rust | -3.83% / -3.74% |
| R02EXE4.UHA / t | newer-c | -4.96% / -6.54% |
| R02EXE5.UHA / x | previous-rust | -1.05% / -0.32% |
| R02EXE5.UHA / t | previous-rust | +3.25% / +1.87% |
| R02EXE5.UHA / t | newer-c | -13.61% / -14.77% |
| R02IMAG1.UHA / x | previous-rust | +1.21% / +1.45% |
| R02IMAG1.UHA / x | newer-c | +9.86% / +15.49% |
| R02ONE1.UHA / x | previous-rust | -2.16% / -0.24% |
| R02ONE1.UHA / x | newer-c | +11.27% / +19.31% |
| R02RAND1.UHA / x | previous-rust | +1.53% / +1.89% |
| R02RAND1.UHA / x | newer-c | +9.05% / +12.93% |
| R02SOUN1.UHA / x | previous-rust | +0.28% / -0.52% |
| R02SOUN1.UHA / x | newer-c | +10.90% / +15.04% |
| R02TEXT1.UHA / x | previous-rust | +0.22% / -0.45% |
| R02TEXT1.UHA / x | newer-c | +14.94% / +19.45% |
| R02ZERO1.UHA / x | previous-rust | -1.78% / -0.56% |
| R02ZERO1.UHA / x | newer-c | +8.79% / +17.29% |
| single_text_m2.uha / x | previous-rust | -0.41% / -0.82% |
| single_text_m2.uha / x | newer-c | -30.44% / -34.40% |
| full_m2_mmoff.uha / x | previous-rust | +0.18% / +0.08% |
| full_m2_mmoff.uha / x | newer-c | -14.62% / -15.29% |
| full_m2_mmoff.uha / x | frozen-c | -17.52% / -17.73% |
| full_mz_mmoff.uha / x | previous-rust | -1.20% / -1.22% |
| full_mz_mmoff.uha / x | newer-c | -49.95% / -51.79% |
| full_mz_mmoff.uha / x | frozen-c | -53.64% / -54.72% |

### detached-primary-results.json

| Archive / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| R02EXE0.UHA / x | previous-rust | -0.36% / -0.21% |
| R02EXE0.UHA / t | previous-rust | +2.99% / +2.15% |
| R02EXE0.UHA / t | newer-c | +8.58% / +15.12% |
| R02EXE1.UHA / x | previous-rust | +0.79% / +1.24% |
| R02EXE1.UHA / t | previous-rust | -1.92% / -1.43% |
| R02EXE1.UHA / t | newer-c | +11.23% / +11.79% |
| R02EXE2.UHA / x | previous-rust | -1.78% / -2.15% |
| R02EXE2.UHA / t | previous-rust | +0.42% / +0.42% |
| R02EXE2.UHA / t | newer-c | +10.84% / +11.72% |
| R02EXE3.UHA / x | previous-rust | -0.58% / -0.55% |
| R02EXE3.UHA / t | previous-rust | +0.97% / +1.00% |
| R02EXE3.UHA / t | newer-c | +10.66% / +11.25% |
| R02EXE4.UHA / x | previous-rust | -3.70% / -0.67% |
| R02EXE4.UHA / t | previous-rust | -1.74% / -0.79% |
| R02EXE4.UHA / t | newer-c | -8.02% / -9.07% |
| R02EXE5.UHA / x | previous-rust | -3.70% / -0.58% |
| R02EXE5.UHA / t | previous-rust | +0.50% / -0.23% |
| R02EXE5.UHA / t | newer-c | -12.32% / -14.16% |
| R02IMAG1.UHA / x | previous-rust | +6.29% / +5.23% |
| R02IMAG1.UHA / x | newer-c | +11.97% / +13.91% |
| R02ONE1.UHA / x | previous-rust | -3.74% / -1.75% |
| R02ONE1.UHA / x | newer-c | +8.96% / +19.26% |
| R02RAND1.UHA / x | previous-rust | +2.09% / +5.45% |
| R02RAND1.UHA / x | newer-c | +6.94% / +12.73% |
| R02SOUN1.UHA / x | previous-rust | -3.03% / -3.19% |
| R02SOUN1.UHA / x | newer-c | +9.53% / +13.17% |
| R02TEXT1.UHA / x | previous-rust | -3.59% / -2.75% |
| R02TEXT1.UHA / x | newer-c | +15.44% / +21.05% |
| R02ZERO1.UHA / x | previous-rust | -6.34% / -0.09% |
| R02ZERO1.UHA / x | newer-c | +13.88% / +18.92% |
| single_text_m2.uha / x | previous-rust | +4.46% / +4.21% |
| single_text_m2.uha / x | newer-c | -30.05% / -33.34% |
| full_m2_mmoff.uha / x | previous-rust | +0.64% / +0.80% |
| full_m2_mmoff.uha / x | newer-c | -16.62% / -16.91% |
| full_m2_mmoff.uha / x | frozen-c | -17.78% / -18.39% |
| full_mz_mmoff.uha / x | previous-rust | +0.74% / +0.88% |
| full_mz_mmoff.uha / x | newer-c | -50.98% / -51.94% |
| full_mz_mmoff.uha / x | frozen-c | -55.72% / -56.78% |

### detached-confirm-results.json

| Archive / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| R02EXE0.UHA / x | previous-rust | -0.98% / -0.68% |
| R02EXE0.UHA / t | previous-rust | +0.14% / -1.15% |
| R02EXE1.UHA / x | previous-rust | -1.21% / -1.05% |
| R02EXE1.UHA / t | previous-rust | +0.93% / +0.72% |
| R02EXE2.UHA / x | previous-rust | -1.14% / -1.15% |
| R02EXE2.UHA / t | previous-rust | +0.71% / +1.00% |
| R02EXE3.UHA / x | previous-rust | +0.16% / +0.18% |
| R02EXE3.UHA / t | previous-rust | +0.29% / +0.63% |
| R02EXE4.UHA / x | previous-rust | -0.31% / +1.16% |
| R02EXE4.UHA / t | previous-rust | -0.89% / +0.33% |
| R02EXE5.UHA / x | previous-rust | -1.75% / -2.33% |
| R02EXE5.UHA / t | previous-rust | +0.04% / +1.17% |
| R02IMAG1.UHA / x | previous-rust | +1.60% / +1.45% |
| R02RAND1.UHA / x | previous-rust | -7.06% / -3.72% |
| R02TEXT1.UHA / x | previous-rust | +0.39% / +2.10% |
| single_text_m2.uha / x | previous-rust | +0.70% / +3.14% |

### words-confirm-results.json

| Archive / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| R02EXE0.UHA / x | previous-rust | +1.86% / +2.56% |
| R02EXE0.UHA / t | previous-rust | -1.38% / -0.98% |
| R02EXE1.UHA / x | previous-rust | -0.75% / -0.81% |
| R02EXE1.UHA / t | previous-rust | -0.55% / -0.99% |
| R02EXE2.UHA / x | previous-rust | -2.33% / -1.35% |
| R02EXE2.UHA / t | previous-rust | +1.22% / +1.23% |
| R02EXE3.UHA / x | previous-rust | +0.92% / +0.55% |
| R02EXE3.UHA / t | previous-rust | -0.02% / -0.73% |
| R02EXE4.UHA / x | previous-rust | -3.36% / -5.38% |
| R02EXE4.UHA / t | previous-rust | -3.86% / -3.49% |
| R02EXE5.UHA / x | previous-rust | +1.11% / +1.40% |
| R02EXE5.UHA / t | previous-rust | -1.84% / -0.84% |
| R02IMAG1.UHA / x | previous-rust | -2.11% / -0.14% |
| R02RAND1.UHA / x | previous-rust | -2.58% / -2.76% |
| R02TEXT1.UHA / x | previous-rust | -3.41% / -3.71% |
| single_text_m2.uha / x | previous-rust | -1.06% / +0.28% |

### Absolute times, memory and archive sizes

Primary previous-Rust results for the detached candidate are shown below. All raw RSS
observations, timings and archive hashes remain in the structured evidence.

| Archive / operation | Prior CPU (s) | Candidate CPU (s) | Prior / candidate RSS (MiB) | Archive bytes |
| --- | --- | --- | --- | --- |
| R02EXE0.UHA / x | 0.005530 | 0.005518 | 5.92 / 5.91 | 1,754,350 |
| R02EXE0.UHA / t | 0.002601 | 0.002657 | 5.84 / 5.84 | 1,754,350 |
| R02EXE1.UHA / x | 0.036164 | 0.036611 | 7.00 / 6.99 | 541,818 |
| R02EXE1.UHA / t | 0.033288 | 0.032813 | 6.91 / 6.92 | 541,818 |
| R02EXE2.UHA / x | 0.036776 | 0.035985 | 7.00 / 6.98 | 540,683 |
| R02EXE2.UHA / t | 0.033153 | 0.033291 | 6.92 / 6.92 | 540,683 |
| R02EXE3.UHA / x | 0.035930 | 0.035731 | 6.99 / 6.97 | 538,749 |
| R02EXE3.UHA / t | 0.032910 | 0.033237 | 6.90 / 6.91 | 538,749 |
| R02EXE4.UHA / x | 0.007090 | 0.007043 | 5.88 / 5.85 | 1,689,375 |
| R02EXE4.UHA / t | 0.004315 | 0.004281 | 5.77 / 5.78 | 1,689,375 |
| R02EXE5.UHA / x | 0.015894 | 0.015802 | 5.55 / 5.55 | 1,237,408 |
| R02EXE5.UHA / t | 0.013460 | 0.013429 | 5.46 / 5.47 | 1,237,408 |
| R02IMAG1.UHA / x | 0.003649 | 0.003840 | 2.94 / 2.95 | 3,710 |
| R02ONE1.UHA / x | 0.002167 | 0.002129 | 2.70 / 2.72 | 77 |
| R02RAND1.UHA / x | 0.004044 | 0.004264 | 2.89 / 2.91 | 50,100 |
| R02SOUN1.UHA / x | 0.007251 | 0.007019 | 3.23 / 3.23 | 100,743 |
| R02TEXT1.UHA / x | 0.006024 | 0.005858 | 3.26 / 3.27 | 40,760 |
| R02ZERO1.UHA / x | 0.002296 | 0.002294 | 2.95 / 2.95 | 85 |
| single_text_m2.uha / x | 0.006884 | 0.007174 | 6.08 / 6.08 | 36,168 |
| full_m2_mmoff.uha / x | 0.070011 | 0.070570 | 9.03 / 9.03 | 530,925 |
| full_mz_mmoff.uha / x | 0.046906 | 0.047316 | 10.42 / 10.42 | 582,321 |

## Validation and review

Two new integration tests first pass against the unchanged baseline. One uses
hand-derived results for positive, self, zero and negative targets, signed limits, both
signatures/opcodes and an untouched final-tail marker. The other replays 15,527 complete
input/expected-output records frozen before production changes. They cover every
candidate lane, adjacent markers, markers inside operands, mutation of bytes in a
previously considered chunk, valid five-byte and invalid four-byte skips,
tiny/non-executable buffers, both signatures, dense/random patterns and final tails. The
5,188,796-byte fixture records its baseline source and generator provenance. These are
full-byte comparisons, not round trips.

All three integrated stages (`words`, scalar `vector`, and `detached`) pass 78 core
tests plus both new integration tests in debug and release, formatting,
workspace/all-target/all-feature Clippy, and all 219 available originals (48 UHA02, 68
UHA03, 103 UHA04). Final release workspace validation passes 264 tests, with two
intentionally ignored child-process fixtures. The final completion gate passes 78 core
tests plus two focused integration tests. Full 731-case modern parity and the full debug
workspace suite remain deferred to campaign acceptance; no modern production path
changes. Original valid UHA03 method-78/79 fixture acquisition remains deferred.

After rejection, legacy02/mod.rs was restored with a fresh mtime and is byte-for-byte
identical to the baseline. The final executable reproduces the pinned previous-Rust
SHA-256 exactly. Fresh formatting and Clippy checks pass, the full release workspace
suite passes 264 tests (two intentionally ignored fixtures), and the focused completion
gate passes 78 core plus two integration tests.

Source review audits all 239 Rust/Cargo files. The new integration test is the only
source addition; all 238 existing files are unchanged. Frozen fixture data and
provenance are additional files. The relocation body, skip increments, signature/tail
guard and engine dispatch are preserved. Candidate loads stay inside the searchable
region and scalar resolution returns the first marker. The author found no unresolved
correctness or scope issue. No independent or delegated review was performed.

The audit verifies 4,317 artifact identities, source-bound validation logs,
binary/input/fixture hashes, all samples and medians, reference failures, original trees
and final executable identity. Initial, implementation and pre-validation snapshots and
per-case/per-pair resumable records remain under `build/legacy-neon-18/`; `RESUME.md`
records the final checkpoint. Previous task artifacts are preserved; GitHub Actions
remain disabled.

## Reproduction

The [structured evidence](legacy-neon-18.json) embeds scripts, probe sources,
identities, assembly and raw observations. `common.py` supplies the pinned offline Cargo
environment. Restore the relevant implementation snapshot with fresh source mtimes, then
use `validate-stage.py STAGE` and `benchmark.py STAGE LABEL`. Preserve existing
snapshots and samples; reuse requires matching source/binary/log hashes.
`kernel-prepare.py`, `kernel-run.py` and the saved extra-probe scripts reproduce the
standalone experiments.

Task 18 ends here. Task 19 has not started.
