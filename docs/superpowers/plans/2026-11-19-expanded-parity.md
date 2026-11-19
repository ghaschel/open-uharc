# Expanded parity implementation plan

> Execute inline using the existing authorized workspace. Keep the initial
> comparison manifest and reports as historical evidence.

**Goal:** Expand reproducible original/native encoder comparisons and diagnose
failures before the C baseline is frozen for Rust.

**Architecture:** Generate deterministic inputs into ignored build storage;
commit the generator and a manifest pinning those inputs. Reuse the direct
comparison harness and all four decoding directions. Add independent expected
header assertions to distinguish requested settings from effective settings.

**Tech stack:** Python 3 standard library, C99, Apple Clang, external original
UHARC 0.6b through the pinned Wibo/Rosetta runner.

**Spec:** `docs/original-compression-parity.md`.

## Constraints and review focus

- macOS ARM64 only for this stage; no Rust or codec improvements.
- Normalize only archive creation date/time and dependent checksum.
- Pin inputs, generated references, original/runner and native source/binary.
- Large dictionary claims require effective header checks and sufficient input.
- Generated input corruption, false-positive header matches, member-order ties,
  multimedia near-misses and run/window boundaries must have explicit checks.
- Repository attachment is pending; do not create commits or use parent Git.

## Task 1: Reproducible input and coverage support

Files: `tests/parity_inputs.py`, `tests/generate_parity_matrix.py`,
`tests/test_parity_harness.py`, `tests/test_original_parity.py`,
`tests/fixtures/parity/expanded.json`.

- [x] Write failing tests for effective-header assertions and deterministic
  generators, including invalid parameters and corrupted generated fixtures.
- [x] Implement `generate(spec) -> bytes`, pinned input generation and matrix
  construction, plus optional `expected_header` checks in the harness.
- [x] Run harness tests; require all checks to pass and unchanged initial cases.

## Task 2: Run the expanded matrix and diagnose differences

- [x] Include all eight modes; exact LZ78 existing fixtures; RLE escape/run
  transitions; dictionary settings; auto/window boundaries; MM on/off with
  valid/near-miss media; solid order/tie cases; passwords; larger streams.
- [x] Run original twice/native once and all four decoding directions per case.
- [x] Retain and minimize failures, distinguish reference/runner limitations
  from native bugs, and preserve original evidence before fixes.
- [x] Correct reproduced native causes and rerun affected and initial cases.
- [x] Examine historical solid ALZ witnesses without assuming their options.

## Task 3: Verify and record the stage

- [x] Run full macOS regressions and sanitizer checks after production changes.
- [x] Save final machine-readable reports, fixture pins, coverage achieved and
  any concrete blockers; update roadmap/test instructions accurately.
- [x] Review changes and evidence. Do not equate this expansion with a frozen
  full pre-Rust gate unless every declared requirement is actually satisfied.

## Execution record

2026-11-19: User authorized execution. Continue in place because the root Git
attachment remains pending; no branching/commit operation is part of this task.
Initial 16-case option probe is running before matrix generation.

Task 1 complete: 22 harness tests and 5 deterministic-generator tests pass.
Generated matrix has 374 cases and 100 generated inputs (72,751,482 bytes).
Added two filter-activation tests with ten valid/near-miss subcases.

Task 2 progress: original option probe found eight mismatches. Saved fixtures
failed before fixing dictionary caps/-md-. First full 359-case run: 350 PASS,
9 DIFFERENT, no errors, all 1,436 decode directions passed. Four mismatches were
LZ78 exact-size header selection; five were PPM initial multimedia classification
with -mm-. Fourteen saved regression fixtures now pass after these fixes.
Current ALL witnesses match freshly generated original payloads in all six modes;
report: docs/validation/solid-witness-recheck.json.

Task 3 progress: regular and ASan/UBSan full suites pass with all production fixes.
Final 374-case original comparison is running, with 192 passing at this checkpoint.
No Rust port, frozen-baseline claim, native Windows/Linux test or Git mutation.

Final independent review found two important test issues: unordered source hashes
made regeneration fail across hash seeds; identical-only equal-length members
could conceal payload swaps. Both reproduced in failing tests, then corrected:
source paths are sorted, and ties retain an identical pair plus distinct contents.
Regeneration passes PYTHONHASHSEED 0/1/2/3; seven generator/manifest tests pass.
The pre-review 374-case run passed all comparisons and 1,496 decoding directions.
Final reviewed matrix remains 374 cases, now 101 generated inputs (72,817,019
bytes), with a fresh complete run underway. Production source did not change.
Review scope notes: -md+ is compared to the original without a separate order
assertion; executable near misses have native filter coverage only (WAV/BMP have
original comparisons). Both are documented limitations, not full-coverage claims.

Task 2 complete: final reviewed 374-case matrix PASS 374, DIFFERENT 0, ERROR 0,
UNSTABLE 0; all 1,496 test/extraction directions pass. Exact expected headers and
original repeatability pass. Report: docs/validation/original-parity-expanded-reviewed.json.
Task 3 complete: final regular and ASan/UBSan make test both exit 0; seven input
checks, 22 harness checks, filter activation and 14 original option fixtures pass.
Final source, executable, manifest and fixture hashes verified; documentation
links and Git ignore exceptions verified. Independent review findings addressed
with failing-before/passing-after checks. No further production changes needed.
