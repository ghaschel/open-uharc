# Task 25 — PPM record/tag lookup

Date: 2026-12-01. Native Apple M3 Max ARM64; ordinary release Rust 1.98.1, LLVM 22.1.8,
thin LTO and one codegen unit. No native CPU flags, PGO, unsafe code, dependencies or
dispatch changes.

None of the attempted record/tag lookup rewrites is retained. The scalar tag search
improves captured-query kernels by 20.81–38.31%, but larger complete-archive CPU changes
are only −0.70% to +0.55%. Packed tags remain scalar and range from −1.35% to +1.19% in
archives. The eight-symbol search emits NEON and improves its kernels by 16.47–31.41%,
but larger archive CPU changes stay between −0.87% and +0.45%. The accepted production
implementation is restored exactly; three regression tests and the frozen lookup fixture
remain.

[Structured evidence](legacy-neon-25.json) contains source and executable identities,
all samples and preflights, full-tree checks, disassembly, input provenance, scripts and
the artifact manifest. Negative results are preserved.

## Mechanisms and correctness

Modern PPM already stores eight 32-byte records contiguously per bucket. Tags remain
strided at bytes 28–31. The scalar control searches that existing bucket directly; the
packed alternative constructs weighted stop bits from the same tags. Neither changes the
layout. Both preserve first matching tag, first empty row, logical indices, and the
original post-increment limit/final-row inspection. A separate symbol candidate replaces
only the eight-byte second-record search with bounded weighted equality and a sentinel.
Twelve-byte first-record searches remain unchanged.

Profiles cover ten modern encode/extract workloads and ten original legacy archives.
Separate instrumentation captures fourteen tag streams and six symbol streams; every
captured result is independently replayed. Sampled clock spans include instrumentation
overhead and are diagnostic, not exact uninstrumented cost shares. Legacy literal scans
are active, but promotion scans were not observed.

Three retained tests cover 6,144 frozen real tag lookups, 65,610 synthetic lookups
(duplicates, collisions, empties, full buckets, nonzero and past-limit starting banks),
and 8,192 first/second record-state transitions. The record traces compare all written
rows, links, global and ring state through replacement, promotion, hints, halving and
wrapping; untouched buckets are checked too. Tests ran on the accepted implementation
before candidates. The new binary fixture is separate from the unchanged
731-case/219-original archive sets.

## Kernel evidence

The kernels use actual modern bucket storage and separately extracted UHA03/UHA04 typed
record layouts. Each captured snapshot is assigned an independent bucket, preserving
row/bank geometry but not whole-codec cache locality. Approximately four million lookups
per invocation include process startup, table initialization and checksum work. Each row
has one excluded warmup and eight alternating pairs with exact frozen output checks.

The new packed modern and legacy **tag checks do not generate vector equality**.
Existing vector operations elsewhere in the complete PPM caller are present in the
baseline too. Tag-search changes must not be called a NEON gain. Packed symbol scans
generate NEON widening/equality/mask instructions; the twelve-byte kernel also uses a
horizontal add. In the complete eight-symbol caller, `second_record` adds `ushll.8h`,
`cmeq.4h` and `bsl.8b`; existing record-update vector operations remain. Legacy packed
selection is out of line, so its measured gather/call cost is included.

| Captured workload | Candidate | CPU change | Elapsed change |
| --- | --- | ---: | ---: |
| text | scalar | -31.27% | -29.17% |
| text | packed | -23.39% | -21.53% |
| binary | scalar | -32.46% | -29.98% |
| binary | packed | -24.67% | -22.99% |
| executable | scalar | -34.67% | -32.65% |
| executable | packed | -33.56% | -31.12% |
| normal | scalar | -31.87% | -29.37% |
| normal | packed | -20.60% | -19.06% |
| incompressible | scalar | -38.31% | -35.88% |
| incompressible | packed | -35.90% | -34.03% |
| wrap | scalar | -20.81% | -17.39% |
| wrap | packed | +19.31% | +16.46% |
| legacy3-ppm_kennedy.uha | packed | +141.75% | +128.07% |
| legacy3-ppm_md1.uha | packed | +130.07% | +118.31% |
| legacy3-single_random_mx.uha | packed | +210.14% | +177.28% |
| legacy3-single_text_mx.uha | packed | +26.17% | +20.92% |
| legacy4-ppm_kennedy.uha | packed | +141.55% | +127.13% |
| legacy4-ppm_md1.uha | packed | +132.20% | +118.05% |
| legacy4-single_random_mx.uha | packed | +211.86% | +182.15% |
| legacy4-single_text_mx.uha | packed | +26.07% | +21.76% |
| text-symbols8 | packed | -18.23% | -15.43% |
| text-symbols12 | packed | +84.07% | +62.37% |
| binary-symbols8 | packed | -26.33% | -25.11% |
| binary-symbols12 | packed | -44.50% | -39.38% |
| executable-symbols8 | packed | -31.41% | -27.08% |
| executable-symbols12 | packed | -19.52% | -16.84% |
| normal-symbols8 | packed | -20.92% | -17.72% |
| normal-symbols12 | packed | +13.93% | +11.56% |
| incompressible-symbols8 | packed | -30.76% | -26.81% |
| wrap-symbols8 | packed | -16.47% | -13.39% |
| wrap-symbols12 | packed | -41.28% | -37.00% |

