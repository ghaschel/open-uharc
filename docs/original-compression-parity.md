# Original-compression parity: declared C baseline coverage

This is the historical C baseline specification. References to Make/Python
harnesses describe that checkpoint. Ongoing Rust fixture generation and replay
use the [developer commands](../tools/uharc-dev/README.md); the
[C reference guide](../references/c/README.md) records the retained baseline.

Broader parity means comparing the native encoder's actual compressed bytes
against a pinned original UHARC 0.6b executable across an explicit, reproducible
matrix. Equal sizes and successful extraction are insufficient: different
compressed streams can represent exactly the same files.

This document defines the validation milestone. The declared macOS gate now
passes 731 complete normalized archive comparisons, plus 16 separately scoped
full-path interoperability cases: 2,988 passing cross-decoding checks in total.
It includes the 374-case expansion, 224 CLI/transition cases and 133 independent
corpus/witness cases. The [C reference record](validation/c-reference.md) records
the freeze, acceptance replay and intentional scope differences. See the
[initial results](validation/original-parity-initial.md),
[container corrections](validation/original-parity-container-fixes.md), and
[expanded coverage](validation/original-parity-expanded.md).

The pre-Rust gate is now scoped to **macOS ARM64**, as agreed on 2026-11-19.
Native Windows/Linux validation is deferred until after the Rust port and initial
improvements. Keep the fixtures portable so that later platform checks can reuse
the same evidence; those checks do not block starting the Rust migration.

## Reference available on this Mac

The installed Homebrew `muharc` supplies both required external tools:

- Original executable: `/opt/homebrew/opt/muharc/libexec/muharc/uharc.exe`
- Compatibility runner: `/opt/homebrew/opt/muharc/libexec/muharc/wibo`

On 2026-11-19, running the original through Wibo and Rosetta returned the UHARC
0.6b banner successfully. Its SHA-256 is
`a473281bce53d0dae8dc563eb2e20aee99476833dc3d4b2929bf576b8e368e1c`,
matching the packed original in `docs/upstream/SHA256SUMS`. The runner hash is
`5576a5088c13d05f2d37dbb6ac92f96eb16ba6d94399ae5917ade88f9b22742c`.
The wrapper help mentions 0.6a, but the actual executable banner and hash identify
the required 0.6b reference. This check establishes availability, not expanded
compression parity. No additional binary upload is currently needed.

## Implementation order

1. **Build the direct comparison harness.** Run both encoders on identical,
   deterministic inputs and options; run the original twice to verify repeatable
   regions. Extend the current comparison beyond single unencrypted files and
   produce per-region mismatch reports under the contract below. Hash the actual
   original, runner and inputs used for every reference-generation run.
2. **Reproduce the documented differences first.** Compare fresh solid ALZ output
   in `-m1/-m2/-m3` and empty-file headers. Check member order, effective settings
   and reference provenance before attributing a mismatch to a codec. Minimize
   each genuine failure, fix its cause and retain the original-generated fixture.
3. **Cover every codec and relevant option.** Add exact RLE/LZ78 output checks,
   then effective dictionary sizes, automatic sizing, dictionary/MM toggles,
   password/header encryption, and legacy path/name tables. Include single and
   solid streams; use the detailed matrix below to select interacting cases.
4. **Exercise state transitions and larger inputs.** Generate reproducible cases
   around window, dictionary, code-width, pruning, run-length and model boundaries.
   Add mixed/empty/reordered solid members and a versioned independent corpus
   large enough to activate the intended codec paths.
5. **Confirm decoding and stability.** For each required case, verify both
   encoders' output with both decoders and compare complete extracted file sets
   and hashes. Run the macOS regression, metadata and sanitizer checks separately.
6. **Freeze the C reference.** Publish the passing manifest, fixtures, source and
   binary identities, reports and any explicitly excluded non-codec fields. Use
   that frozen baseline for each Rust module's output and performance comparisons.

