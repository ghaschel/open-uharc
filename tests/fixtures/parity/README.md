# Direct-encoder parity matrices

`cases.json` is the versioned, initial 32-case matrix for
the original-binary mode of `uharc-dev parity`. It pins the original UHARC and Wibo identities,
the 12 existing corpus inputs, a fixed member timestamp, explicit member order
and options. It references existing fixtures without duplicating their bytes.

Coverage: all eight modes on a single mixed file, the solid 12-file corpus and an
empty file; four ALZ password cases; nested relative paths; reversed solid input
order; a 64 KiB dictionary case; and disabled multimedia detection in PPM.
This is enough to exercise the harness, not the complete pre-Rust parity matrix.

`expanded.json` adds generated patterns, exact LZ78 oracle comparisons, RLE run
and escape boundaries, dictionary windows, auto-sizing boundaries, multimedia
switches, solid order ties, passwords and source/already-compressed inputs.
It has 374 cases, including the initial 32. Dictionary cases cover all 16 powers
of two from 1 KiB to 32 MiB for LZP/PPM/ALZ, with inputs 257 bytes larger than
the requested window. Explicit expected headers must match both encoders;
requesting an option without exercising that effective setting cannot pass.

Recreate its 101 generated inputs (72,817,019 bytes) before running it:

```sh
cargo build --release --locked -p uharc-dev
target/release/uharc-dev fixtures --manifest tests/fixtures/parity/expanded.json
```

Inputs are written beneath `build/parity/expanded-v1/inputs/`. The checked-in
manifest pins their hashes, sizes and recipes; regeneration verifies existing
bytes and refuses to replace a changed fixture. Synthetic generators use integer
arithmetic and SHA-256 counter noise. LZ78 inputs reproduce the pinned oracle
generator recipes. The source sample is the pinned Ghidra C export; the already-compressed
sample is an existing original reference archive. Neither sample requires an
external download. The separate `corpus.json` matrix adds the pinned Silesia corpus and regression
slices; `gate.json` adds CLI and boundary cases.

Use `--manifest tests/fixtures/parity/expanded.json` with direct original-binary
comparison, or replay the 731 frozen cases without original binaries. The
[developer guide](../../../tools/uharc-dev/README.md) gives both commands and the
[C reference guide](../../../references/c/README.md) describes the saved bundle.
Allow `--timeout 600` for the largest translated original-binary commands; the
timeout is per command. All cases still run original twice, native once, and
test/extract both archives with both decoders. Large generated inputs and passing
archives remain disposable; generator code, manifest, regression archives and
reports are preserved.

Fixture paths and member names use canonical POSIX spelling in the manifest.
The harness spells equivalent arguments with Windows separators for original
UHARC and POSIX separators for the native executable. Passing nested names with
forward slashes directly to original UHARC can create an archive it cannot
extract through this runner; that is not an equivalent native CLI invocation.

Passwords here are public test strings. Review changed input/binary hashes
before editing the pins. Missing, changed or unmatched cases fail explicitly.
Generated archives are retained with reports in the selected artifact directory;
they are not regenerated into this fixture directory automatically.