Legacy packing costs 26–212% more CPU on the captured streams. Twelve-symbol packing costs 84% more on text and 14% more on the mixed sample. Those variants are rejected at the kernel screen; no archive gain or exact archive regression is inferred from them.

## Complete archives

Modern inputs include two-MiB prefixes of Silesia dickens/osdb/mozilla, a 768-KiB mixed
solid corpus, tiny, incompressible, repetitive and three-MiB dictionary-wrap controls,
plus native PPM media with multimedia on/off. Provenance pins full corpus files and
exact prefixes. Each candidate runs independently against the preceding accepted Rust
executable. Both C references receive encode, self-extract, cross-extract and
frozen-archive extraction preflights. Fresh task 29 measures the accepted final
executable against both C references.

All timed rows use one excluded warmup per executable/operation and eight alternating
pairs, outside builds, tests and profiling. Negative means less time. Extraction checks
every output file; compression checks normalized bytes against frozen C. Per-run CPU,
elapsed, peak RSS, size and hashes remain in JSON; throughput is input bytes divided by
elapsed time. No combined average is used.

| Candidate / series | Input | Operation | CPU change | Elapsed change |
| --- | --- | --- | ---: | ---: |
| tags-scalar / screen | text mx | a vs previous-rust | +0.55% | +0.59% |
| tags-scalar / screen | text mx | x vs previous-rust | -0.37% | -0.36% |
| tags-scalar / screen | binary mx | a vs previous-rust | -0.24% | -0.18% |
| tags-scalar / screen | binary mx | x vs previous-rust | +0.04% | +0.07% |
| tags-scalar / screen | executable mx | a vs previous-rust | -0.36% | -0.33% |
| tags-scalar / screen | executable mx | x vs previous-rust | -0.31% | -0.34% |
| tags-scalar / screen | normal mx | a vs previous-rust | -0.27% | -0.36% |
| tags-scalar / screen | normal mx | x vs previous-rust | -0.02% | -0.10% |
| tags-scalar / screen | tiny mx | a vs previous-rust | -1.81% | -2.15% |
| tags-scalar / screen | tiny mx | x vs previous-rust | +0.08% | +0.39% |
| tags-scalar / screen | incompressible mx | a vs previous-rust | +0.07% | +0.09% |
| tags-scalar / screen | incompressible mx | x vs previous-rust | -0.09% | -0.10% |
| tags-scalar / screen | repetitive mx | a vs previous-rust | +0.05% | +0.16% |
| tags-scalar / screen | repetitive mx | x vs previous-rust | -0.29% | -0.22% |
| tags-scalar / screen | wrap mx | a vs previous-rust | -0.53% | -0.51% |
| tags-scalar / screen | wrap mx | x vs previous-rust | -0.70% | -0.70% |
| tags-scalar / screen | native-ppm mx | a vs previous-rust | +0.36% | +0.36% |
| tags-scalar / screen | native-ppm mx | x vs previous-rust | -0.62% | -0.39% |
| tags-scalar / screen | native-ppm mx-off | a vs previous-rust | -0.22% | -0.24% |
| tags-scalar / screen | native-ppm mx-off | x vs previous-rust | -0.49% | -0.45% |
| tags-packed / screen | text mx | a vs previous-rust | +0.54% | +0.55% |
| tags-packed / screen | text mx | x vs previous-rust | +0.04% | +0.11% |
| tags-packed / screen | binary mx | a vs previous-rust | -0.76% | -0.77% |
| tags-packed / screen | binary mx | x vs previous-rust | +1.17% | +1.16% |
| tags-packed / screen | executable mx | a vs previous-rust | -1.04% | -1.06% |
| tags-packed / screen | executable mx | x vs previous-rust | -0.22% | -0.20% |
| tags-packed / screen | normal mx | a vs previous-rust | -0.43% | -0.42% |
| tags-packed / screen | normal mx | x vs previous-rust | -0.41% | -0.50% |
| tags-packed / screen | tiny mx | a vs previous-rust | +0.64% | +1.55% |
| tags-packed / screen | tiny mx | x vs previous-rust | +0.97% | -0.53% |
| tags-packed / screen | incompressible mx | a vs previous-rust | -0.22% | -0.27% |
| tags-packed / screen | incompressible mx | x vs previous-rust | +1.04% | +1.04% |
| tags-packed / screen | repetitive mx | a vs previous-rust | +0.67% | +0.62% |
| tags-packed / screen | repetitive mx | x vs previous-rust | +1.19% | +1.31% |
| tags-packed / screen | wrap mx | a vs previous-rust | -0.39% | -0.39% |
| tags-packed / screen | wrap mx | x vs previous-rust | +0.63% | +0.61% |
| tags-packed / screen | native-ppm mx | a vs previous-rust | -0.92% | -0.94% |
| tags-packed / screen | native-ppm mx | x vs previous-rust | -0.99% | -0.97% |
| tags-packed / screen | native-ppm mx-off | a vs previous-rust | -1.35% | -1.35% |
| tags-packed / screen | native-ppm mx-off | x vs previous-rust | -0.79% | -0.68% |
| symbols8 / screen | text mx | a vs previous-rust | -0.49% | -0.50% |
| symbols8 / screen | text mx | x vs previous-rust | -0.19% | -0.15% |
| symbols8 / screen | binary mx | a vs previous-rust | +0.35% | +0.30% |
| symbols8 / screen | binary mx | x vs previous-rust | +0.14% | +0.19% |
| symbols8 / screen | executable mx | a vs previous-rust | +0.45% | +0.44% |
| symbols8 / screen | executable mx | x vs previous-rust | -0.13% | -0.11% |
| symbols8 / screen | normal mx | a vs previous-rust | -0.19% | -0.20% |
| symbols8 / screen | normal mx | x vs previous-rust | +0.05% | +0.00% |
| symbols8 / screen | tiny mx | a vs previous-rust | -1.26% | -1.37% |
| symbols8 / screen | tiny mx | x vs previous-rust | -0.10% | +1.02% |
| symbols8 / screen | incompressible mx | a vs previous-rust | +0.41% | +0.41% |
| symbols8 / screen | incompressible mx | x vs previous-rust | -0.87% | -0.76% |
| symbols8 / screen | repetitive mx | a vs previous-rust | -0.13% | -0.04% |
| symbols8 / screen | repetitive mx | x vs previous-rust | -0.27% | -1.90% |
| symbols8 / screen | wrap mx | a vs previous-rust | -0.61% | -0.62% |
| symbols8 / screen | wrap mx | x vs previous-rust | +0.25% | +0.06% |
| symbols8 / screen | native-ppm mx | a vs previous-rust | +0.08% | +0.13% |
| symbols8 / screen | native-ppm mx | x vs previous-rust | -0.11% | -0.03% |
| symbols8 / screen | native-ppm mx-off | a vs previous-rust | -0.32% | -0.49% |
| symbols8 / screen | native-ppm mx-off | x vs previous-rust | -0.32% | -0.26% |

