# Codec diagnostics

Build the Rust timing example:

```sh
cargo build --release --locked -p uharc-dev --example codec_timing
target/release/examples/codec_timing \
  build/parity/rust-native-27/benchmark-c build/codec-timing.json 4
```

The source must be a completed developer benchmark containing the original C
`baseline.uha` archives, its `results.json`, and `inputs/mixed-12m`. The harness
checks the archive against its normalized hash and each input against its
independent hash, reconstructs archive member order, and applies the appropriate
filters before timing. Encoding must equal the C payload exactly; decoding must
equal the prepared inputs. It refuses existing output reports and incomplete
benchmark inputs.

Cases are `lzp-encode`, `lzp-decode`, `ppm-decode`, and `rle-decode`. Append case
names to select a subset. Each case excludes one warmup, then records the requested
number of wall-time samples. Each sample includes fresh codec state, output
allocation and codec-state cleanup. Returned output verification and deallocation,
input preparation, filters, checksums and file I/O are outside that interval.
CPU time and RSS are not measured here. Do not subtract these times from a
separately run CLI benchmark to estimate filesystem cost.

## Optional function diagnostics

`diagnostics/codec-profile.patch` instruments an isolated copy of the core from `6fbc275`.
It counts calls and scanned entries and times every 1,024th call, including the
first; outer codec calls and output-buffer growth are always timed. Counts include
the warmup. The JSON
rows are `[name, calls, work, timed_calls, total_sampled_nanoseconds]`. `work` is
frequency entries visited for the two frequency scans, live buffer bytes before
capacity growth for `range_buffer_growth`, and calls otherwise. Live bytes are
potential copying work, not evidence that the allocator actually moved them.

Timings are inclusive and overlap. Instrumentation, clock overhead, periodic
sampling and different compiler inlining can materially change timings—even
make a diagnostic build faster. They identify candidates for investigation;
they are not speedup measurements or an additive CPU-time breakdown. Normal
release benchmarks must establish the effect of an optimization.

The patch is evidence for that baseline, not a feature of the production crate.
To reproduce it from a fresh scratch directory, run the following from the
checkout root. It needs the committed baseline available in Git and dependencies
available to Cargo. Set `CARGO_NET_OFFLINE=true` when using cached dependencies.

```sh
profile_root="$PWD/build/codec-profile-baseline"
test ! -e "$profile_root" || exit 1
mkdir -p "$profile_root"
git archive 6fbc275 crates/uharc-core | tar -x -C "$profile_root"
profile_core="$profile_root/crates/uharc-core"
cp tools/uharc-dev/examples/codec_timing.rs "$profile_core/codec_timing.rs"
patch -d "$profile_core" -p1 < bench/diagnostics/codec-profile.patch
cat > "$profile_core/Cargo.toml" <<EOF
[package]
name = "uharc-core-profile"
version = "0.1.0"
edition = "2024"
[workspace]
[lib]
name = "uharc_core"
[[example]]
name = "codec-profile"
path = "codec_timing.rs"
[dev-dependencies]
uharc-dev = { path = "$PWD/tools/uharc-dev" }
uharc-engine = { path = "$PWD/crates/uharc-engine" }
serde_json = "1"
[profile.release]
lto = "thin"
codegen-units = 1
EOF
cargo build --release --manifest-path "$profile_core/Cargo.toml" \
  --example codec-profile
"$profile_core/target/release/examples/codec-profile" \
  build/parity/rust-native-27/benchmark-c "$profile_root/results.json" 4
```

The first standalone build creates its own lockfile; retain it and use `--locked`
for repeat builds. The instrumented core and ordinary core used by archive/tool
support are separate Cargo packages. Only the directly invoked payload codec has
diagnostic hooks. Production source files and Cargo features are unchanged.

macOS stack sampling was unavailable in this sandbox. These safe Rust counters
provided function-level evidence without weakening that boundary. A native CPU
and allocation profiler can supplement them on a host that permits attachment.

## PPM cost diagnostics

The step 3 investigation uses `diagnostics/ppm-profile.patch` with the same recipe and the
`ppm-decode` case. Choose a new scratch directory and substitute that patch path.
It reconstructs the preceding LZP change as well as adding the PPM counters, so
the starting Git archive remains `6fbc275`. Normal Cargo builds ignore both patches.

This variant separates literal prediction, record updates, cost evaluation,
tree search and range operations. Its row format and sampling rules are the same.
For `search_row`, `work` counts exclusion entries considered across all eight
tree levels. For `novel_weights`, it counts 256 row positions per invocation,
not machine loads; other rows count calls. The results and rejected experiments
are preserved in [performance step 3](../docs/validation/rust-performance-03.md).

## RLE literal and run diagnostics

[Performance step 4](../docs/validation/rust-performance-04.md) uses the ordinary
`rle-decode` payload case plus standalone Rust token-count and synthetic-input
diagnostics. Their complete source, build commands and samples are embedded in
the accompanying JSON evidence; production builds have no diagnostic hooks.
The baseline RLE decoder and error module are unchanged from Git `6fbc275`.

To reconstruct those diagnostics, use the report's `diagnostics.reproduction`
instructions and source fields. The synthetic comparison covers literal text,
literal binary data, rotating escape markers, three-byte, sixteen-byte and
maximum-length runs, and accepted zero-length runs. It verifies every output
and uses alternating order with one excluded warmup. Its measurements are
diagnostics; paired release CLI measurements establish the reported speedup.

## Range-output experiments

[Performance step 5](../docs/validation/rust-performance-05.md) compares output
preallocation and a separate path for pending carry bytes with the accepted
step 4 binary. Neither experiment is part of the production code.
The JSON evidence retains complete source variants, benchmark commands,
frozen-output tests and a standalone Rust range-coder microbenchmark. Reproduce
experimental builds in separate checkouts so the accepted writer stays intact.
