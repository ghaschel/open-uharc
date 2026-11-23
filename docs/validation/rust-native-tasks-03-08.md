# Rust-native Tasks 3–8 acceptance

Completed on 2026-11-20. The safe core owns progress controllers, range coding,
RLE payloads, reversible filters, crypto streams and LZ78 dictionaries. Production
archive dispatch uses the new implementations. The core forbids unsafe code.

Validation: 44 release workspace tests, 33 debug core tests, core Clippy with
warnings denied, formatting and host compilation passed. The broad replay passed
629 normalized archive comparisons with test/extraction checks. After final
cleanup, 143 overlapping cases passed on the final binary across two resumed
checkpoints. Only archive creation time and its dependent checksum are normalized.
Original LZ78 vectors, metadata, corruption, CLI progress and reference decoding
also passed; exact commands and binary/source hashes are in the [JSON record](rust-native-tasks-03-08.json).

Production cross-compilation passed for Intel macOS, Windows MSVC, Linux x64 and
Linux ARM64 using cached standard libraries and offline dependencies. This does
not claim runtime testing on Windows/Linux.

Median CLI wall time in seconds, six measured runs after warmup, 12 MiB mixed
Silesia input, sequential rotated order:

| Mode | C compress | Starting Rust compress | Candidate compress | C extract | Starting Rust extract | Candidate extract |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| mr | 0.03854 | 0.06164 | 0.03691 | 0.02254 | 0.04068 | 0.02710 |
| mw | 0.31265 | 0.31042 | 0.32547 | 0.12529 | 0.12624 | 0.12460 |
| mz | 0.47507 | 0.48802 | 0.47647 | 0.50624 | 0.48837 | 0.49714 |
| mx | 5.22937 | 5.61802 | 5.68895 | 2.33591 | 2.41389 | 2.40641 |
| m3 | 2.83299 | 2.91731 | 2.89304 | 0.39175 | 0.37527 | 0.37314 |

RLE/LZ78 rows use the final binary. Other rows precede formatting, a test-only RLE
adapter guard and a LZ78 format-validation guard. Raw samples, input and binary
hashes are retained. Small timing differences are provisional. RLE benefits from
removing a compressed-output copy and a direct single-byte decoder path; its
encoder token algorithm is unchanged. RLE compression peak memory fell by about
12 MiB. PPM temporarily incurs an approximately 2 MiB output copy until Task 15.

Remaining boundaries include legacy model-specific decoder arithmetic, model
state and CLI globals, and private allocation adapters for unmigrated codecs.
See the [inventory](../refactoring/rust-native-inventory.md). This is completion
of Tasks 3–8, not completion of the entire Rust-native redesign. Tasks 9–13 are
the next authorized batch.
