# Performance step 6: archive buffer ownership

Date: 2026-11-23. Baseline: the accepted step 5 build, SHA-256
`63fb2e480a125edda21be126f58c5a0eeafa61eb4a19423af28d873fd758c969`.

Archive creation now returns its assembled buffer directly to the CLI, reuses
the codec's payload allocation for framing, and validates metadata before
password encryption. The wire format and codec algorithms are unchanged.

## Changes and preserved behavior

| Creation stage | Previous behavior | Current behavior |
| --- | --- | --- |
| Archive framing | Allocate a second buffer and copy the payload into it | Reserve any required extra capacity in the payload buffer and shift it by the 39-byte header width |
| In-memory result | Copy the completed archive through a `Cursor<Vec<u8>>` | Return the owned `Vec<u8>` from `encode_archive` |
| Ordinary CLI output | Copy the archive into an empty SFX-prefix buffer | Move the archive buffer when no stub is present |
| Metadata coverage validation | Clone the whole core archive and decrypt that clone | Validate the same stored names and checksums before encrypting the original buffer |

Framing still moves the payload to make room for the header, and an allocator
may move the allocation when additional capacity is needed. SFX creation still
joins the nonempty stub with the archive. Solid-input assembly, codec buffers,
archive reading and extraction are unchanged. This is not a zero-copy codec.

The public [`encode_archive`](../../crates/uharc-engine/src/archive/writer.rs)
API returns a validated owned result; `ArchiveWriter` continues to support
`Write + Seek` destinations and preserves write/flush error reporting. Its
implementation shares the same assembly function. The CLI reports writing
progress around actual filesystem publication instead of an intermediate
in-memory write.

The new buffer growth remains fallible, and byte movement uses safe Rust
slices. Metadata validation uses the authoritative serialized name tables,
including path-mode transformations. Validation and serialization still finish
before the first destination write. Password section boundaries, encrypted
headers, metadata checksums, SFX framing and atomic filesystem publication retain
their existing behavior. No dependencies or unsafe code are added.

Production edits are confined to the archive writer/export and CLI creation
path. Tests extend the independent C fixture assertions to the owned-result API
and check that invalid metadata causes zero destination writes for unencrypted,
payload-encrypted and header-encrypted archives.

## Measurements

Archive creation versus the previous Rust build (negative time changes mean
less time):

| Mode | Previous seconds | Current seconds | Time change | Peak RSS MiB, previous → current |
| --- | ---: | ---: | ---: | ---: |
| STORE | 0.01653 | 0.01383 | -16.3% | 54.17 → 30.18 |
| RLE | 0.03955 | 0.03902 | -1.3% | 41.58 → 41.62 |
| LZP | 0.42008 | 0.41339 | -1.6% | 45.48 → 41.09 |
| PPM | 3.56222 | 3.56660 | +0.1% | 82.03 → 82.02 |
| ALZ best | 3.20823 | 3.19829 | -0.3% | 121.45 → 124.15 |

STORE creation uses **16.3% less wall time** and **44.3% less
peak RSS** in this run. Its CPU median changes from
14.920 to 12.435 ms.
Compression-heavy modes are included to expose tradeoffs; small timing changes
should not be interpreted as improvements to their unchanged codecs.

Peak RSS does not improve in every mode: ALZ measures 121.45 → 124.15 MiB
(+2.70 MiB, about 2.2%). Its sample ranges overlap (119.98–124.16 MiB
baseline; 120.84–124.16 MiB candidate), so this run does not establish a
consistent increase, but it also does not support an ALZ memory-saving claim.

Against frozen C:

| Mode | C seconds | Current Rust seconds | Time change | Peak RSS MiB, C → Rust |
| --- | ---: | ---: | ---: | ---: |
| STORE | 0.01381 | 0.01317 | -4.6% | 42.21 → 30.15 |
| RLE | 0.03902 | 0.03922 | +0.5% | 53.08 → 41.59 |
| LZP | 0.53294 | 0.43168 | -19.0% | 45.02 → 41.12 |
| PPM | 6.47741 | 3.42491 | -47.1% | 96.20 → 82.14 |
| ALZ best | 3.07881 | 3.33448 | +8.3% | 128.94 → 121.64 |

These C comparisons include all earlier Rust changes, not just this step.
The measured executable SHA-256 is `34c33cdedf484984044413954e496caca5653760069c9195e9066940fb97e6eb`.
Extraction samples are controls: the decoder and extraction path were not changed.
All archive sizes and normalized hashes match their respective baselines; the
JSON retains those values and every raw sample.


The final CLI comparisons use 12 one-MiB Silesia prefixes, eight alternating
pairs, and one excluded warmup per executable and operation. Wall time includes
process startup; CPU time and peak RSS are measured per child. All timed
creations must produce equal normalized archives, and every extraction must
match independently hashed inputs. Only creation timestamps and their dependent
header checksum normalize away; verification is outside timing.

These standard benchmarks use `--metadata=off` and no SFX stub. The additional
metadata-copy/decryption saving is established by the changed ownership flow
and correctness tests, not a separate metadata-enabled performance claim.
Builds, tests and other agent-controlled heavy work do not overlap measurements.

Results apply to macOS ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO and one codegen
unit. The runner uses warm caches, without CPU affinity or fsync. Compare paired
measurements rather than absolute times from separate runs. Small timing changes
and very short STORE/RLE operations remain sensitive to system activity.

## Validation

- **731/731 frozen archive cases pass**, covering the full expanded, gate and
  corpus manifests and every compression mode. All normalized archives and
  serialized regions match. Frozen and new archives both verify and extract:
  **1,462/1,462 decoding checks**.
- **27 engine tests pass in both debug and release**, plus **21 CLI tests** in
  release (**75 final test executions**). These cover metadata format/filesystem
  behavior, concurrent jobs, SFX, selection, overwrite, process errors and live
  terminal progress.
- Formatting, workspace/all-target Clippy with warnings denied and `git diff
  --check` pass.
- Candidate and frozen-reference executable identities remain unchanged through
  replay and both final paired comparisons. All core sources/tests match the
  previous step; changes are limited to three engine source files and one test
  file, plus documentation.

The independent writer fixtures cover 20 combinations of path layout,
provenance and empty members, three plain/encrypted metadata archives, and two
directory-only archives. The new owned API is checked against those same bytes.
Existing all-mode, concurrent-operation, metadata, SFX, overwrite, error and live
progress tests remain active. The new invalid-metadata test checks paths,
coverage, member indexing and hardlink targets before any destination write.

No core codec implementation changed. Native Windows/Linux runtime validation
and new sanitizer runs are outside this scoped follow-up.

[Machine-readable evidence](rust-performance-06.json) retains source/executable
identities, preliminary and final paired samples, per-case parity outcomes and
test logs. Earlier validation reports remain unchanged.
