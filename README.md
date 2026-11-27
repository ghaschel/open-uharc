# Open UHARC

A native Rust compressor and extractor for UHARC archives, built from our own
binary analysis and the independent
[seb3773/uharc](https://github.com/seb3773/uharc) C reconstruction. The goals are
to preserve lossless interoperability, understand the format and its codecs,
and improve speed and memory use before exploring better compression ratios.

The current release build runs directly on Apple Silicon without Windows DLLs,
Wine, Wibo or Rosetta. Production codecs, archive handling, the CLI and developer
tooling are Rust. The portable core forbids unsafe code; required OS calls are
isolated in platform modules. Operations own their state, replacing internal C
adapters, mutable codec globals and linked C test helpers.

**Fresh measurements against our frozen native C reference show Rust compressing
the standard mixed workload 2.13× as fast in RLE,
1.93× in PPM, and
1.55× / 1.56× in LZ78 / LZP.**
Results vary by input and direction; slower cases and newer upstream C are
reported separately in the [performance summary](#performance-versus-c).

The 27-task Rust redesign and 15-task codec performance campaign are complete
within the tested macOS ARM64 scope. Four portable legacy optimizations have
also passed fresh acceptance. Further legacy/NEON experiments remain pending;
this checkpoint prepares the accepted work for merging into main.

## Origins and credits

This project combines **binary unpacking, decompilation and behavior-based
reconstruction** with an existing open reconstruction:

- **Original UHARC:** Uwe Herklotz created UHARC and its original algorithms.
- **Our binary analysis:** we unpacked the original UHARC 0.6b executable with
  UPX and analyzed the unpacked program in Ghidra. The retained project maps
  515 internal functions, with named responsibilities, comments and decompiler
  exports. These exports are analysis pseudocode, not compilable source.
  Original-executable comparisons and independently pinned archives provide
  behavioral checks for the reconstruction.
- **The C foundation:** [seb3773/uharc](https://github.com/seb3773/uharc), including
  its [codec sources](https://github.com/seb3773/uharc/tree/main/src), supplied
  the C99 reconstruction this project initially built on. Our starting revision
  was `9aa314bb53cb986f2ff4ae32d76199cf55920f4a`. Later UHA02/UHA03 work also used
  revision `dde87c26501855069580ea44359b00519f9e4eaf` as a reference. That work
  credits [roytam1/unuharc_recon](https://github.com/roytam1/unuharc_recon) for
  earlier legacy decoder reconstruction.
- **Additional LZ78 reference:** the decoder and dictionary rebuild were adapted
  from [jamescarruthers/uharc-rs](https://github.com/jamescarruthers/uharc-rs),
  then checked against original UHARC behavior.
- **Our implementation work:** native Apple Silicon support, codec repairs,
  filesystem metadata preservation, CLI/progress improvements, the Rust
  redesign, legacy decoder integration, performance experiments and the
  independently checked validation tooling described below.

The result is a Rust implementation developed from those combined sources of
knowledge. Attribution to the upstream reconstruction is part of its provenance;
this is not a claim to have recovered the original author's source code or to
have independently invented every codec.

See the [Ghidra research guide](research/ghidra/README.md),
[historical C-stage upstream comparison](docs/upstream-comparison.md),
[preserved upstream README](docs/upstream/README.md) and
[third-party notices](THIRD-PARTY-NOTICES.md). The original executable's license
is preserved separately in [LICENSE.DOC](docs/upstream/LICENSE.DOC).

## Build and use

Install stable Rust/Cargo and your platform linker/SDK, then run:

```sh
cargo build --release --locked -p uharc-cli

# Compress a directory with ALZ best mode.
./target/release/uharc a -m3 -r archive.uha input-directory

# List archive details, verify contents, and extract.
./target/release/uharc l -d2 archive.uha
./target/release/uharc t archive.uha
./target/release/uharc x -toutput-directory archive.uha
```

**The executable is `target/release/uharc`.** Debug builds produce
`target/debug/uharc`. Use release builds for performance comparisons.

| Flag | Compression mode |
| --- | --- |
| `-m0` | STORE: archive without payload compression |
| `-mr` | Run-length encoding (RLE) |
| `-mw` | LZ78 dictionary coding |
| `-mz` | LZP prediction |
| `-mx` | PPM context modeling |
| `-m1` | ALZ fast |
| `-m2` | ALZ normal |
| `-m3` | ALZ best |

Compression displays percentage, throughput, elapsed time and ETA. Use `-d2`
to include packed bytes or `-d0` for quiet output. The final report includes
file count, exact byte sizes and compression ratio. With `-pf`, extraction
restores stored paths below the chosen output directory. Directory tables beyond
255 entries are preserved; see the [directory fix](docs/directory-metadata-fix.md).

Use a directory or `*` to include extensionless files; `*.*` requires a dot in
the filename. Metadata preservation does not change file selection.

### Filesystem metadata

New archives preserve metadata by default, including executable modes,
directories, symbolic links and hardlinks. Native backends handle macOS/Linux
extended attributes and ACLs, and Windows attributes, security descriptors and
named streams. Backend availability is separate from validation: this campaign
ran on macOS ARM64 only.

Use `--metadata=off` to create archives without the metadata extension for legacy
interoperability and original-format parity comparisons. Existing legacy archives
remain readable. Extraction returns status **2** when contents are extracted but
metadata is unsupported, denied or differs after restoration.

See [metadata support and limits](docs/filesystem-metadata.md) and
[macOS application bundles](docs/macos-bundles.md) before archiving applications
or other trees that depend on permissions, links or extended attributes.

## Format compatibility and validation

| Archive family | Current operation support | Final independent coverage |
| --- | --- | --- |
| UHARC 0.6b-compatible archives | Create, list, test and extract; all eight modes above | 731 normalized archive comparisons |
| UHA02 | List, test and extract legacy archives | 48 original archives |
| UHA03 | List, test and extract legacy archives, including PPM | 68 original archives, including 10 PPM cases |
| UHA04 | List, test and extract legacy archives | 103 original archives |

Legacy families include STORE, RLE, LZ78, LZP, PPM and combined models where
applicable to the version. **UHA03 methods 78/79 still lack independent valid
original fixtures.** Method 80 and self-extracting archive handling have derived
checks; those do not count as additional original-produced fixtures. See the
[legacy review](docs/validation/codec-performance-13.md) and
[UHA03 PPM completion](docs/validation/codec-performance-13a.md).

Final acceptance on 2026-11-26 established:

- **741 frozen C artifacts audited and 731/731 archive comparisons passed.**
  Only creation time and its dependent header checksum are normalized;
  compressed payload bytes remain unchanged. Each case tests and extracts both
  reference and generated archives with the final Rust executable: 1,462 archive
  tests and 1,462 extracted-tree checks.
- **219/219 original legacy archives passed** archive testing and extraction
  against independently expected file hashes, separate from the modern matrix.
- **223 debug and 223 release workspace tests passed**, covering codecs,
  truncation/corruption, metadata, SFX, progress, concurrent/reentrant operations
  and native POSIX filesystem behavior. Formatting and Clippy with warnings
  denied also passed. Clippy is Rust's static code-quality checker; behavioral
  tests and archive comparisons provide the correctness evidence.
- **748 primary benchmark comparisons plus eleven targeted repeats** cover
  33 modern workloads in both directions, all 219 original legacy archives, and six separately labeled
  derived run controls: **12,144 measured samples plus 1,518 excluded warmups**.
  Every timed archive matches its verified preflight bytes/size; every timed
  extraction matches the independent file tree. Failed C directions are excluded.

The [current acceptance report](docs/validation/legacy-neon-29.md) records exact
source/executable identities, all individual results, reference failures and
remaining limits. The [preceding campaign report](docs/validation/codec-performance-15.md)
retains its historical results.
The [C reference record](docs/validation/c-reference.md) documents the
preceding original-UHARC comparisons, including the separate full-path contract.
These are finite corpus results, not a promise that every possible archive works.

## Performance versus C

Fresh end-to-end CLI measurements from **2026-11-26, Apple M3 Max / native
macOS ARM64**, with ordinary portable Rust release settings: thin LTO and one
codegen unit, Rust 1.98.1 / LLVM 22.1.8, no native-CPU flags or PGO.

Three baselines stay separate:

- **Frozen C:** our C-stage commit `4170fe74aac125a89a0fbc55846a04c774248175`,
  Apple Clang 21.0.0, `-O3 -fno-strict-aliasing`. It is the exact-byte modern
  reference and supports UHA04. [Binary/build provenance](references/c/README.md).
- **Newer C:** upstream `seb3773/uharc` revision
  `dde87c26501855069580ea44359b00519f9e4eaf`, built natively with `-O3`,
  `-std=c99`, `-fno-strict-aliasing`, `-DNDEBUG`. Its correctness is checked per
  direction; valid outputs differ from frozen C in normalized bytes, and some
  differ in size.
- **Starting Rust:** the preceding codec campaign's final portable build,
  already supporting all 219 original legacy archives. The detailed report
  compares it directly with this checkpoint to isolate the four legacy changes.

Each baseline has its own interleaved Rust samples. Absolute runtimes varied
across series; ratios use samples from the same comparison, so do not mix Rust
times from different tables. All binary/source hashes are in the
[current report](docs/validation/legacy-neon-29.md). Neither C reference is the
original proprietary Windows executable.

### All eight modes versus frozen C

Solid input contains **one-MiB prefixes of each of the 12 Silesia files: 12 MiB
total**. Times are median elapsed milliseconds, including startup and archive I/O.
**Throughput ratio = C time / Rust time**; above 1 favors Rust.
**Time reduction = 100 × (1 − Rust time / C time)**. A 2× throughput ratio means
50% less elapsed time. These quantities are not interchangeable.

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 13.55 → 13.06 | 1.04× | 12.67 → 13.08 | 0.97× |
| `-mr` | 39.49 → 18.54 | 2.13× | 23.89 → 19.88 | 1.20× |
| `-mw` | 310.16 → 199.69 | 1.55× | 130.64 → 130.87 | 1.00× |
| `-mz` | 480.99 → 309.25 | 1.56× | 497.94 → 540.08 | 0.92× |
| `-mx` | 5,503.77 → 2,857.78 | 1.93× | 2,268.93 → 2,007.94 | 1.13× |
| `-m1` | 1,944.66 → 1,716.92 | 1.13× | 386.59 → 353.31 | 1.09× |
| `-m2` | 2,258.03 → 2,011.70 | 1.12× | 388.02 → 347.27 | 1.12× |
| `-m3` | 2,636.99 → 2,347.73 | 1.12× | 408.67 → 362.29 | 1.13× |

All eight preserve frozen C's normalized archive bytes and sizes. Gains do not
come from weaker compression. Small differences around 1–2% remain provisional;
short STORE/RLE cases are especially sensitive to startup and filesystem noise.

### ALZ memory and larger input

Peak RSS is whole-process memory, distinct from codec table storage.

| Compression workload | Frozen C peak RSS | Rust peak RSS | Reduction |
| --- | --- | --- | --- |
| ALZ fast, mixed | 139.2 MiB | 85.0 MiB | 39.0% |
| ALZ normal, mixed | 138.9 MiB | 85.0 MiB | 38.8% |
| ALZ best, mixed | 127.9 MiB | 72.9 MiB | 43.0% |
| ALZ best, full Mozilla / 32 MiB dictionary | 621.6 MiB | 409.0 MiB | 34.2% |

The full **51,220,480-byte Mozilla** control uses a 32 MiB dictionary/block.
Compression takes **17.866 → 17.766 s**
(1.01× throughput); extraction takes **1.301 → 1.155 s**
(1.13×). The larger control shows why mixed-input gains should not be
generalized to every file. Full CPU, RSS, size and sample ranges are retained.

### Versus newer upstream C

These are separate paired measurements. Compression compares valid but different
archive outputs, so it does not establish equal compression ratios. Extraction
uses the same verified frozen-C archive for both implementations.

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 16.82 → 18.97 | 0.89× | 19.84 → 22.13 | 0.90× |
| `-mr` | 31.36 → 18.97 | 1.65× | 19.73 → 17.00 | 1.16× |
| `-mw` | Excluded: C failed | — | Excluded: C failed | — |
| `-mz` | 473.14 → 305.44 | 1.55× | 489.92 → 500.92 | 0.98× |
| `-mx` | 3,311.45 → 2,851.96 | 1.16× | 2,431.93 → 2,308.51 | 1.05× |
| `-m1` | 1,847.45 → 1,670.73 | 1.11× | 383.74 → 353.15 | 1.09× |
| `-m2` | 2,157.84 → 2,010.85 | 1.07× | 385.28 → 346.13 | 1.11× |
| `-m3` | 2,820.60 → 2,703.99 | 1.04× | 400.29 → 362.17 | 1.11× |

Newer C's **eight LZ78 encoder controls fail cross-decoding** in accepted Rust;
**seven decoder controls fail** on the frozen interoperable archives. Those
15 directions receive no speed claim. Its tiny LZ78 decoder control passes and
is retained in the full report. Initial CLI compatibility probes are preserved;
only newer C's unsupported `--metadata=off` option is omitted for that reference.
No C binary was patched to obtain these results.

### Adverse controls and tradeoffs

The complete run includes 24 additional workloads: text, executable, medical,
image and binary input; tiny files and dictionary pruning; repetitive, literal,
escape-heavy and short-run data; large STORE and many small files; multimedia,
payload encryption and encrypted headers. Selected costs against both C baselines
are below. **Positive values mean extra elapsed time in Rust; negative values favor
Rust.** All cases, including results that favor C, remain in the detailed report.

| Workload | Frozen C: compression | Frozen C: extraction | Newer C: compression | Newer C: extraction |
| --- | --- | --- | --- | --- |
| RLE escape-heavy | +6.5% | +23.3% | +10.3% | +26.5% |
| RLE long runs | +2.3% | -16.5% | +20.9% | -4.2% |
| RLE four-byte runs | +2.0% | +0.6% | +15.8% | +2.6% |
| STORE / 1,024 files | -1.1% | +33.3% | +337.8% | +62.5% |
| LZ78 Mozilla | -10.1% | +10.1% | Excluded | Excluded |
| PPM Dickens | -40.2% | +12.9% | +14.3% | +10.1% |
| PPM medical mr | -40.6% | +4.9% | +1.9% | +4.9% |

Seven noisy modern comparisons and four small legacy costs were repeated after
the full run, with all primary results preserved. Long-run RLE extraction changed from +30.2% extra
elapsed time versus starting Rust in the first round to **-0.1%**
on repeat; repeat CPU time changed **-0.1%**. This case is sensitive
to I/O/scheduling variation. See the [confirmation table](docs/validation/legacy-neon-29.md#confirmation-of-noisy-controls)
for every repeated case; do not treat the first outlier as a stable codec cost.
Escape and four-byte-run compression still showed **+6.5% /
+8.2%** extra elapsed time on repeat, with **+0.2% /
+1.0%** CPU changes. Both rounds remain visible; these small,
I/O-sensitive costs are not claimed as stable codec improvements.

The modern source paths did not change in tasks 1–4; their starting-Rust series
is a control, not evidence of a new modern-codec optimization. Differences and
scatter are recorded per workload. Earlier campaign percentages must not be
added to this checkpoint's measurements.

### Legacy filesystem extraction

Every original archive is timed with `x`: **decoding, CRC verification and
filesystem extraction**. Each table cell gives **number of cases; geometric mean
throughput ratio**. Above 1 favors Rust. These unweighted family summaries include
tiny startup-dominated archives; the full report preserves every individual
result, including regressions. They are not predictions for a particular file.

Newer C produces wrong paths on 12 UHA02 EXE/MED archives. Their content hashes
match, but those filesystem comparisons are excluded. Separate decode+CRC-only
`t` results are explicitly labeled in the report. Starting Rust has correct
paths and covers all originals. Frozen C supplies UHA04 comparisons only.

#### UHA02

| Family | Starting Rust: n; ratio | Newer C: n; ratio |
| --- | --- | --- |
| STORE | 8; 0.99× | 6; 0.91× |
| RLE | 8; 1.00× | 6; 0.92× |
| LZ78 | 8; 1.01× | 6; 0.94× |
| COMBINED1 | 8; 1.02× | 6; 0.90× |
| COMBINED2 | 8; 1.02× | 6; 0.90× |
| COMBINED3 | 8; 1.02× | 6; 0.90× |

#### UHA03

| Family | Starting Rust: n; ratio | Newer C: n; ratio |
| --- | --- | --- |
| STORE | 4; 0.97× | 4; 0.91× |
| RLE | 3; 1.00× | 3; 0.88× |
| LZ78 | 5; 1.01× | 5; 0.92× |
| LZP | 10; 1.00× | 10; 0.96× |
| PPM | 10; 0.99× | 10; 2.92× |
| COMBINED1 | 7; 1.00× | 7; 1.14× |
| COMBINED2 | 23; 0.99× | 23; 1.08× |
| COMBINED3 | 6; 1.00× | 6; 1.04× |

#### UHA04

| Family | Starting Rust: n; ratio | Newer C: n; ratio | Frozen C: n; ratio |
| --- | --- | --- | --- |
| STORE | 8; 0.98× | 8; 0.88× | 8; 0.93× |
| RLE | 5; 1.01× | 5; 0.88× | 5; 0.99× |
| LZ78 | 12; 0.99× | 12; 0.97× | 12; 1.01× |
| LZP | 15; 1.05× | 15; 0.93× | 15; 1.08× |
| PPM | 18; 1.13× | 18; 1.21× | 18; 1.21× |
| COMBINED1 | 9; 1.00× | 9; 0.97× | 9; 1.05× |
| COMBINED2 | 26; 1.00× | 26; 0.97× | 26; 1.04× |
| COMBINED3 | 10; 1.00× | 10; 0.99× | 10; 1.08× |

Six derived run-batching controls are measured separately and do not increase
original-archive coverage. UHA03 methods 78/79 still lack independent valid
original fixtures. See [every legacy result](docs/validation/legacy-neon-29.md#legacy-family-extraction).

### What changed

The earlier campaign retained bounded ALZ match comparisons and density storage,
contiguous LZP escape sums, grouped PPM records, indexed/lazily reset LZ78 rows,
bulk RLE output, borrowed STORE payloads and multimedia stride specialization.
Its [acceptance report](docs/validation/codec-performance-15.md) links each decision,
including rejected parser, range-coder and PGO/native-build experiments.

This checkpoint adds four portable legacy changes:

| Change | Evidence and tradeoff |
| --- | --- |
| UHA04 PPM direct excluded-mass cost queries | [Task 1](docs/validation/legacy-neon-01.md): avoids constructing a fallback row for cost-only queries; text controls remain neutral. |
| UHA02 buffered arithmetic input | [Task 2](docs/validation/legacy-neon-02.md): preserves consumed bits and EOF state; EXE gains coexist with a confirmed small-image cost. |
| UHA02 stable-context run batching | [Task 3](docs/validation/legacy-neon-03.md): exact rescale/wrap/terminal boundaries; derived gains, mostly neutral originals and some random-data costs. The outlining trial was rejected. |
| UHA04 LZP smaller probability summaries | [Task 4](docs/validation/legacy-neon-04.md): 154.7 KiB less table storage, with independent interval/state oracles. Table bytes, process RSS and reset timing are reported separately. |

No explicit NEON code or new dependency is introduced. Later vector experiments
remain pending. These measurements compare particular implementations, compilers
and inputs; they do not establish a language-wide performance advantage.

### Measurement method and reproduction

Each binary/operation gets one excluded warmup and **eight alternating measured
pairs**. Timing runs serially without builds, tests or profilers. Caches are warm;
there is no CPU affinity pinning, cache flush or fsync measurement. Hash and tree
verification occurs outside timing. Wall/CPU time, peak RSS, archive sizes,
commands, identities, failure probes and every sample are retained in the
[structured evidence](docs/validation/legacy-neon-29.json).

After preparing the pinned Silesia inputs with the
[developer guide](tools/uharc-dev/README.md), run a standard comparison in a new
output directory:

```sh
cargo build --release --locked -p uharc-cli -p uharc-dev
./target/release/uharc-dev benchmark \
  --baseline-binary references/c/macos-arm64/uharc \
  --binary target/release/uharc \
  --corpus build/parity/corpus-v1/inputs \
  --output build/performance/new-comparison \
  --repetitions 8
```

The [full reproduction record](docs/validation/legacy-neon-29.md#reproduction-and-resumption)
includes all controls, legacy runs and resumable checkpoints. The frozen C
executable is macOS ARM64-specific; identify any separately built native baseline
on another host. Full parity also needs the retained reference bundle. C source
is recoverable from pinned history and is not an active Rust dependency. Original
Windows executables are external inputs for optional original-binary comparisons
or Windows self-extractor creation.

## Current scope and next work

- Native runtime acceptance and the numbers above cover **macOS ARM64 only**.
  Linux, Windows and other CPU targets need their own execution and performance
  validation despite the available platform backends and packaging targets.
- The executable is 64-bit, but existing archive limits still apply. This work
  does not introduce larger-than-32-MiB dictionaries, a new container format,
  a new compression ratio, or parallel codec execution. Independently concurrent
  jobs are tested; that is separate from multithreaded compression of one job.
- UHA03 original methods 78/79 fixture coverage remains deferred. The raw
  UHA02/UHA03 slice APIs also still need an explicit rejection for output slices
  larger than `u32::MAX`; archive-reader sizes are already bounded by the format.
- Further speed work should start with current profiles: ALZ search/model costs,
  LZP/PPM context maintenance, LZ78 phrase reconstruction, RLE escape/short-run
  handling, and CRC/filesystem overhead for many small files. Streaming,
  parallelism, SIMD and larger dictionaries are future investigations, not
  benefits claimed by these benchmarks.
- **GitHub Actions remain disabled for every branch.** Release automation will
  be enabled separately when the project is ready.

## Development and repository guide

Run the workspace tests locally:

```sh
cargo test --workspace --all-features --locked
cargo test --workspace --all-features --release --locked
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
```

Use checks proportionate to the change: documentation edits do not require
rerunning codec benchmarks. Changes to serialized behavior or shared codec code
need the relevant independent parity checks. The
[developer commands](tools/uharc-dev/README.md) cover Rust fixture generation,
parity replay, benchmark verification and packaging.

| Location | Contents |
| --- | --- |
| [crates/](docs/rust-migration.md) | Rust core codecs, archive engine, platform integration and CLI |
| [tests/](tests/README.md) | Regression fixtures and original-binary evidence |
| [corpus/](corpus/README.md) | Pinned input files and original archives |
| [docs/](docs/README.md) | Code map, format notes, workflow and validation |
| [docs/validation/](docs/validation/README.md) | Historical reports and final Rust/C measurements |
| [research/ghidra/](research/ghidra/README.md) | Unpacked-binary projects, decompiler exports and analysis-only DLL references |
| [docs/upstream/](docs/upstream/) | Original manual/license, checksums and upstream README snapshot |
| [references/c/](references/c/README.md) | Frozen C executable and source/build provenance |
| [bench/](bench/README.md) | Benchmark documentation and profiling experiments |
| [tools/](tools/README.md) | Rust development commands and research-only Ghidra hooks |

Start with the [Rust source map](docs/rust-migration.md) and
[code map](docs/code-map.md). The [function catalog](docs/refactoring/README.md)
is a historical snapshot of 1,035 native definitions linked to the original
binary's 515 named Ghidra functions, not a count of current Rust functions.
For binary research, open
[`uharc-unpacked.gpr`](research/ghidra/projects/unpacked/uharc-unpacked.gpr).

The [Rust redesign acceptance](docs/validation/rust-native-redesign.md),
[final performance acceptance](docs/validation/codec-performance-15.md),
[original-compression parity specification](docs/original-compression-parity.md)
and [roadmap](docs/roadmap.md) provide the detailed history and remaining scope.
Generated compilation artifacts and temporary reports under `target/` and
`build/` are ignored; retained validation reports and reference identities live
with the source.
