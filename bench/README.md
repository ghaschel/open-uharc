# Benchmarking

The maintained runner is Rust: see [uharc-dev](../tools/uharc-dev/README.md).

```sh
cargo build --release --locked -p uharc-cli -p uharc-dev
target/release/uharc-dev benchmark --baseline-binary references/c/macos-arm64/uharc --binary target/release/uharc --corpus build/parity/corpus-v1/inputs --output build/parity/new-run --repetitions 6
```

It runs nine workloads sequentially, alternates order, excludes warm-ups,
measures each child's wall/CPU/peak RSS, and verifies archive/extracted bytes.
Run without concurrent CPU-heavy work. POSIX measurement supports Darwin and
Linux RSS units; native Windows measurement is not implemented.

The example uses the pinned macOS ARM64 C executable. The
[C reference guide](../references/c/README.md) records its checksum, exact source
commit, compiler and preservation policy. Other platforms need their own native
baseline. Keep the previous Rust executable as a second comparison when measuring
new optimizations.

[Codec diagnostics](profiling.md) describes the Rust payload timing example and
isolated baseline instrumentation used to select optimization targets.
The historical patches are organized under [diagnostics/](diagnostics/README.md)
and never applied to production builds.

Old shell/Python/C benchmark harnesses and corpus constructors were retired in
the [verified checkpoint](../docs/validation/rust-native-retirement.json).
Existing optimization notes and reports are historical evidence, retained as
written. They do not describe the maintained build or guarantee performance.
