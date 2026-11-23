# C reference for the Rust migration

This is the historical freeze/acceptance record. Its Make/Python commands belong
to the frozen C checkout. For the maintained Rust workflow and retained comparison
binary, see [C reference preservation](../../references/c/README.md) and the
[developer commands](../../tools/uharc-dev/README.md). All 403 source snapshot
files have since been verified against Git commit
`4170fe74aac125a89a0fbc55846a04c774248175`; the original records below are unchanged.

Status: the declared macOS gate passes and the C reference is frozen. All 731
normalized archive comparisons and 2,988 cross-decoding checks passed. Bundle
verification passed for all 741 artifacts. The clean-rebuilt binary passed all
66 offline acceptance replay cases without original UHARC or Wibo. Steps 3–6
are complete; this is the reference for the Rust migration.

## Declared gate

The declared gate comprises 731 complete normalized archive comparisons and 16
separate full-path interoperability cases. Each comparison creates original
UHARC output twice, creates native output once, and tests/extracts both archives
with both decoders. Expected extracted paths, sizes and hashes come from pinned
inputs and explicit selection mappings, independently of either encoder.

| Matrix | Cases | Scope |
| --- | ---: | --- |
| Expanded | 374 | All eight modes, effective dictionaries, synthetic transitions, multimedia, passwords and solid order |
| Gate complement | 224 | Lists/exclusions/path modes, empty directories, entry counts, buffer/media boundaries |
| Independent corpus | 133 | Twelve full Silesia members in eight modes, mixed solid and ZIP inputs, twenty reduced PPM witnesses and one ALZ prefix |
| Full paths | 16 | Eight modes with explicit/recursive selection; Windows drive-prefix differences retained |

The Silesia files total 211,938,580 bytes. The publisher ZIP is 68,182,744 bytes;
its SHA-256 and every member's SHA-256, size and publisher MD5 are pinned in
`tests/fixtures/parity/silesia.lock.json`. Fetching verifies all members before
writing outputs and rejects changed files. Third-party corpus bytes and large
reference archives stay in ignored build storage.

Only archive creation date/time and their dependent header checksum are
normalized. Compressed payloads, CRCs, names, attributes and all other semantic
header fields must match unchanged. No password ciphertext is discarded.
The native-only metadata extension is disabled for these comparisons and has
its own regression tests.

## Reports

- [Expanded matrix](original-parity-verified-expanded.json): complete, 374/374 matches.
- [CLI/transition complement](original-parity-verified-gate.json): complete, 224/224 matches.
- [Independent corpus](original-parity-resumed-corpus.json): complete, 133/133 matches and 532 decoding checks.
- [Full-path interoperability](original-parity-verified-full-path.json): complete, 16/16 cases and 64 decoding checks; zero normalized whole-archive matches.
- [Sanitized PPM/ALZ witnesses](original-parity-verified-sanitizer-witnesses.json): complete, 21/21 matches and 84 decoding checks.

The corpus report combines [105 completed checkpoint cases](original-parity-verified-corpus-checkpoint.json)
and [28 cases rerun after a connection interruption](original-parity-resumed-corpus-tail.json).
Assembly verifies identical source/native/oracle hashes, manifest and comparison
rules, a disjoint complete case set, all results and every saved original hash.
The combined report records each segment's hash and case IDs and the resumed
process's successful exit. The incomplete original report remains preserved.
Earlier `original-parity-final-*` reports describe the prior binary and retain
its failures; they are historical evidence, not inputs to this frozen reference.

## Recorded build and stability checks

The regular suite, ASan/UBSan suite and twenty-one sanitized PPM/ALZ witnesses passed.
A full rebuild and test run from the extracted source snapshot also passed;
the rebuilt binary matches the workspace binary byte for byte. The check
commands, complete dependency inventory and log hashes are recorded in
[c-reference-checks-verified.json](c-reference-checks-verified.json).

- Source/dependency SHA-256: `51bd49b71d0c6099403ff321023af013e454e8a832820b0368fa08255e4f0f8b`.
- Native/rebuilt binary SHA-256: `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000`.
- Apple Clang 21.0.0 (`clang-2100.4.1.1`), `-O3 -fno-strict-aliasing`,
  ARM64, deployment target macOS 11.0; validation host macOS 27.2.1.

The original UHARC and Wibo hashes are pinned in every manifest/report.
No Git revision is claimed: the repository attachment remains in
`local-inputs/repository-git`; this baseline identifies actual source and binary
contents independently of that pending attachment.

## Corrections made before freezing

- Correct source-prefix stripping, exclusion searches and empty-directory
  retention, with explicit independent selected-file expectations.
- Restore legacy empty directories through rooted filesystem operations;
  preserve hidden names, benign path components and POSIX umask behavior.
- Initialize all PPM last-symbol predictor banks, correct initial and final
  classification scans, and classify stereo channels using even/odd samples.
