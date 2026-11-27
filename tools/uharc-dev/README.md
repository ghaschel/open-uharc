# UHARC developer commands

Build with `cargo build --release --locked -p uharc-dev`. Running the resulting
`target/release/uharc-dev` avoids debug-mode hash overhead on the 1.4 GB frozen
reference bundle. All paths accept normal OS arguments; `--root` selects a
checkout when operating away from the build-time workspace.

The exact macOS ARM64 C benchmark binary is committed under
[references/c/](../../references/c/README.md). Full parity replay also requires
the separately retained frozen bundle. Set its location once; it need not be
inside this checkout:

```sh
export C_REFERENCE_DIR=/absolute/path/to/c-reference-2026-11-19
```

```sh
target/release/uharc-dev audit \
  --baseline "$C_REFERENCE_DIR" \
  --index docs/validation/c-reference-2026-11-19.json

target/release/uharc-dev fixtures --manifest tests/fixtures/parity/expanded.json
target/release/uharc-dev fixtures --manifest tests/fixtures/parity/gate.json
target/release/uharc-dev fixtures --manifest tests/fixtures/parity/corpus.json

target/release/uharc-dev parity \
  --baseline "$C_REFERENCE_DIR" \
  --index docs/validation/c-reference-2026-11-19.json \
  --binary target/release/uharc --report build/parity/new-run.json \
  --case 'expanded/single-*'
```

`audit` compares the independently published index byte-for-byte, then verifies
every inventoried file and reference hash. Changed files, missing inventory,
duplicate references, unsafe paths and links escaping the bundle fail.

`fixtures` uses the committed JSON matrices as the declarative specification.
It reconstructs the original portable, LZ78 and tail-variant inputs, imports the
pinned Silesia ZIP with bounded Rust DEFLATE, and derives the corpus slices.
Existing differing inputs are errors, never replacement targets. No manifest
or expected archive is regenerated from the candidate. The Silesia ZIP must be
present at `build/parity/corpus-v1/downloads/silesia.zip`; its source URL and
identity are in `silesia.lock.json`. Retrieval is separate from validation.
SHA-256, exact sizes and ZIP CRCs validate imported members; the published MD5
strings remain provenance in the independently pinned lock rather than a second
checksum implementation.

Optional `parity --full-path` uses the pinned external original and the initial
`cases.json` input pins. It runs all eight modes with explicit and recursive
selection. Payload, CRC and attributes must match; the only additional permitted
header differences are name lengths and contents checksum. Full archive/name
differences remain in the report. Both decoders must restore both outputs to the
expected rooted tree; an interoperability pass never means normalized equality.

`parity` accepts repeated case-sensitive `--case` globs; every selector must
match. Without selectors it runs all 731 frozen cases. It validates manifests
and input pins before starting, compares every serialized region, checks effective
header settings, and tests/extracts both original and candidate archives. Only
the creation date/time and their dependent header checksum normalize away.

Optional direct original comparison:

```sh
target/release/uharc-dev parity \
  --manifest tests/fixtures/parity/cases.json \
  --original /path/to/uharc.exe --runner /path/to/wibo \
  --binary target/release/uharc --report build/parity/new-original-run.json
```

Executable identities must match the manifest pins. Original encoding runs twice
to check repeatability, then both decoders test/extract both outputs. macOS ARM64
uses the system `arch -x86_64` launcher for Wibo. These external binaries are
optional references and are never linked into UHARC.

Timeouts default to 900 seconds per command. Output is drained continuously;
on POSIX, timeout cleanup also kills reference descendants in the owned process
group. Quiet subprocess output is retained as bounded report tails. Reports and
artifact directories must be new. Results checkpoint after each case; failed
cases retain their inputs and archives. `--keep-all` also retains passing cases.
Exit 0 means all selected cases passed, 1 means a comparison or child failed,
and 2 means setup/validation failed.

