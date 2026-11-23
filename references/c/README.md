# Frozen C performance reference

Keep the measured executable **and** a reproducible source/build checkpoint.
The active implementation and normal build remain Rust. The C source is retained
in Git history rather than maintained alongside the Rust crates.

| Reference | Location and purpose |
| --- | --- |
| Exact measured C executable | [`macos-arm64/uharc`](macos-arm64/uharc), 763,480 bytes, for native macOS ARM64 comparisons |
| Machine-readable identity | [`baseline.json`](baseline.json), with executable/source hashes, compiler and flags |
| Frozen C source and build definitions | Commit [`4170fe74aac125a89a0fbc55846a04c774248175`](https://github.com/ghaschel/open-uharc/commit/4170fe74aac125a89a0fbc55846a04c774248175) |
| Independent parity inventory | [`c-reference-2026-11-19.json`](../../docs/validation/c-reference-2026-11-19.json), with expected archives, inputs and evidence hashes |
| Large parity bundle | External/ignored `build/parity/c-reference-2026-11-19/`, retained separately from the Git checkout |

The binary SHA-256 is
`12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000`.
All 403 files in the frozen `source.tar.gz` snapshot were checked against the
source commit and match exactly. The snapshot's SHA-256 is
`24924724f4a8f2eee760cb1eeef168c1bd82d91914718cbb0f43ee7430fdb2cb`.
Compiler and original clean-rebuild evidence are recorded in the linked inventory
and [build checks](../../docs/validation/c-reference-checks-verified.json).

The binary is the independently reconstructed C implementation, not the original
proprietary Windows UHARC executable. It is optional benchmark input and is not
linked into Rust, run by ordinary tests, or included in product packages.
Preserve the project's [third-party notices](../../THIRD-PARTY-NOTICES.md).

## Compare performance

Run from the checkout root on macOS ARM64, after preparing the pinned corpus
with the [developer commands](../../tools/uharc-dev/README.md):

```sh
cargo build --release --locked -p uharc-cli -p uharc-dev
shasum -a 256 references/c/macos-arm64/uharc
target/release/uharc-dev benchmark \
  --baseline-binary references/c/macos-arm64/uharc \
  --binary target/release/uharc \
  --corpus build/parity/corpus-v1/inputs \
  --output build/performance/new-comparison --repetitions 8
```

Compare the checksum with `baseline.json` before running. Use a new output
directory for every run. The runner records executable/input hashes, excludes
warmups, alternates order and checks compressed/extracted bytes. Select individual
workloads with repeated `--case` options. Keep builds, tests and profiling out of
the timing interval. Reports should include both the previous Rust build and this
fixed C baseline so each new optimization can be assessed independently.

## Recover or rebuild C

Create a separate checkout without changing the active Rust branch:

```sh
git worktree add --detach ../open-uharc-c-reference \
  4170fe74aac125a89a0fbc55846a04c774248175
```

Follow that checkout's historical build instructions. The original build used
Apple Clang 21.0.0, `-O3 -fno-strict-aliasing`, and deployment target macOS 11.0.
The C source is useful for profiling, understanding algorithm differences and
building native references for other platforms. A different compiler, target or
flag set creates a **new baseline**: retain it under a separate identity and
record its build and correctness evidence. Never overwrite the frozen binary.

## Preserve full parity evidence

The single executable is sufficient for timed C/Rust comparisons when the
pinned input corpus is available. Full 731-case replay also needs the frozen
bundle's expected archives, reports and logs. That bundle is about 1.4 GB and is
not committed. Keep a separate backup before clearing generated build storage;
Git alone does not back it up. No existing bundle is removed by this cleanup.

```sh
export C_REFERENCE_DIR=/absolute/path/to/c-reference-2026-11-19
target/release/uharc-dev audit \
  --baseline "$C_REFERENCE_DIR" \
  --index docs/validation/c-reference-2026-11-19.json
target/release/uharc-dev parity \
  --baseline "$C_REFERENCE_DIR" \
  --index docs/validation/c-reference-2026-11-19.json \
  --binary target/release/uharc --report build/parity/new-replay.json
```

The trusted index stays in Git. Audit the entire bundle after copying it. Do not
regenerate expected outputs from the candidate or alter old reports to match a
new binary. See the [historical C verification record](../../docs/validation/c-reference.md)
and [latest archive-buffer results](../../docs/validation/rust-performance-06.md).
