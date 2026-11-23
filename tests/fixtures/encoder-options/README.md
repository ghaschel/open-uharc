# Original encoder-option regressions

These 14 small archives were generated and self-verified with the pinned
original UHARC 0.6b and Wibo/Rosetta on 2026-11-19. Their complete stored bytes
are reference data; do not regenerate them with the native implementation.

`manifest.json` pins original/runner identities, each archive's SHA-256, input
hashes or deterministic generator recipes, options, member names and the expected
effective header. Inputs use mode `0644`, mtime `1720000000` and `TZ=UTC`.

- Eight cases reproduce ignored LZP/PPM dictionary caps and incorrect `-md-`
  window descriptors in LZ78/LZP/PPM/ALZ.
- One case reproduces LZ78 choosing the smaller window at an exact power-of-two
  input boundary.
- Five cases reproduce PPM still selecting an initial multimedia class with
  `-mm-`, on audio, bitmap, executable and near-miss inputs.

`cargo test --locked -p uharc-cli --test reference_fixtures` checks the complete
normalized archive against
these fixtures. Only archive creation date/time and their dependent header
checksum are normalized. Ordinary Cargo tests run this check without original
executables, Wibo or the expanded generated corpus.
