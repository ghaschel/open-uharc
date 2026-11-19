# Function naming and module organization implementation plan

**Goal:** Give the native implementation and original-binary analysis meaningful
function names and responsibility-based C modules without changing codec behavior.

**Scope:** Both native source and Ghidra analysis, confirmed by the user.
The user requested execution; proceed with the refactor and validation.

**Architecture:** Preserve public C APIs and state lifetimes. Split native files
into independently compiled modules with private interfaces. Preserve original
binary addresses in a function catalog, apply evidence-backed names in Ghidra,
and generate grouped analysis exports separately from compilable source.

**Constraints:** Keep every codec, CLI option, optional experiment, checksum,
reference fixture, and bitstream behavior. Do not invent meanings for uncertain
decompiler artifacts. No commits, remote changes, or publication in this task.

## Work and checks

- [x] Catalog and split ALZ orchestration: decoder, search/parser, cost/prepass,
  diagnostics, and encoding responsibilities. Keep public codec APIs.
- [x] Catalog and split application code: CLI options, filesystem/output,
  commands, and archive metadata writing. Preserve command behavior.
- [x] Catalog and split legacy 0.4 decoders along model, I/O, range-coding,
  and prediction boundaries. Preserve public legacy entry points.
- [x] Catalog remaining codec helpers and rename opaque private functions.
  Retain names already describing their behavior accurately.
- [x] Analyze all 515 Ghidra functions, recording proposed name, responsibility,
  confidence, and evidence. Apply supported names while retaining addresses.
- [x] Export named Ghidra functions into responsibility-based analysis `.c`
  files, retaining original exports for comparison.
- [x] Integrate build dependencies and update the navigation/code map.
- [x] Run the default suite, original-binary cross-tests, and sanitizer suite.
  Compare native output against the preserved pre-refactor executable.

## Review focus

- Shared mutable state must still have exactly one definition and retain its
  initialization/reset lifetime after moving into separate translation units.
- Alternate experiment flags and compiler guards must not be lost by moving
  only the default preprocessed function bodies.
- Static helper renames must update declarations, callbacks, and all callers.
- Legacy 0.4 support needs separate coverage beyond the default 0.6 corpus.
- Ghidra metadata and helper names must remain traceable to the original
  addresses; probable interpretations must not be presented as proven facts.

The pre-refactor native executable is saved in `build/refactor-baseline/uharc`.
The original unpacked Ghidra project is backed up in
`build/refactor-backups/ghidra-unpacked/` before any name changes.

Completed on 2026-11-18. See [validation.md](validation.md) for the measured
results, hashes, and limits, and [../roadmap.md](../roadmap.md) for the next gates.
