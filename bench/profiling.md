# Codec diagnostics

Build the Rust timing example:

```sh
cargo build --release --locked -p uharc-dev --example codec_timing
target/release/examples/codec_timing \
  build/codec-performance-01/benchmark-c build/codec-timing.json 4
```

The source must be a completed version-2 developer benchmark containing the C
`baseline.uha` archives, its `results.json`, and its prepared input directories. The harness
checks the archive against its normalized hash and each input against its
independent hash, reconstructs archive member order, and applies the appropriate
filters before timing. Encoding must equal the C payload exactly; decoding must
equal the prepared inputs. It refuses existing output reports and incomplete
benchmark inputs.

Append case names to select a subset; without selectors all 16 operations run:

| Prefix | Workload | Suffixes |
| --- | --- | --- |
| `alz1`, `alz2`, `alz3` | Mixed 12 MiB, each ALZ level | `-encode`, `-decode` |
| `lzp`, `ppm`, `lz78`, `rle` | Mixed 12 MiB, each codec | `-encode`, `-decode` |
| `alz3-32m-mozilla` | Full Mozilla, 32-MiB dictionary | `-encode`, `-decode` |

For example, append `alz3-encode alz3-decode`, or
`alz3-32m-mozilla-encode alz3-32m-mozilla-decode`. STORE is measured by the
end-to-end benchmark, since it has no payload codec. Partial source benchmarks
require explicit selectors matching workloads they contain. Unknown/duplicate
selectors and incomplete reports fail. The harness checks reference headers and
the exact supported benchmark flags, rather than guessing encoder-only settings
from a decoder header. It also rejects changed archives/inputs, duplicate members
and mismatched input coverage.

PPM text classification runs on original members before reversible filters,
matching archive creation. That classification is preparation and is separately
recorded outside payload timing. The full Mozilla case reads `inputs/mozilla-full`;
ordinary cases read `inputs/mixed-12m`. Member order comes from the archive.

Each case excludes one warmup, then records the requested
number of wall-time samples. Each sample includes fresh codec state, output
allocation and codec-state cleanup. Returned output verification and deallocation,
input preparation, filters, checksums and file I/O are outside that interval.
PPM preclassification is also outside the interval. CPU time and RSS are not
measured here. Do not subtract these times from a
separately run CLI benchmark to estimate filesystem cost.

## Safe NEON experiment path

[Legacy/NEON task 6](../docs/validation/legacy-neon-06.md) records the current
assembly inventory and establishes **safe auto-vectorization** as the first
experiment path. No core SIMD module, dependency, nightly feature or global CPU
flag is needed. Do not call ordinary Rust a scalar machine-code baseline:
the pinned Rust 1.98.1 / LLVM 22.1.8 already emits NEON for several count updates,
rescalings, masked sums and predictor operations on the M3 Max. Inspect each
candidate and its actual caller; NEON elsewhere in a function does not prove its
symbol-search loop is vectorized.

The developer example has a separate bounded probe. It is not an option of the
user-facing `uharc` CLI and does not alter a production codec:

```sh
cargo build --release --locked -p uharc-dev --example codec_timing
target/release/examples/codec_timing --neon-probe build/neon-probe.json 8 8192
cargo test --locked -p uharc-dev --example codec_timing
cargo test --release --locked -p uharc-dev --example codec_timing
```

Choose a new report path; an existing file is never overwritten. The last two
arguments are alternating pairs and kernel calls per batch, both positive.
Use at least eight pairs for measured comparisons. The probe always executes
both independent paths: `portable` uses a slice loop and `chunks` uses safe
`as_chunks::<8>` arrays plus a tail. Both are available on every target, without
runtime architecture dispatch. `target_neon_enabled` is compiler metadata, not
selection logic. Both paths may compile to SIMD. This is a compiler experiment,
not a reusable codec kernel or a promise that fixed chunks are faster.

