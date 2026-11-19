# Native filesystem metadata extension, version 1

The native writer can preserve filesystem information that UHARC 0.6b's DOS
attributes do not represent. The extension is inside the `.uha` file, after the
legacy container. File data, codec selection and the compressed payload are
unchanged. Reading an archive without the extension keeps legacy behavior.

## Legacy framing and compatibility

Bit `0x08` of the decoded header's flags byte (offset 8, not the codec family at
offset 9) announces the extension. The normal header checksum and obfuscation
are recomputed. Version 1 writers emit UHA version 6.

The extension begins immediately after the legacy attributes block, at
`attrs_ofs + attrs_packed`; the equivalent boundary in a version 4 reader is
`attrs2_ofs + attrs2_packed`. There is exactly one extension and no extra bytes
after it. A set flag requires a valid extension, so removing even the whole
trailer is an error. Missing, truncated, unknown-version and corrupt extensions
are rejected before extraction changes the filesystem. Ordinary legacy archives
without the flag do not require a trailer.

This pre-extraction validation checks the portable format, integrity, object/link
relationships and paths. Interpretation of native ACLs, security descriptors,
stream names and other platform-specific attribute values is performed by the
filesystem backend during restoration. Unsupported or invalid native values are
reported explicitly; they can leave contents extracted with incomplete metadata.

Experiments with the original Windows UHARC 0.6b executable found that its list,
test and extract commands ignore appended trailers of 273 bytes and approximately
1 MiB, with and without password/header encryption. The original also ignores
the new flag. It reads the ordinary file members but does not restore the new
metadata or metadata-only objects. These tests do not establish compatibility
with every third-party reader or SFX executable.

Archives containing only directories or symlinks use a minimal 39-byte version 6
STORE core with zero members and zero packed/unpacked sizes. The native reader
supports this case. Original UHARC 0.6b fails to open a zero-member core; no fake
placeholder file is added to conceal that limitation.

## Extension header

All integers are unsigned little-endian unless explicitly stated otherwise.
Offsets are relative to the start of the extension.

| Offset | Bytes | Meaning |
|---:|---:|---|
| 0 | 8 | Magic: `55 48 41 4d 45 54 41 00` (`UHAMETA` plus NUL) |
| 8 | 2 | Version: 1 |
| 10 | 2 | Header size: 52 |
| 12 | 4 | Flags: bit 0 means password encryption; all other bits must be zero |
| 16 | 8 | Stored compressed body length |
| 24 | 8 | Uncompressed body length |
| 32 | 4 | Number of object records |
| 36 | 4 | CRC32 of serialized legacy core, including its updated header |
| 40 | 4 | CRC32 of uncompressed body |
| 44 | 4 | CRC32 of stored body, after encryption if enabled |
| 48 | 4 | CRC32 of header bytes 0 through 47 |

CRCs use the existing standard IEEE/zlib CRC32, not the alternative UHARC payload
CRC variant. Core CRC starts at the UHA signature and ends immediately before the
extension. A preceding SFX stub is excluded. Read and verify this CRC before
decrypting the core because the checksum covers its serialized ciphertext.

Version 1 always compresses nonempty bodies with the existing LZP order 17 codec,
without member boundaries. Codec progress callbacks are paused for this work.
An empty body has zero stored length and zero records. Both stored and decoded
bodies are limited to 256 MiB, record counts to 1,000,000, and each path/name/link
string to 65,535 bytes. Integer bounds are checked before allocation/decompression.

## Object records

Each record starts with this fixed 92-byte prefix, followed by its path bytes,
link-target bytes, and attribute records in that order. Strings have no terminal
NUL; embedded NUL is invalid. Paths retain their source spelling, while validation
and output use the normalized relative spelling described below.

| Offset | Bytes | Meaning |
|---:|---:|---|
| 0 | 4 | Total record length, including this prefix and all attributes |
| 4 | 4 | Kind: regular file 1, directory 2, symbolic link 3, hard link 4 |
| 8 | 4 | Platform: POSIX 1, macOS 2, Linux 3, Windows 4 |
| 12 | 4 | Present-field bitmap |
| 16 | 4 | Core member index, or `0xffffffff` for directories/symbolic links |
| 20 | 4 | POSIX permission bits, restricted to `07777` when present |
| 24 | 4 | Numeric UID |
| 28 | 4 | Numeric GID |
| 32 | 4 | Windows attributes |
| 36 | 8 | Native filesystem flags |
| 44 | 12 | Access time: signed two's-complement Unix seconds, then nanoseconds |
| 56 | 12 | Modification time, same representation |
| 68 | 12 | Birth time, same representation |
| 80 | 4 | Path byte length |
| 84 | 4 | Link-target byte length, zero for regular files/directories |
| 88 | 4 | Attribute count |