- Reuse the live multimedia predictors on private copies for cost simulation,
  preserving their symbol clock, phase and same-family history.
- Seed distance-cost simulation from the actual model and dictionary mask;
  stop neighbor lookup when a distance wraps to zero, as the original does.
- Let ALZ's multimedia-family fallback run when the first histogram gate fails,
  including when the winning literal family is 2. A seven-million-byte Samba
  prefix and a focused model-state regression preserve the counterexample. The
  same correction restores ZIP output identity in all three ALZ modes.

Sixteen compact original collection/PPM fixtures, a generated stereo witness,
twenty pinned Mozilla slices/prefixes, the Samba prefix and focused C state tests retain these
regressions. Original executables remain external; no historical binary is
bundled into the baseline.

## Deliberate limits

This is a finite macOS ARM64 gate. Native Windows/Linux execution remains
scheduled after the Rust port and initial improvements. No universal correctness,
compression-ratio improvement or performance comparison is claimed.

Full-path archives use POSIX names rather than original Windows drive prefixes.
They pass a separately reported interoperability contract, not normalized archive
identity. Native relative names also remove an initial `./`; a retained fixture
checks extraction semantics for that pre-existing behavior. Native POSIX dotfiles
map to the DOS hidden bit, while this Wibo exposes only the archive bit. Four
hidden-name fixtures pin that exact native attributes block and check name,
payload, CRC and extraction semantics separately.

Literal-dot `*.*`, literal-directory input, filesystem metadata and deduplication
of overlapping selectors remain native behavior. The exact matrix uses canonical
names and unique members. Original UHARC may retain duplicate members when
selectors overlap; duplicate-member CLI equivalence is not claimed. Legacy
archives default to `-ed-`; metadata archives retain empty directories by default.
An explicit `-ed+` or `-ed-` overrides that choice.

The accepted `-b` flag is still not a native memory-budget guarantee: the current
implementation builds complete streams in memory. Its tested values preserve
compressed output. Large-file/format limits and memory redesign follow migration.

## Regenerate the inputs and comparison reports

```sh
make -j8
python3 tests/generate_parity_matrix.py
python3 tests/generate_gate_matrix.py
python3 tests/fetch_parity_corpus.py
```

Run the direct harness once for each of `expanded`, `gate`, and `corpus` with
`--manifest tests/fixtures/parity/NAME.json`, a fresh `--report`,
`--artifacts`, and `--reference-dir`, the external original/runner paths from
[the parity specification](../original-compression-parity.md), and `--timeout 900`.
`--jobs 3` runs bounded independent cases in separate directories/processes;
reports remain ordered and checkpointed. These concurrent timings are not
performance benchmarks. Existing reports and references are never overwritten.

Run `tests/test_full_path_compat.py` separately. `make test` covers the local
regressions, metadata and malformed archives. `make -f Makefile.macos sanitize`
runs the same suite with ASan/UBSan. For strict UBSan failure exits, use
`UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`.

## Verify and replay the frozen reference

The published [index](c-reference-2026-11-19.json) is
`docs/validation/c-reference-2026-11-19.json`; the ignored bundle is
`build/parity/c-reference-2026-11-19/`. Keep the index
independently of a copied bundle. It pins the exact source, binary, original
archives, reports and check logs; verification compares every artifact against
that trusted inventory. Missing, modified or incomplete evidence is an error.
Development can continue in the working tree while this snapshot stays intact.

```sh
python3 tests/freeze_reference.py verify build/parity/c-reference-2026-11-19 \
  --index docs/validation/c-reference-2026-11-19.json
python3 tests/replay_reference.py \
  --baseline build/parity/c-reference-2026-11-19 \
  --index docs/validation/c-reference-2026-11-19.json \
  --binary build/macos-arm64/uharc \
  --report build/parity/replay-001.json
```

Replay needs the regenerated/downloaded inputs, but no original executable or
Wibo. It compares a candidate's normalized archives against saved original
bytes, then checks that the candidate tests/extracts both saved and new archives.
Use `--case 'corpus/mozilla-*'` for a subset; unmatched/empty selections fail.
A future Rust CLI can use the same command after implementing compatible flags.
Original-to-original and native-to-original checks remain in the frozen reports.

The [acceptance replay](c-reference-replay-2026-11-19.json) covers 66 cases with
the clean-rebuilt binary: all modes, empty/solid streams, encrypted lists,
excluded directories, the reduced PPM witnesses, full Mozilla and mixed-solid
PPM streams, and the Samba ALZ prefix. It completed with 66/66 passing cases
and process exit 0; candidate and trusted-index hashes match the frozen reference.

`source.tar.gz` contains source, build definitions, test scripts, compact fixtures,
existing corpus references and required tooling. Extract as the testing user
with that user's primary group before running `make -j8 test`: metadata tests
correctly report failure when fixture ownership cannot be restored. Third-party
Silesia files are reproduced from the pinned fetcher rather than embedded here.