Step 1 is implemented in `tests/test_original_parity.py`, now with 26 harness
regression checks. The initial run found 32/32 equal payloads and
128/128 passing decoding checks, but 0/32 complete normalized archive matches.
The three reproduced differences in step 2 are now fixed: local DOS timestamps,
empty-stream headers and source-search directory tables. Focused original
fixtures and native timezone regressions are part of `make test`. The broader
matrix now includes all effective dictionary sizes, selected codec transitions,
larger generated streams, media switches, passwords and order ties. Steps 3–5
add the CLI/transition matrix, independent corpus, retained codec regressions,
full cross-decoding, regular/sanitized checks and a byte-identical clean rebuild.
Step 6's frozen evidence and replay are recorded in the C reference report. Current
solid ALZ witnesses match fresh original payloads; their historical creation
commands have not been reconstructed.

## Existing evidence and known gaps

| Existing check | What it establishes | What remains outside that check |
| --- | --- | --- |
| `test_parity.py`: 72 saved comparisons | Exact payload, CRC table and names for 12 inputs in six modes | RLE/LZ78, solid streams, broad option combinations; timestamp attributes and most header fields are not compared |
| `test_original_compat.py`: 19 cases, 38 directions | Original and native decoders recover the expected file sets and SHA-256s | Exact encoder output is not asserted |
| LZ78: 26 cases, 52 checks | Original fixtures decode and native archives round-trip; optional original decoder checks | Encoding bytes are not asserted equal to the original |
| Refactor comparison: 179 cases | The renamed/split C implementation matched the earlier native implementation | That earlier implementation is not the original UHARC encoder |
| Direct original/native harness: 32 initial cases after container corrections | Complete normalized archive matches, repeatable reference output, matching payloads and all four decoding directions | Full dictionary/boundary/real-world coverage is still pending |
| Saved container fixtures and native timestamp regressions | Empty headers in eight modes, explicit/wildcard/recursive/reversed directory groups, full-path source spellings, and seven local-time vectors | Exhaustive CLI grouping and historical timezone edge cases |
| Expanded original/native matrix: 374 cases | 374 complete normalized matches and 1,496 decoding checks across all dictionary sizes, selected boundaries, media, passwords and solid ties | Larger independent real-world corpus, remaining CLI interactions and deeper codec transitions |
| Declared final C gate: 731 exact cases + 16 full-path cases | All normalized comparisons pass; all 2,988 cross-decoding checks pass; source, binary, saved original archives and reports are frozen | Exhaustive inputs/option combinations, documented native CLI/metadata differences, memory-budget guarantees, and deferred Windows/Linux execution |

The earlier rows describe their historical scope. The final row and linked C
reference record define the completed comparison gate; finite passing coverage
does not establish equivalence for every possible input or CLI invocation.

The old format notes described different solid `ALL__m1/m2/m3` payloads. A
[direct recheck](validation/solid-witness-recheck.json) of the current six `ALL`
fixtures against verified original-generated archives found matching payloads
and file CRC tables in every mode. This closes that payload discrepancy for the
current files, without reconstructing their historical creation commands. The
initial run's empty-header differences are also fixed and covered by a pinned
original-generated fixture.

## Comparison contract

1. Pin hashes for the original executable, compatibility runner and patch, input
   files, and generated reference archives. Record the native source revision,
   compiler/options, OS/architecture, complete arguments, working directory,
   file order, environment and generator seeds.
2. Use native `--metadata=off` for the legacy comparison. The original never
   receives that native-only switch. Test the new metadata extension separately;
   it intentionally changes archive bytes and has no original counterpart.
3. Fix file names, timestamp values/precision, legacy attributes, locale and time
   zone. Remove inherited `UHARC_OPT` and experimental `UHA_*` overrides. Use
   explicit file lists to isolate encoding from OS glob and enumeration rules.
4. Run the original more than once to establish repeatability. Compare payload
   bytes, CRCs, member order, names and decoded header fields. Fail on any
   unexpected difference; report the first differing offset and both hashes.
5. Compare the complete archive where all relevant fields can be controlled.
   Otherwise list each excluded field and why. Creation-time fields and their
   dependent checksums may be normalized explicitly; never discard an entire
   header or trailing block merely to make a comparison pass. For encrypted
   cases, account for encryption/checksum dependencies before normalizing fields.
   Label those results as payload or normalized identity, not whole-file identity.
