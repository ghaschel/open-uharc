# Root layout verification — 2026-11-19

The implementation was moved from `native/` into the project root. Old build
trees, historical executables and generated benchmark data were removed. The
original manual/license/checksums and small historical reports were retained.
All 101 Ghidra files were hash-checked across relocation; the named monolithic
export also reproduced all 57 retained C/header files before its removal.

User-provided ROSilicon apps and archives remain unchanged in the ignored
`local-inputs/` directory. The sole current build is `build/macos-arm64/`, with
`uharc` and its object directory. Test binaries and logs were generated in a
temporary directory outside the project.

Validation performed after relocation:

- Clean `make -j8 BUILD_DIR=<temporary-directory>/build test`: passed the full
  macOS suite, including 89 original archives, 24 round trips, 72 payload/CRC/name
  comparisons, 52 LZ78 checks, codec bounds/progress checks and filesystem tests.
- Clean default `make -j8`: produced a Mach-O 64-bit ARM64 executable.
- `test_cli_phase3.py build/macos-arm64/uharc`: 10 CLI checks passed; the optional
  external-stub SFX case was skipped. A separate missing-stub check verified a
  clear error and no output archive creation.
- Both packaging scripts passed shell syntax checks; packages were not built.
- Ignore audit: no source, tests, fixtures, Ghidra data or build helpers hidden
  by the merged C/Rust and project ignore rules.

Release SHA-256:
`c1836f8e42d67f12409fe8ed3a7c6e200d63ab10b2c13602cbf8b2849c4e51ed`.

The GitHub repository was cloned and its `.gitignore` retained. Prepared Git
metadata points `origin` at `ghaschel/open-uharc` and preserves the shallow original
upstream commit under `upstream/main`. The session's read-only root `.git` path
prevented installing that metadata at its final location. From the project root,
the remaining manual step is:

```sh
mv local-inputs/repository-git .git
git status --short
```

No commit or push was made. Linux/Windows runtime validation and the broader
[original-encoder parity matrix](../original-compression-parity.md) remain
separate pending gates. No Rust port or C-versus-Rust benchmark exists yet.