These small, mixed archive results do not justify additional lookup machinery. The scalar control separates direct bucket access from packing, and no layout change is bundled into a vector claim. The packed-tag binary improves executable compression by 1.04% but costs 1.17% on binary extraction; its other controls do not establish a clear advantage. The eight-symbol candidate has real vector equality instructions but no convincing end-to-end benefit. Tiny process timings are not used to claim retention. No confirmation run is needed to reject these low-value changes; all negative and near-baseline samples remain visible.

Reference preflight failures: **0**. These are recorded individually with outputs and
excluded from valid timing claims. Newer C remains pinned to upstream
`dde87c26501855069580ea44359b00519f9e4eaf`; frozen C remains the correctness reference.

## Validation and reproducibility

Each integrated candidate passed 102 focused tests in both debug and release,
formatting, warnings-denied all-target/all-feature Clippy, 103 affected modern parity
cases and all 219 original UHA02/UHA03/UHA04 archives. Final release workspace: **278
passed, 0 failed, 2 ignored**; final focused completion gate: **102 passed**. The
remaining full modern gate and debug workspace run belong to fresh task 29.

Previous accepted executable:
`15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37`. Final accepted
executable: `15a9b82aac93369af5356754dde60e3904339cdbf9007f4eeeca726812844a37`
(1,435,408 bytes). Scope audit preserves all other Rust/Cargo source hashes. GitHub
Actions was verified disabled.

The implementation and validation checkpoints are under `build/legacy-neon-25/`,
including `RESUME.md`, `DESIGN.md`, immutable source archives, source-bound statuses,
binaries, initial failed scaffolding, traces and raw logs. Three-stage reproduction:
`implement.py STAGE`, `validate-stage.py STAGE`, then `benchmark.py STAGE screen`, for
`tags-scalar`, `tags-packed`, `symbols8`; use the pinned cached offline Cargo
environment recorded in `baseline-identities.json`. The integrated stages intentionally
replace only this task’s owners; restore from their saved baseline/test files between
variants. `prepare-kernels.py` and `benchmark-kernels.py` reproduce the isolated screen.
`collect-report.py` audits all samples and gates before publication.

Initial fixture test iteration was refined to satisfy Clippy, and the record-oracle
generator initially rewrote a borrow while renaming its receiver. Both initial attempts
and logs remain saved; corrections preceded successful tests and archive timings. No
failed scaffolding entered the accepted production code.

Task 25 completes with the decision above. Continue tasks 26–28, fresh final task-29
acceptance and task-30 README update, committing each separately. Historical task-29/30
evidence remains unchanged.