6. Independently extract both encoders' archives with both decoders. Compare the
   complete member set, order where relevant, sizes and content hashes. Native
   round trips alone can conceal matching encoder/decoder mistakes.

Direct Wibo comparisons run in `TZ=UTC`. The installed runner double-adjusts
member timestamps outside UTC; this is not the native timestamp contract.
`test_legacy_timestamps.py` independently checks local civil time, daylight
saving offsets, date rollover and DOS two-second precision. The metadata
extension retains absolute timestamps separately. See the correction report
for the original API evidence and observed runner behavior.

## Required coverage

Use a manifest of individually named cases. Start with the existing corpus and
known divergences, then add the following dimensions. Exercise all supported
values in their relevant codec; use selected interacting combinations rather
than multiplying every dimension into an impractically large Cartesian product.

| Dimension | Required cases |
| --- | --- |
| Modes | Store `-m0`, ALZ `-m1/-m2/-m3`, PPM `-mx`, LZP `-mz`, RLE `-mr`, LZ78 `-mw` |
| Dictionaries | Every distinct effective size supported by each codec, including automatic selection and the 32 MiB maximum where supported; inputs that actually cross the selected window size; `-md+/-md-` where applicable |
| Input patterns | Empty and one-byte inputs; all byte values; long runs; repeated phrases; periodic and structured records; seeded random data; alternating compressible/incompressible regions |
| Solid archives | One and many members; identical, similar and unrelated members; empty members mixed with data; varied explicit order, names/extensions, equal-size ties, and patterns continuing across member boundaries |
| Filters and detection | `-mm+/-mm-`; supported raw audio/image layouts; valid and near-miss signatures; mixed media/text/executable content; verify that fixtures actually activate the intended path |
| Passwords | None and fixed test passwords; `-ph+/-ph-`; both single and solid archives; compare legacy encrypted regions as well as cross-extraction |
| Legacy container/CLI | Relative/full/no-path modes, nested directories, entry-count encoding boundaries, explicit file lists and exclusions, and source selection differences recorded separately from codec differences |
| Codec boundaries | One byte below, at and above dictionary/window and buffer transitions; LZ78 code-width growth, pruning/reset and run-length transitions; ALZ/PPM model transitions and multimedia chunk edges, tied to actual implementation constants |
| Larger independent inputs | Versioned source trees, text/structured data, executables, raw media, and already-compressed data; tens to hundreds of MiB within original executable limits; publish content hashes and redistribution provenance |
| Platform for this gate | macOS ARM64 native C versus original UHARC 0.6b through Wibo/Rosetta; retain fixtures for Windows/Linux testing after the Rust port and initial improvements |

Tiny inputs with a large dictionary option do not establish large-dictionary
coverage: automatic sizing may select a much smaller dictionary. Record the
effective header method/order and whether the intended state transition occurred.
Likewise, the deliberate literal-dot `*.*` behavior and new filesystem metadata
semantics must not be mislabeled as original CLI equivalence.

## Completion criteria before Rust migration

- All required manifest cases run and pass; no known unexplained payload or
  semantic header divergence remains in the declared matrix. A missing original
  executable, missing fixture, skipped case or zero-case run is not a pass.
- Reports distinguish exact file identity, explicitly normalized identity,
  payload identity and interoperability. Each mismatch gets a small reproducible
  fixture and a diagnosis; intentional exceptions narrow the compatibility claim.
- Preserve original-generated archives and hashes so ordinary regression tests
  do not require bundling or executing the historical binary. Keep the original
  executable external and available for deliberate reference regeneration.
- macOS metadata restoration, bounds, malformed-input handling and sanitizer
  checks pass separately. They are additional stability gates, not proof of
  encoder parity. Native Linux/Windows validation is deferred as described above.
- Freeze the tested C revision and its evidence before moving codec behavior to
  Rust. Subsequent compression improvements belong in a distinct mode or stage
  with their own compatibility and size/speed/memory measurements.

“100%” means every case in this published matrix passes. It cannot mean proof
over every possible input file. See the [roadmap](roadmap.md) for migration order
and [development record](development.md) for what has actually been tested.
