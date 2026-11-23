# Benchmarking

The maintained runner is Rust: see [uharc-dev](../tools/uharc-dev/README.md).

```sh
cargo build --release --locked -p uharc-cli -p uharc-dev
target/release/uharc-dev benchmark --baseline-binary /path/to/pinned/baseline --binary target/release/uharc --corpus build/parity/corpus-v1/inputs --output build/parity/new-run --repetitions 6
```

It runs nine workloads sequentially, alternates order, excludes warm-ups,
measures each child's wall/CPU/peak RSS, and verifies archive/extracted bytes.
Run without concurrent CPU-heavy work. POSIX measurement supports Darwin and
Linux RSS units; native Windows measurement is not implemented.

Old shell/Python/C benchmark harnesses and corpus constructors were retired in
the [verified checkpoint](../docs/validation/rust-native-retirement.json).
Existing optimization notes and reports are historical evidence, retained as
written. They do not describe the maintained build or guarantee performance.
