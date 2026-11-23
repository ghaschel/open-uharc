# Rust behavior test coverage

Task 23 preserves the executable and API assertions below in Cargo tests. Fixture
archives, source hashes, seeds, boundary lengths and expected failure outcomes
remain independent of the implementation under test. Previous Python/C sources and Makefiles were retired after replacement checks
passed. Their exact contents remain recoverable through the verified retirement
inventory; the maintained workflow uses Cargo and Rust.

| Previous suite | Cargo replacement | Preserved contract |
| --- | --- | --- |
| `tests/test_all.py` | CLI `corpus` | Every upstream archive integrity/extraction check, password choice, known original bytes and full-path extraction |
| `tests/test_roundtrip.py` | CLI `corpus` | 24 source/mode round trips |
| `tests/test_parity.py` | CLI `corpus` | Original payload, CRC and name regions; explicit legacy metadata opt-out |
| `tests/test_corrupt_archives.py` | CLI `corpus` | 56 truncation/damage cases, nonzero exit without panic/crash |
| `tests/test_legacy_container.py` | CLI `reference_fixtures`, `selection` | All eight empty modes, four collection layouts, original normalized bytes and eight full-path/current-directory variants |
| `tests/test_legacy_timestamps.py` | CLI `reference_fixtures` | Seven literal civil-time expectations, UTC/São Paulo/Berlin, DST, date rollover and restored epoch precision |
| `tests/test_encoder_options.py` | CLI `reference_fixtures` | All 14 original archives, input hashes, effective header settings and normalized bytes |
| `tests/test_cli_selection.py` | CLI `reference_fixtures`, `selection` | All 16 original fixtures; exact hidden-attribute and leading-dot exceptions; output directory/file trees; umask, collisions and rooted empty directories |
| `tests/test_lz78.py` | CLI `lz78_fixtures` | All 26 original vectors, 52 decode/encode directions, LCG seed, six dictionary limits, run transitions, long-phrase compression and solid members |
| `tests/test_cli_progress.py` | CLI `terminal_progress` | Real PTY intermediate percentages while child is alive; positive duration, actual input/output sizes, quiet output and clean redirected output. Python `Random(188)` bytes reproduced in Rust and pinned by SHA-256 |
| `tests/test_directory_metadata.py` | CLI `directory_limits` | 255/256/257 directories, 65,535/65,536 limit, highest directory index, shared directory with 65,536 files, byte-length/name-table limits, sorted mixed paths and original 1,815-file bundle arguments |
| `tests/test_extraction_paths.py` | CLI `directory_limits` | Unix/DOS absolute rebasing, all four parent-traversal patterns, no escaped output and unchanged source sentinel |
| `tests/test_wildcard_cli.py` | CLI `selection`; engine `app::selection` | Directory/`*`/literal-dot/extension masks, recursion, exclusions, Unicode and extraction masks |
| `tests/test_cli_phase3.py` | CLI `commands`, `process`, `options`, `selection` | Banner/status, wildcard/listfile/exclusion handling, custom prefixes, overwrite, display/bpb, environment, `--`, no-match and SFX framing/extraction. A local opaque MZ stub replaces the formerly optional external stub; Windows execution is not implied |
| `tests/test_metadata_cli.py` | CLI `metadata_cli` | All 14 original behaviors, including trailer rejection before writes, metadata-only archives, all codecs, links, skipped targets, move safety, binary/empty xattrs and resource forks |
| `tests/test_metadata_windows.py` | CLI `windows_metadata`; engine `metadata_windows` | Protected DACL, Unicode, attributes, precise times, file/directory streams, hardlinks, atomic failed replacement, relative/dangling/cyclic links and source/destination junction rejection. Native execution deferred; cross compilation is separate evidence |
| `tests/test_rust_process.py` | CLI `process` | Inherited default and ignored SIGPIPE, plus raw arguments, password stdin, logging, pause EOF and exit statuses |
| Linked C CRC/RLE oracle | Core `raw_oracle`, `crc32`, `rle_encode`, `rle_decode` | 582 independently frozen C inputs/outputs; three initial CRCs; encoded identity; decode success/error status and output prefixes; boundary/generated streams |
| `tests/test_progress_api.c` | Core `progress`; engine `operation_isolation` | Stage ordering, pause/resume, all modes, payload identity, callback reentrancy and independent concurrent jobs |
| `tests/test_lz78_api.c` | Core `lz78` | Raw reference vectors, dictionaries, malformed/truncated input, reset and independent jobs |
| `tests/test_alz_state.c` | Core `alz_state`, `alz_decode`, `alz_encode` | Initial models, multimedia decisions and independent frozen model/payload witnesses |
| `tests/test_ppm_state.c` | Core `ppm_state`, `ppm_decode`, `ppm_encode` | Predictor initialization, dictionary wrapping and frozen model/stream witnesses |
| `tests/test_metadata_format.c` | Engine `metadata_format`, `archive_read`, `archive_write` | Independent serialization, encryption, corruption/truncation, bounds, record/member/link validation |
| `tests/test_metadata_posix.c` | Engine `filesystem`, `metadata_posix` | Modes, links, xattrs, ACLs, times, flags, safe publication, alias/race rejection and failure cleanup |
| `tests/test_filter_inputs.py` | Developer tool `fixtures`; core `transforms` | Original valid/near-miss media dimensions, both executable byte orders, filter activation and reversible bytes; no dynamically compiled C library |
| `tools/validation/test_rust_cli.py`, `test_rust_api.py` | `cargo test --workspace --all-features` | All maintained behavior tests execute Rust binaries/APIs without Python, linked C oracle or C test compiler |

The old negative count, null pointer and ownership-out-slot assertions are
retired with their removed C interfaces. Rust slices cannot represent negative
counts or nonzero-length null buffers, and owned results cannot publish a dangling
allocation. Observable empty-input, failure-prefix, allocation-error and serialized
field-limit behavior remains covered above.

Parity orchestration, frozen-reference validation, corpus fetching/generation,
reference comparisons, benchmarks, and research-export tools belong to Tasks
24–26. Their Python test files are not silently treated as migrated behavior tests.
Tasks 24–26 now provide Rust audit/fixtures/parity/benchmark/package commands,
including all 86 portable recipes, LZ78 imports, tail variants and pinned ZIP
corpus import. Old/new parity decisions were compared before retirement; original
full-path comparisons pass 16 cases/64 decoding directions. Research Java export
hooks remain; one-time map regrouping retired with its source checkpoint.

Normal commands:

```sh
cargo test --workspace --all-features --locked
cargo test --workspace --all-features --locked --release
```

OS-specific fixture calls in Rust tests create PTYs, set child-only umasks/signals,
or prepare native metadata. These calls exercise host APIs; they do not compile
or link project C implementations.

Task 27 additionally preserves the complete 103-archive original 0.4 corpus in
`tests/fixtures/rust-native/legacy04/archives/`. `legacy04_corpus` tests and extracts
every archive and compares the exact file-name/hash map with the independently
recorded C output. This replaces the one-time task16/17 corpus replay and covers
all 14 historical PPM failures through the final CLI. Archive SHA256/Git blob IDs
and source URLs remain in its manifest; no expectations came from the candidate.