The exact operation is out-of-place
`output[i] = input[i].wrapping_add(1) >> 1` on u16 lanes. Length mismatch returns
an error before any output write. Tests cover all 65,536 lane values, offsets
0–15, empty/tiny/tail lengths, repeated calls and output canaries. This wrapping
contract differs from general rounded-up division at 65535; callers must retain
their own integer and interval contracts. The safe
[slice chunk APIs](https://doc.rust-lang.org/stable/std/primitive.slice.html#method.as_chunks)
expose full arrays and a remainder without unchecked pointer operations.
The developer probe requires Rust 1.88+ for these APIs and was validated with
the pinned Rust 1.98.1.

Each path receives the same immutable input and preallocated output bounds.
The harness records lengths, offsets, observed alignment modulo 16, little-endian
input/output hashes, one excluded warmup batch per path and all measured pairs.
Kernel dispatch, length validation and repeated writes are inside the timer.
Allocation, input preparation, hashing and final output verification after each
batch are outside. `black_box` and developer-only non-inlined kernel boundaries
keep the inspected functions in the timing carrier. CPU/RSS are not measured by
this kernel probe, and short batches can be dominated by overhead.

Keep three boundaries separate when extending the experiments:

| Boundary | Identical inputs and outputs | Timed work | Acceptance evidence |
| --- | --- | --- | --- |
| Kernel | Same bounded slices, integer semantics, exclusions/tails and post-state | Same dispatch/call boundary for both paths | Independent oracle, guards, exhaustive relevant values; no codec-speed claim |
| Payload | Same prepared C payload, filtered inputs, member ends and options from the existing harness | Fresh codec state/output and cleanup, as above | Exact C bytes on encode and exact independent decoded bytes |
| Archive CLI | Same pinned archive/input tree, options/password, output policy and binary build profile | Full child process; verify trees after timing | At least eight alternating pairs plus warmups, wall/CPU/RSS, archive size and hashes |

A future production integration must preserve its actual in-place/out-of-place
boundary; this out-of-place proof alone does not validate an in-place rescale.
Use separate experimental source/build directories when selecting an integrated
candidate or fallback. Do not add user CLI switches or infer archive gains from
kernel ratios. The task-5 archive runner and task-29 acceptance report retain
reproduction scripts for process-level comparisons. Unchanged production bytes
need no timing comparison against themselves; task 6 rebuilds the CLI and checks
its SHA-256 against the accepted task-5 executable.

On macOS, inspect the ordinary release executable before attributing NEON:

```sh
xcrun llvm-objdump --disassemble --demangle --no-show-raw-insn \
  target/release/examples/codec_timing > build/neon-probe.asm
xcrun llvm-objdump --disassemble --demangle --no-show-raw-insn \
  target/release/uharc > build/neon-cli.asm
xcrun llvm-objdump --macho --indirect-symbols target/release/uharc \
  > build/neon-indirect-symbols.txt
```

The task-6 carrier has separately named `neon_probe::portable` and
`neon_probe::chunks` symbols, both with `add.8h` and `ushr.8h` in this build.
Record full function excerpts and binary/source/toolchain hashes, not just a
count of vector registers. Scalar floating-point operations or q-register copies
are not evidence of vectorized arithmetic. Resolve Mach-O stubs through the
indirect-symbol table; the task-5 ALZ copy calls libc memcpy/memmove/memset, whose
implementation is outside this binary's direct instruction inventory.

Run `rustc -Vv`, `rustc --print cfg` and inspect the pinned compiler's sysroot
before cross-platform claims. Task 6 has only the aarch64-apple-darwin standard
library available; its x86_64 metadata compile fails with missing `std` (E0463),
so non-ARM compilation and native execution are **untested**. Do not substitute
Rosetta timings. Stable `std::simd` fails with E0658 on the pinned compiler and is
still documented as [experimental](https://doc.rust-lang.org/stable/std/simd/index.html).
No external abstraction is selected because ordinary safe Rust already provides
the required NEON proof. Any later dependency proposal still needs its own ARM
backend, fallback, license, maintenance and compiler review.

## Current stage diagnostics

`diagnostics/codec-stages.patch` instruments an isolated core from main commit
`9a9606f`, using the expanded timing harness. It covers ALZ setup/search/parsing/
classification/model/copy stages and coarse LZP, PPM, LZ78, RLE and range-coder
stages. It is never applied to the production crates or enabled by Cargo features.

Run from the checkout root, choosing new directories/reports:

```sh
stage_root="$PWD/build/codec-stage-profile"
test ! -e "$stage_root" || exit 1
mkdir -p "$stage_root"
git archive 9a9606f crates/uharc-core | tar -x -C "$stage_root"
stage_core="$stage_root/crates/uharc-core"
cp tools/uharc-dev/examples/codec_timing.rs "$stage_core/codec_timing.rs"
patch -d "$stage_core" -p1 < bench/diagnostics/codec-stages.patch
cat > "$stage_core/Cargo.toml" <<EOF
[package]
name = "uharc-core-stage-profile"
version = "0.1.0"
edition = "2024"
[workspace]
[lib]
name = "uharc_core"
[[example]]
name = "codec-stages"
path = "codec_timing.rs"
[dev-dependencies]
uharc-dev = { path = "$PWD/tools/uharc-dev" }
uharc-engine = { path = "$PWD/crates/uharc-engine" }
serde_json = "1"
[profile.release]
lto = "thin"
codegen-units = 1
EOF
cargo build --release --manifest-path "$stage_core/Cargo.toml" --example codec-stages
"$stage_core/target/release/examples/codec-stages" \
  build/codec-performance-01/benchmark-c "$stage_root/results.json" 2
```

Retain the generated lockfile and use `--locked` for repeat builds. Cached
dependencies can be used with `CARGO_NET_OFFLINE=true`. The current task report
pins the patch, harness and standalone lockfile identities used for its run.

Each diagnostic row contains `[name, calls, work, timed_calls,
inclusive_sampled_nanoseconds, interval]`. Counters reset for each case and include
the excluded warmup. Calls are always counted; clocks are sampled on the first
call and then every `interval` calls. Setup and outer codec calls use interval 1;
hot functions use 1,024 and intermediate classification functions use 64.
`work` means tree nodes visited for `alz.search.insert`, density entries summed
for `alz.parse.accept`, rejected sibling entries for `lz78.child_lookup`, and
expanded stack bytes for `lz78.phrase_expansion`; it is zero for other rows.

Spans are inclusive and overlap, and periodic samples may correlate with codec
phases. Counters, clocks, local work accounting and changed inlining perturb
execution. Scaling sampled time by calls/timed-calls is a rough diagnostic, not
an additive CPU breakdown or a normal-build speed estimate. Use ordinary release
paired CLI runs to establish performance; never run these diagnostics alongside
those measurements. The counters use safe, thread-local Rust state.

## Historical function diagnostics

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
git show 9a9606f:tools/uharc-dev/examples/codec_timing.rs > "$profile_core/codec_timing.rs"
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

## Isolated compiler experiments

[Task 14](../docs/validation/codec-performance-14.md) compares the existing
portable release (thin LTO, one codegen unit) with PGO and host CPU tuning. These
are separate experiments; neither flag is added to the default Cargo profile.
Use a fresh root for every experiment and keep compiler versions, source/input
hashes, commands and reports. Never overwrite the frozen C executable.

```sh
experiment_root="$PWD/build/my-build-experiment"
test ! -e "$experiment_root" || exit 1
mkdir -p "$experiment_root/profiles"
experiment_target=$(rustc -vV | sed -n 's/^host: //p')
# Clear inherited tuning. All three builds use the same source and toolchain.
unset CARGO_ENCODED_RUSTFLAGS
CARGO_TARGET_DIR="$experiment_root/portable" RUSTFLAGS='' \
  cargo build --release --locked --target "$experiment_target" -p uharc-cli
CARGO_TARGET_DIR="$experiment_root/generate" \
  RUSTFLAGS="-Cprofile-generate=$experiment_root/profiles" \
  cargo build --release --locked --target "$experiment_target" -p uharc-cli
```

Run the generated executable on a representative training set, with equal
encode/decode jobs for STORE, RLE, LZ78, LZP, PPM and all three ALZ levels. Set
`LLVM_PROFILE_FILE="$experiment_root/profiles/train-%m-%p.profraw"` for these
jobs so independent invocations retain their counters. Verify their outputs.
Keep training files disjoint from evaluation files; include held-out sizes and
types and a large-dictionary case. Task 14's evidence embeds the exact training
input recipe, hashes, commands and evaluation harness.

Choose `llvm-profdata` matching the LLVM version printed by `rustc -vV`.
Task 14 used LLVM 22.1.8 for both; Apple's installed tool had a different version.
With that executable assigned to `experiment_profdata`:

```sh
"$experiment_profdata" merge -o "$experiment_root/merged.profdata" \
  "$experiment_root"/profiles/*.profraw
CARGO_TARGET_DIR="$experiment_root/pgo" \
  RUSTFLAGS="-Cprofile-use=$experiment_root/merged.profdata -Cllvm-args=-pgo-warn-missing-function" \
  cargo build --release --locked --target "$experiment_target" -p uharc-cli
CARGO_TARGET_DIR="$experiment_root/native" RUSTFLAGS='-Ctarget-cpu=native' \
  cargo build --release --locked --target "$experiment_target" -p uharc-cli
```

Also remove inherited `CARGO_PROFILE_*` and target-specific compiler settings
when reproducing the controlled run. The evidence's build script records its
cleaned environment. Keep profile warnings and the merged profile hash; do not
reuse a profile silently after changing source, compiler or target. PGO
instrumentation is for training only. Native CPU tuning produces a host-specific
binary; it is not a portable package. PGO plus native tuning is a separate,
unmeasured combination.

Measure ordinary portable, PGO and native executables sequentially, with no
concurrent build, test or profiler. Compare each candidate separately with
portable Rust and frozen C using eight alternating pairs and excluded warmups.
Verify normalized archives and extracted file hashes outside timing. Record wall
time, CPU time, peak RSS, executable/archive sizes and build cost; keep tiny-job
noise and individual regressions visible. Full parity and legacy fixture checks
must use the exact candidate executable, not just a separately rebuilt test
binary. A local gain is insufficient evidence to change portable release flags.
