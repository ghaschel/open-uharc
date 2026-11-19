# Saved validation records

These small reports preserve the evidence from earlier validation runs. Paths
inside the reports describe their original run locations; the old build trees,
binaries, extracted copies and generated archives were removed during cleanup.
They are historical evidence, not a claim that every result describes the current
source revision. See [development](../development.md) and
[parity coverage](../original-compression-parity.md) for scope and remaining gates.

- `compatibility.json`: original/native cross-decoding results.
- `refactor-compatibility.json`: cross-decoding after the module refactor.
- `refactor-equivalence.json`: comparisons against the pre-refactor native binary.
- `native-metadata-roundtrip.json`: direct ROSilicon metadata and signature verification.
- [Root layout verification](root-layout.md): clean build/tests after relocation,
  retained inputs, and the remaining manual Git attachment step.
- [Initial direct parity run](original-parity-initial.md) and its
  [JSON report](original-parity-initial.json): 32 original/native comparisons,
  four decoding directions and the remaining container differences.
- [Container corrections](original-parity-container-fixes.md) and its
  [JSON report](original-parity-container-fixes.json): fixes for the three
  initial differences, rerun parity, and macOS regression/sanitizer validation.
- [Expanded parity](original-parity-expanded.md) and its
  [JSON report](original-parity-expanded-reviewed.json): 374 cases, effective
  dictionary assertions, boundary/media/solid/password coverage and option fixes.
- [Solid witness recheck](solid-witness-recheck.json): current checked-in `ALL`
  payloads versus the pinned direct original-generated archives.

- [C reference gate and replay](c-reference.md): 731 normalized archive matches,
  16 separate full-path cases and 2,988 passing cross-decoding checks. Links the
  frozen reference, acceptance replay and deliberate scope differences for Rust.
  The completed corpus report records its checkpoint/resumed execution segments;
  historical incomplete and failing runs remain preserved separately.
