# Relationship to upstream UHARC

Our C implementation is a fork of [seb3773/uharc](https://github.com/seb3773/uharc),
starting at `9aa314bb53cb986f2ff4ae32d76199cf55920f4a`. It is not an independent
from-scratch implementation of every codec, nor the original source released
by UHARC's creator. The upstream author reconstructed the native C engine;
our work builds on it. The original upstream README is retained under
`docs/upstream/README.md`.

The distinction below was checked on 2026-11-20 using our source and upstream's
current README and source listing. Upstream continues to develop independently.
This is a description of our work and verified scope, not a complete diff of
every current upstream change.

| Area | Our fork's work |
| --- | --- |
| macOS | Native ARM64 build and local validation on Apple Silicon |
| Filesystem preservation | Metadata extension and platform backends for modes, nanosecond times, directories, links, attributes and ACLs; restoration failures are reported |
| CLI | Live progress and final statistics, plus directory/selection/extraction corrections |
| Codec correctness | LZ78 repair and retained PPM/ALZ regression fixes discovered against the original executable |
| Validation | Frozen original-archive references, 731 normalized comparisons, independent full-path scope, malformed inputs, sanitizer checks and reproducible source/build evidence |
| Organization | Named C functions, smaller responsibility-based modules, traceable Ghidra analysis and documented format behavior |
| Rust | Staged migration with exact tests; initially CRC32 and RLE, with a temporary bridge for remaining C behavior |

For exact legacy compression comparisons, metadata extensions are disabled with
`--metadata=off`. Preserving a modern application bundle's filesystem information
and matching an original 2005 archive byte for byte are separate validation
contracts. No improvement in compression ratio is claimed.

The upstream currently also documents work such as legacy UHARC 0.2 decoding
and performance optimizations. We have not automatically imported all subsequent
upstream changes. Our fork is therefore not a strict superset of current upstream.
The [frozen C record](validation/c-reference.md) identifies our actual tested
behavior and lists the specific codec corrections.

## Why `uha02` and `uha04` exist

These are compatibility decoders for archives produced by older UHARC versions:

| Folder | Archive generation it reads | Role |
| --- | --- | --- |
| `uha02` | UHARC 0.2 (`UHA` followed by version byte `0x02`) | Older container/codec compatibility in current upstream |
| `uha04` | UHARC 0.4 (`UHA` followed by version byte `0x04`) | Older container/codec compatibility in upstream and our checkout |

The modern implementation detects the archive version and dispatches to the
appropriate decoder. These modules allow listing, testing and extracting old
archives whose streams cannot simply be interpreted as UHARC 0.6b. Reusable
pieces can still share the modern CRC, bitstream or filter code where compatible.
Our current checkout retains `uha04`; it has not integrated or validated the
upstream `uha02` implementation. Porting a legacy decoder to Rust will need its
own format fixtures and parity checks, just like the modern codecs.

AIN, the other repository shared by the user, reconstructs **Transas AIN 2.32**.
It is a separate archiver and format. Its test/benchmark methodology is recorded
as a reference in [the Rust migration notes](rust-migration.md).
