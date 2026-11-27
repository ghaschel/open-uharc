# Codec performance scope

Date: 2026-11-24. Starting branch: `perf/codec-throughput`, based on main at
`9a9606fff37aab08201fc015e123b4d64e3e2734`.

## Goal

Reduce compression and extraction time, and avoid unnecessary memory use, across
every supported compression mode while preserving the current archive bytes and
behavior. Compare each accepted change with both the preceding Rust build and
the immutable C reference. Review every mode; do not require a rewrite when
measurement supports keeping the existing implementation.

This is the next performance campaign, following the completed Rust redesign
and performance steps 1–6. The [execution plan](../plans/2026-11-24-codec-performance.md)
defines the ordered tasks. No optimization is implemented by these documents.

## Coverage

| Mode | CLI flag | Work to review |
| --- | --- | --- |
| ALZ fast | `-m1` | Match search, parsing, probability models, state, decoding |
| ALZ normal | `-m2` | The same components, with this level's own search and parsing behavior |
| ALZ best | `-m3` | The same components, including the large-dictionary Mozilla workload |
| LZP | `-mz` | History lookup, probability lookup/update, escape paths, decoding |
| PPM | `-mx` | Prediction, context transitions, exclusions, model maintenance, both directions |
| LZ78 | `-mw` | Dictionary child lookup, pruning, bit output, phrase reconstruction |
| RLE | `-mr` | Literal/run encoding and remaining decoding overhead |
| STORE | `-m0` | Input/output buffering, archive assembly, extraction and checksums |

Shared range coding, CRC, filters, encryption and build settings are included.
Legacy UHA02, UHA03 and UHA04 have a separate, decode-only compatibility and
performance review. The user explicitly added UHA02/UHA03 on 2026-11-25; the
earlier scope covered only UHA04. Current Rust version recognition accepts 4
and 6, so 2/3 require a coverage audit and missing Rust compatibility work
before performance claims. A decoder family is an algorithm/model within a
version, not a guarantee that similarly named models share wire semantics.
STORE has no probability model; it is included because users observe its
end-to-end throughput too.

Task 13 must inspect the upstream
[UHA02](https://github.com/seb3773/uharc/tree/main/src/uha02) and
[UHA03](https://github.com/seb3773/uharc/tree/main/src/uha03) implementations at a
pinned commit, map headers/tables/methods/transforms and establish independent
original-format fixtures. Its results and final acceptance must distinguish
implemented-and-verified methods, unsupported methods and missing evidence by
version. UHA04's corpus or UHA06's parity results do not establish UHA02/UHA03
compatibility. Preserve a pure Rust implementation and do not add C linkage.

## Evidence and priority

The [step 6 report](../../validation/rust-performance-06.md) measured creation
time against frozen C on twelve one-MiB Silesia prefixes:

| Mode | Rust time change versus C |
| --- | ---: |
| STORE | -4.6% |
| RLE | +0.5% |
| LZP | -19.0% |
| PPM | -47.1% |
| ALZ best | +8.3% |

Negative means less time. These are historical, workload-specific measurements,
not promises for the new branch or extraction results. The latest report did
not refresh ALZ fast, ALZ normal or LZ78. Task 1 establishes a complete current
baseline before optimization. ALZ is first because the latest measured best-mode
creation path still trails C. Existing code suggests places to investigate;
only new profiles can establish their cost.

Retain the previous LZP prefix-query optimization, PPM excluded-mass optimization,
RLE decoder literal copying and archive ownership improvements unless a measured
replacement is better. The [step 5 range-output experiments](../../validation/rust-performance-05.md)
were rejected; do not repeat them without a new hypothesis supported by evidence.

## Compatibility and implementation contract

- Keep normalized archive bytes equal to the independent reference: only the
  existing creation timestamp and dependent header-checksum normalization is
  allowed. Smaller or different output is a separate compression-design project.
- Preserve search order, tie breaking, dictionary limits, integer wrapping,
  probability update/rescale order, reset points, solid-member history and
  multimedia predictor transitions. Do not gain speed by reducing search depth,
  dictionary size or compression effort under an existing mode.
- Preserve decoder bounds, accepted legacy edge cases, corruption errors,
  progress/cancellation behavior, metadata, cipher section boundaries and atomic
  output publication. Validate any streaming design before destination writes.
- Keep the core safe Rust and retain `#![forbid(unsafe_code)]`. No unchecked
  indexing, new C codec dependency or global mutable model state.
- Preserve existing codec and archive APIs where possible. An internal fast path
  must share format decisions with the existing path, rather than duplicating a
  second serializer or probability model.
- Reuse allocations only within explicitly owned operation/codec state, with
  correct resets. Concurrent jobs must remain independent.

## Baselines and evidence

The frozen C executable is `references/c/macos-arm64/uharc`, SHA-256
`12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000`.
Its source is recoverable at Git commit
`4170fe74aac125a89a0fbc55846a04c774248175`; compiler and flags are recorded in
[baseline.json](../../../references/c/baseline.json). Never overwrite this
binary with a rebuild or an optimized version.

Full parity also needs the separately retained C bundle described by
`docs/validation/c-reference-2026-11-19.json`: 741 inventoried artifacts and 731
archive cases. It is not disposable build cache. Preserve it through cleanup.
No active C source tree is required for this campaign; recover the pinned
source into an isolated directory only if reference profiling or a separately
identified platform build actually requires it.

The UHA02/UHA03 extension may require a separately pinned upstream source or
reference executable where the frozen C binary lacks coverage. Record its
provenance, commit/build identity and supported methods separately; never
overwrite the frozen C reference or merge new-format evidence into its existing
731-case results. New Rust decoder paths have no preceding-Rust speed baseline.

Record the freshly built Rust baseline's identity. The previously measured
Rust executable was
`34c33cdedf484984044413954e496caca5653760069c9195e9066940fb97e6eb`;
a new checkout/build must not silently inherit that identity or its results.

For retained changes, use at least eight alternating measured pairs, one
excluded warmup per executable/operation, and independent correctness checks.
Report wall time, CPU time, peak RSS, archive size and raw samples. Run candidate
versus preceding Rust and candidate versus C as separate paired comparisons.
Payload timings diagnose codec cost; they are not interchangeable with CLI
timings and must not be subtracted from a separate CLI run to infer I/O cost.

A result within noise is inconclusive. Investigate regressions in affected
workloads; report memory/speed tradeoffs explicitly. An optimization task may
finish with a documented rejection and unchanged production code.

## Boundaries

All work and validation are local. GitHub Actions remain disabled for every
branch. Do not enable, dispatch or add active hosted runs during this campaign.
Future automation is reserved for production releases and requires the user's
explicit request.

New threading features, GPU offload, larger format limits, changed compression
heuristics and unrelated new codecs are outside this plan. The user-requested
exception is decode-only compatibility with historical UHA02/UHA03 archives in
task 13; it does not include legacy encoding or a new archive format.
Independent jobs can eventually
be parallelized, but splitting a solid stream changes state dependencies and is
not a drop-in optimization. Portable release builds remain the default; native
CPU and PGO builds are separately labeled experiments. Do not claim runtime
validation on an operating system or architecture that was not exercised.
