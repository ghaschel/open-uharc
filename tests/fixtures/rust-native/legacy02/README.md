# Original UHA02 interoperability fixtures

`archives/manifest.json` pins 48 archives and their SHA-256/size, original source
files and the independent C reference identity. Archives and original inputs
come from `roytam1/unuharc_recon` commit
`adc1c2652f16ebcb913124388833a12533c910c2` (`uharc-rs-02/arc`,
`uharc-rs-02/src83`). The upstream `tools/gen02.py` records their generation with
the original UHARC02 executable; we did not run that Windows executable locally.

Expected **content and paths** come from those original inputs and generator
member lists. The independently built seb3773 C decoder verifies the contents,
but reads the UHA02 interleaved directory indices as byte planes, misplacing
members in 12 EXE/MED archives. `reference_c_files_sha256` preserves those
incorrect C paths for audit; it is not the expected Rust extraction tree.

The corpus covers STORE, RLE, LZ78 and all three combined-model settings, text,
random data, executable and media transformations, and solid member tables.
It does not cover every dictionary order or prove arbitrary-file compatibility.
Synthetic SFX wrapping, corruption, bounds and concurrency are tested separately.
See `docs/validation/codec-performance-13.md` for the full coverage matrix.