Present-field bits are mode `0x01`, owner `0x02`, access time `0x04`, modification
time `0x08`, birth time `0x10`, native flags `0x20`, Windows attributes `0x40`, and
directory symbolic-link type `0x80`. Unknown bits and nanoseconds of 1,000,000,000
or more are invalid. The link-directory bit is valid only for symbolic links.
Capture-only inode/device identity, link count and file length are not serialized.

Each attribute begins with a 20-byte prefix: platform `u32`, kind `u32`, name
length `u32`, and value length `u64`, followed by name bytes and arbitrary binary
value bytes. Kinds are extended attribute 1, ACL 2, Windows security descriptor 3,
and named stream 4. Zero-length values are supported. Names must be nonempty,
NUL-free and at most 65,535 bytes. Attribute counts are bounded to 1,000,000 per
record and their full representation must fit the 256 MiB body limit. Platform
tags preserve unsupported native information without pretending it translates
automatically to another operating system.

An object cannot contain duplicate attribute keys: the platform, attribute kind,
and exact name bytes together identify a key. Duplicates are rejected before
restoration, even when their values are identical. Native naming equivalences
beyond exact byte equality remain subject to the destination platform's checks.

## Validation and output names

Each core member must have exactly one regular-file or hard-link metadata record;
the record index and normalized path must match the core table. Directories and
symbolic links have no core member. Duplicate normalized paths are rejected. An
explicit ancestor record must be a directory, so a file or link cannot act as
the parent of an extracted child. Missing explicit directory ancestors are allowed.

Normalization turns either slash into `/`, drops repeated separators and `.`
components, and rebases leading slashes or a Windows drive prefix under the output
root. Empty results, `..` components anywhere, and remaining colons are rejected.
Colon rejection prevents interpreting a path as an NTFS alternate stream. Hard-link
targets use the same rules and must resolve to a regular-file record with an
identical core member size and CRC. Symbolic-link targets are literal, nonempty
strings and may contain `..` or absolute paths; extraction must never follow these
links when creating other objects. Filesystem backends enforce no-follow output
operations and report platform-specific restoration failures.

## Password protection

When a core uses password protection, the extension body is encrypted even with
`-ph-`. Names, link targets, attributes and streams in the extension therefore
receive the same legacy level of confidentiality. The unencrypted extension
header contains lengths, counts and checksums.

The extension uses the existing legacy password-table/stream algorithm with the
derived password string `UHARC metadata v1 XXXXXXXX:` followed immediately by the
user password. `XXXXXXXX` is the uppercase, eight-digit hexadecimal core CRC.
This separates its stream from the payload and header streams; it is not a new
cryptographic security claim. Encryption follows compression; the same transform
decrypts before decompression. The legacy algorithm is neither a modern password
KDF nor authenticated encryption. CRCs detect accidental corruption and normally
wrong passwords; they do not provide protection against deliberate tampering.

## Unit validation

The test covers plain/password/`-ph-` round trips, SFX CRC boundaries, negative
timestamps, binary and empty attributes, empty-directory archives, every-byte
trailer corruption/truncation, missing trailers, resource limits, malformed
records, traversal, duplicate paths, non-directory ancestors, hard-link targets,
and member coverage/mismatches. From the repository root, a standalone build is:

```sh
mkdir -p build/metadata-development
cc -std=c99 -O1 -g -Wall -Wextra -Isrc -Isrc/uha04 \
  tests/test_metadata_format.c src/metadata.c src/crypto.c src/crc32.c \
  src/progress.c src/archive_writer.c src/container.c src/lzp.c \
  src/lzp_model.c src/rangecoder.c src/rle.c src/uha04/*.c -lm \
  -o build/metadata-development/test_metadata_format
build/metadata-development/test_metadata_format
```