The version-2 report retains the old replay's `completion`, `passed`, `cases`,
per-case `id`/`passed`, `commands`, `comparison`, and baseline/candidate SHA-256.
It adds an explicit schema version, selected/full coverage, manifest identities,
original/runner identities, independent decoding results, and final executable
identity checks. Timestamps and output artifact locations are evidence, not
comparison-normalization rules. Historical reports remain unchanged.

The old one-time C freeze and Python matrix constructors are historical tools.
The immutable published index plus declarative JSON matrices replace their role
in the ongoing Rust workflow.

```sh
target/release/uharc-dev benchmark \
  --baseline-binary references/c/macos-arm64/uharc --binary target/release/uharc \
  --corpus build/parity/corpus-v1/inputs --output build/parity/new-benchmark \
  --repetitions 6
```

The benchmark runs the historical nine workloads sequentially: eight modes on
12 one-MiB Silesia prefixes, plus full Mozilla at ALZ best with a 32-MiB dictionary.
Each operation excludes one warm-up per binary, then alternates first-run order
over an even number of repetitions. Per-child `wait4` records CPU time and peak
RSS (Darwin bytes; Linux KiB converted to bytes); wall time covers spawn to reap.
The benchmark is available on POSIX hosts. Run it without simultaneous builds or
other CPU-heavy jobs. It does not pin affinity, flush caches or measure fsync.

The example selects the committed macOS ARM64 C binary. On other hosts, supply
a separately built native baseline and retain its source/compiler/flag identity;
do not replace the frozen macOS executable. See the [reference policy](../../references/c/README.md).

Every compression sample must match the same normalized archive hash; every
extraction sample must match the independently hashed input tree. Verification
is outside timing. Reports retain all samples, excluded warm-ups, command lines,
binary/corpus hashes, platform, medians/ranges and correctness results. A failed
child or changed input/output fails the run. `--case` selects workload IDs.

For payload-only timing and function call counts, see
[codec diagnostics](../../bench/profiling.md). That example separates codec work
from input preparation and archive I/O while retaining independent output checks.
It covers encoding and decoding for ALZ levels 1–3, LZP, PPM, LZ78 and RLE, plus
the full Mozilla ALZ workload. STORE remains an end-to-end measurement. The stage
profiling patch is applied only to a separate copy; normal builds contain no
profiling counters.

```sh
target/release/uharc-dev package --binary target/release/uharc \
  --target aarch64-apple-darwin --output dist/new-macos
```

Without `--binary`, packaging invokes `cargo build --release --locked -p
uharc-cli --target TRIPLE` and stops on build failure. Without `--target`, it
reads the native host from `rustc -vV`. Supported targets are macOS/Linux
ARM64/x86_64 and Windows x86_64 MSVC. The selected binary's executable format and
architecture must match. Packaging never publishes or silently substitutes a
stale binary. Use `CARGO_NET_OFFLINE=true` for a fully cached offline build.

Version defaults to `0.6b.1`. macOS/Linux produce
`uharc-vVERSION-PLATFORM-ARCH.tar.gz`; Windows produces a ZIP. Linux additionally
produces `uharc_VERSION_amd64.deb` or `_arm64.deb` when `--deb-depends FIELD` is
provided. Set that field to the actual runtime dependencies/minimum versions
of your linked binary; cross packaging cannot infer them from the host.

Rust writes deterministic tar/gzip/ZIP/ar containers without external archivers.
Only the selected executable (0755), README, FORMAT and third-party notices
(0644) ship. Checksums and `package.json` preserve inputs, members, permissions,
target, build commands and assets. Existing output directories are errors.
Native package installation on Windows/Linux remains a separate runtime check.

### Optional build tuning

The [isolated build recipe](../../bench/profiling.md#isolated-compiler-experiments)
keeps portable, PGO-training, PGO-use and native-CPU targets separate. Supply the
resulting executable with `benchmark --binary`; run separate comparisons with
portable Rust and frozen C. Training inputs must be disjoint from evaluation
inputs. Do not train PGO on the benchmark corpus and then report those same
files as held-out results. [Task 14](../../docs/validation/codec-performance-14.md)
records the measured configurations, tradeoffs and full parity evidence.
