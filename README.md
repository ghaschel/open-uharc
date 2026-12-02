# Open UHARC

A native Rust compressor and extractor for UHARC archives, built from our own
binary analysis and the independent
[seb3773/uharc](https://github.com/seb3773/uharc) C reconstruction. The goals are
to preserve lossless interoperability, understand the format and its codecs,
and improve speed and memory use before exploring better compression ratios.

Release binaries run natively on Windows x64 and Apple Silicon. The macOS build
requires no Windows DLLs, Wine, Wibo or Rosetta. Production codecs, archive handling, the CLI and developer
tooling are Rust. The portable core forbids unsafe code; required OS calls are
isolated in platform modules. Operations own their state, replacing internal C
adapters, mutable codec globals and linked C test helpers.

**The completed legacy/NEON campaign reduces mixed-corpus ALZ compression time
by 6.4–7.8% versus the preceding Rust build in confirmation runs.** Targeted RLE,
LZP, multimedia and legacy workloads also improve; gains and remaining costs
against both C references are reported in the [performance summary](#performance-versus-c).

The 27-task Rust redesign, 15-task codec performance campaign and 30-task
legacy/NEON campaign are complete within the tested macOS ARM64 scope. The
latest acceptance includes all original legacy fixtures and every modern mode.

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

## Install on macOS

Install the native Apple Silicon binary from the personal Homebrew tap:

```sh
brew install ghaschel/tap/open-uharc
brew test ghaschel/tap/open-uharc
uharc create archive.uha input-directory --recursive --method alz --level best
uharc verify archive.uha
uharc extract archive.uha --directory output-directory
```

The formula downloads a compiled binary from
[GitHub Releases](https://github.com/ghaschel/open-uharc/releases), verifies its
SHA-256, and installs the `uharc` command. Rust, Wibo and Rosetta are not required.
The macOS binary targets ARM64 with a declared deployment minimum of macOS 11.
Release smoke checks run on hosted macOS 15 ARM64; the broader local validation
campaign ran on macOS 27.2.1. Windows x64 is available separately below.

Open UHARC is the native Rust successor to `muharc` and keeps the `uharc`
command name.

For direct installation, download `uharc-vVERSION-macos-arm64.tar.gz` and
`sha256sums.txt` from the same release, verify with `shasum -a 256 -c sha256sums.txt`, then extract the archive. It contains the executable and notices.
See [release and tap maintenance](docs/releases.md) for the local build,
verification and publication procedure. The general CI test workflow remains disabled; release builds run in GitHub Actions.

## Install on Windows x64

Download [uharc-v0.2.0-windows-x86_64.zip](https://github.com/ghaschel/open-uharc/releases/download/v0.2.0/uharc-v0.2.0-windows-x86_64.zip)
and `sha256sums.txt` from the same release. Compare the ZIP with
`Get-FileHash .\uharc-v0.2.0-windows-x86_64.zip -Algorithm SHA256`, then extract it.
The native unsigned `uharc.exe` uses the static MSVC runtime; Rust and Visual Studio
are not required on the receiving machine. Run it from PowerShell:

```powershell
.\uharc.exe create archive.uha input-directory --recursive --method alz --level best
.\uharc.exe verify archive.uha
.\uharc.exe extract archive.uha --directory output-directory
```

The release pipeline builds on Windows x64 and checks the packaged executable.
A successful hosted-runner check does not replace testing on your own Windows PC.
The general CI test workflow remains disabled; release automation is enabled.

## Build and use

Install stable Rust/Cargo and your platform linker/SDK, then run:

```sh
cargo build --release --locked -p uharc-cli

# Compress a directory with ALZ best mode.
./target/release/uharc create archive.uha input-directory --recursive --method alz --level best

# List archive details, verify contents, and extract.
./target/release/uharc list archive.uha --verbose
./target/release/uharc verify archive.uha
./target/release/uharc extract archive.uha --directory output-directory
```

**The executable is `target/release/uharc`.** Debug builds produce
`target/debug/uharc`. Use release builds for performance comparisons.

| Modern option | Legacy flag | Compression mode |
| --- | --- | --- |
| `--method store` | `-m0` | STORE: archive without payload compression |
| `--method rle` | `-mr` | Run-length encoding (RLE) |
| `--method lz78` | `-mw` | LZ78 dictionary coding |
| `--method lzp` | `-mz` | LZP prediction |
| `--method ppm` | `-mx` | PPM context modeling |
| `--method alz --level fast` | `-m1` | ALZ fast |
| `--method alz --level normal` | `-m2` | ALZ normal (default) |
| `--method alz --level best` | `-m3` | ALZ best |

`create`, `extract`, `list` and `verify` are the primary commands. Use
`uharc help create` or `uharc extract --help` for command-specific options;
`uharc --version` identifies the binary and `uharc self-test` runs built-in
checks. `verify ARCHIVE` checks the entire archive without extracting files;
file-selection options apply to create, extract and list.

Compression displays percentage, throughput, elapsed time and ETA. Use `--verbose`
to include packed bytes or `--quiet` to reduce output. The final report includes
file count, exact byte sizes and compression ratio. Values accept both
`--option=value` and `--option value`. `--` ends option parsing for names that
start with a dash. Existing `UHARC_OPT` legacy settings apply before explicit
command options. Recursion remains opt-in with `--recursive`.

List files retain the legacy syntax: quote paths containing spaces with double
quotes, one path or pattern per line. Examples of selection and extraction controls:

```sh
uharc create backup.uha --files-from inputs.txt --exclude '*.log'
uharc extract backup.uha --directory restored --overwrite never
uharc extract backup.uha --directory flat --flatten
uharc list backup.uha --names-only
```

`--remove-sources` on `create` removes successfully archived sources using the
existing move safeguards. It requires an explicit positive selection: an empty
list or exclusions alone cannot select the entire current directory implicitly.
Creation makes a new archive; it does not append to or update an existing one.

Legacy `a/m/x/e/l/t` commands and their switches remain supported; run
`uharc help legacy` for their syntax. For example, `uharc a -m3 -r archive.uha input`
is equivalent to `uharc create archive.uha input --method alz --level best --recursive`.
The [v0.1.1 Windows release](https://github.com/ghaschel/open-uharc/releases/tag/v0.1.1)
provides the previous interface for comparison. Archive formats and codecs have
not changed in v0.2.0. Directory tables beyond 255 entries remain supported; see
the [directory fix](docs/directory-metadata-fix.md).

Use a directory or `*` to include extensionless files; `*.*` requires a dot in
the filename. Metadata preservation does not change file selection.

### Filesystem metadata

New archives preserve metadata by default, including executable modes,
directories, symbolic links and hardlinks. Native backends handle macOS/Linux
extended attributes and ACLs, and Windows attributes, security descriptors and
named streams. The full metadata campaign ran on macOS ARM64. Native Windows
release checks cover regular-file round trips with metadata on/off; they do not
establish exhaustive Windows ACL, link or stream preservation coverage.

Use `--metadata=off` to create archives without the metadata extension for legacy
interoperability and original-format parity comparisons. Existing legacy archives
remain readable. Metadata off retains legacy DOS timestamp and attribute behavior;
it does not disable every filesystem attribute call. Extraction returns status **2** when contents are extracted but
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

Final acceptance on 2026-12-01 established:

- **741 frozen C artifacts audited and 731/731 archive comparisons passed.**
  Only creation time and its dependent header checksum are normalized;
  compressed payload bytes remain unchanged. Each case tests and extracts both
  reference and generated archives with the final Rust executable: 1,462 archive
  tests and 1,462 extracted-tree checks.
- **219/219 original legacy archives passed** archive testing and extraction
  against independently expected file hashes, separate from the modern matrix.
- **284 debug and 284 release workspace tests passed**, covering codecs,
  truncation/corruption, metadata, SFX, progress, concurrent/reentrant operations
  and native POSIX filesystem behavior. Formatting and Clippy with warnings
  denied also passed. Clippy is Rust's static code-quality checker; behavioral
  tests and archive comparisons provide the correctness evidence.
- **14 developer timing/probe tests passed in each profile**, including portable
  and bounded vector paths. The two ignored workspace entries are child-process
  fixtures invoked by their parent tests, not untested codec paths.
- **972 primary benchmark comparisons plus 35 confirmations** cover **71 modern
  workloads**, all 219 original legacy archives, and six separately labeled derived
  run controls: **16,112 measured samples plus 2,014 excluded warmups**. Every timed
  archive matches its verified preflight bytes/size; every extraction matches the
  independent tree. Failed C directions are excluded from speed claims.

The [current acceptance report](docs/validation/legacy-neon-29-final.md) records
exact source/executable identities, all individual results, reference failures
and remaining limits. The [earlier pre-merge checkpoint](docs/validation/legacy-neon-29.md)
and [preceding codec campaign](docs/validation/codec-performance-15.md) retain their
historical results. [README verification](docs/validation/legacy-neon-30-final.md)
checks the final tables and provenance.
The [C reference record](docs/validation/c-reference.md) documents the
preceding original-UHARC comparisons, including the separate full-path contract.
These are finite corpus results, not a promise that every possible archive works.

## Performance versus C

Fresh end-to-end CLI measurements from **2026-12-01, Apple M3 Max / native macOS
ARM64**. Rust 1.98.1 / LLVM 22.1.8 uses ordinary portable release settings: thin LTO,
one codegen unit, no native CPU flags or PGO. Each reference has its own interleaved
Rust samples; ratios use measurements from the same series.

- **Frozen C:** our C-stage commit `4170fe74aac125a89a0fbc55846a04c774248175`,
  Apple Clang 21.0.0, `-O3 -fno-strict-aliasing`. This is the exact-byte modern
  reference and supports UHA04. [Build provenance](references/c/README.md).
- **Newer C:** upstream `seb3773/uharc` revision
  `dde87c26501855069580ea44359b00519f9e4eaf`, Apple Clang 21.0.0,
  `-O3 -std=c99 -fno-strict-aliasing -DNDEBUG`. Correctness is checked per workload
  and direction; eligible compressed outputs differ in bytes and sometimes size.
- **Starting Rust:** the preceding codec campaign's final portable build, already
  supporting all 219 originals. Comparisons with it measure the combined effect of
  all 28 experiments, including the four legacy changes merged earlier.

The [final report](docs/validation/legacy-neon-29-final.md) pins every source and
binary. Neither C reference is the original proprietary Windows executable.

### All eight modes versus frozen C

The standard solid workload contains **one-MiB prefixes of all 12 Silesia files:
12 MiB total**. Times are median elapsed milliseconds, including startup and I/O.
**Throughput ratio = reference time / Rust time**; above 1 favors Rust.
**Time reduction = 100 × (1 − Rust time / reference time)**. A 2× throughput ratio
means 50% less elapsed time; these percentages are not interchangeable.

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 22.18 → 22.09 | 1.00× | 19.50 → 21.89 | 0.89× |
| `-mr` | 38.64 → 18.58 | 2.08× | 19.63 → 16.35 | 1.20× |
| `-mw` | 318.05 → 207.10 | 1.54× | 124.61 → 123.99 | 1.00× |
| `-mz` | 468.05 → 297.25 | 1.57× | 483.13 → 492.88 | 0.98× |
| `-mx` | 4,845.41 → 2,491.56 | 1.94× | 2,068.59 → 2,013.84 | 1.03× |
| `-m1` | 1,913.96 → 1,517.98 | 1.26× | 385.05 → 352.90 | 1.09× |
| `-m2` | 2,247.24 → 1,858.30 | 1.21× | 385.66 → 347.20 | 1.11× |
| `-m3` | 2,593.13 → 2,163.08 | 1.20× | 385.24 → 348.87 | 1.10× |

Starting and final Rust preserve frozen C's normalized archive bytes and sizes
on **all 71 workloads**. Gains do not come from weaker compression. Differences
around 1–2% and short startup/IO-sensitive cases remain provisional.

### Versus newer upstream C

Compression compares eligible but different archive outputs; it does not establish
equal compression ratios. Extraction uses the same verified frozen-C archive.

| Mode | Compress: reference → Rust ms | Throughput ratio | Extract: reference → Rust ms | Throughput ratio |
| --- | --- | --- | --- | --- |
| `-m0` | 18.38 → 21.38 | 0.86× | 11.74 → 12.95 | 0.91× |
| `-mr` | 31.37 → 18.85 | 1.66× | 19.00 → 16.72 | 1.14× |
| `-mw` | Excluded: C failed | — | Excluded: C failed | — |
| `-mz` | 463.03 → 297.74 | 1.56× | 480.82 → 495.39 | 0.97× |
| `-mx` | 2,883.07 → 2,468.94 | 1.17× | 2,071.28 → 2,029.39 | 1.02× |
| `-m1` | 1,828.65 → 1,515.79 | 1.21× | 384.15 → 353.58 | 1.09× |
| `-m2` | 2,144.34 → 1,859.46 | 1.15× | 385.12 → 347.65 | 1.11× |
| `-m3` | 2,463.45 → 2,155.70 | 1.14× | 383.19 → 347.73 | 1.10× |

Newer C's **10 LZ78 compression cases pass self-roundtrips but fail cross-decoding**;
**nine extraction cases fail** on frozen interoperable archives. Those 19 directions
receive no speed claim. The one-byte LZ78 decoder control passes. Only newer C's
unsupported `--metadata=off` option is omitted; neither C binary was patched.

### What this campaign improves

The following controls compare final Rust directly with campaign-start Rust.
Positive percentages mean **less time**. Both primary and confirmation results
are shown; isolated task percentages are never added together.

| Workload | Direction | Primary elapsed reduction | Repeat elapsed reduction | Repeat CPU reduction |
| --- | --- | --- | --- | --- |
| ALZ fast / mixed | compress | 8.44% | 7.82% | 7.84% |
| ALZ normal / mixed | compress | 6.79% | 6.58% | 6.60% |
| ALZ best / mixed | compress | 6.50% | 6.38% | 6.39% |
| ALZ best / full Mozilla | compress | 3.97% | 3.90% | 3.89% |
| RLE / 16 MiB runs | compress | 31.30% | 31.07% | 34.89% |
| LZP / 14 MiB repetitive | compress | 29.26% | 29.20% | 30.86% |
| LZP / stride-3 multimedia | compress | 24.20% | 24.67% | 28.66% |
| LZP / stride-3 multimedia | extract | 26.67% | 28.10% | 32.68% |
| LZP / long initialized source | extract | 28.30% | 27.48% | 34.44% |
| LZP / ring and block wrap | extract | 22.49% | 25.22% | 33.13% |

These gains are workload-specific. Mixed LZP differences stay around 1–1.5%;
PPM/LZ78 and ALZ extraction remain essentially unchanged from starting Rust.
General-data copy gains are small, and the larger sparse-executable result combines
marker scanning with LZP improvements. Many retained mechanisms remove scalar work;
compiler-generated NEON does not explain the entire campaign gain.

### ALZ memory and larger input

Peak RSS measures the whole process, separately from codec table storage.

| Compression workload | Frozen C RSS | Rust RSS | Reduction |
| --- | --- | --- | --- |
| ALZ fast / mixed | 140.50 MiB | 85.00 MiB | 39.50% |
| ALZ normal / mixed | 138.91 MiB | 84.95 MiB | 38.84% |
| ALZ best / mixed | 126.81 MiB | 72.89 MiB | 42.52% |
| ALZ best / full Mozilla | 619.59 MiB | 408.55 MiB | 34.06% |

The full **51,220,480-byte Mozilla** control uses a **32 MiB dictionary/block**.
Against frozen C, compression takes **15.380 → 14.147 s**
(1.09× throughput); extraction takes **1.315 → 1.163 s**
(1.13×). Task 4's **154.7 KiB** table-storage reduction is a different
measurement. The final executable is **17,072 bytes larger** than starting Rust.

### Adverse controls and tradeoffs

The complete matrix includes tiny files, dictionary pruning, text, executable,
medical and image data; repetitive/literal/escape-heavy/short-run inputs; large
STORE and many small files; multimedia and encryption. Selected remaining costs
are below. **Positive values mean extra elapsed time in Rust; negative values
favor Rust.** All inputs and both directions remain in the detailed report.

| Workload | Frozen C: compress | Frozen C: extract | Newer C: compress | Newer C: extract |
| --- | --- | --- | --- | --- |
| LZP / mixed | -36.5% | +2.0% | -35.7% | +3.0% |
| RLE / escape-heavy | +1.4% | +22.2% | +13.2% | +28.4% |
| RLE / long runs | -30.8% | +1.9% | -19.2% | -0.9% |
| RLE / four-byte runs | -9.5% | +0.6% | +1.4% | +2.2% |
| STORE / 1,024 files | +0.0% | +44.9% | +340.1% | +94.4% |
| LZ78 / Mozilla | -12.0% | +6.8% | Excluded | Excluded |
| PPM / Dickens | -40.3% | +17.7% | +14.7% | +17.7% |
| PPM / medical mr | -40.4% | +7.9% | +1.7% | +8.2% |

The many-file STORE cost remains essentially unchanged versus starting Rust.
The fresh skewed-LZP extraction regression did not repeat: confirmation measured
0.59% less elapsed and 0.84% less CPU time. The tiny UHA03 STORE outlier repeated
at 3.00% more elapsed but 3.83% less CPU; the table-heavy executable control at
2.33% more elapsed and 0.54% more CPU. Those results remain provisional.
All 35 confirmations and their selection rules are in the
[final report](docs/validation/legacy-neon-29-final.md#confirmations-and-adverse-results).
Task reports retain their narrower tradeoffs and rejected candidates.

### Legacy filesystem extraction

Each cell below gives **case count; unweighted geometric mean throughput ratio**
for filesystem extraction (`x`: decode, CRC and output writes). Above 1 favors
Rust. Tiny archives have the same weight as larger ones, so family summaries do
not predict a particular large-file workload. Individual adverse results remain
in the [complete tables](docs/validation/legacy-neon-29-final.md#legacy-family-extraction).

Newer C's 12 UHA02 EXE/MED path failures are excluded from `x`, making its family
membership different from starting Rust. Separate decode+CRC-only `t` comparisons
are clearly labeled in the report. Frozen C supplies UHA04 comparisons only.

#### UHA02

| Family | Starting Rust: n; ratio | Newer C: n; ratio |
| --- | --- | --- |
| STORE | 8; 1.00× | 6; 0.91× |
| RLE | 8; 1.00× | 6; 0.92× |
| LZ78 | 8; 1.01× | 6; 0.94× |
| COMBINED1 | 8; 1.03× | 6; 0.90× |
| COMBINED2 | 8; 1.02× | 6; 0.90× |
| COMBINED3 | 8; 1.03× | 6; 0.90× |

#### UHA03

| Family | Starting Rust: n; ratio | Newer C: n; ratio |
| --- | --- | --- |
| STORE | 4; 0.98× | 4; 0.90× |
| RLE | 3; 1.02× | 3; 0.90× |
| LZ78 | 5; 1.00× | 5; 0.95× |
| LZP | 10; 1.14× | 10; 1.08× |
| PPM | 10; 1.00× | 10; 2.94× |
| COMBINED1 | 7; 1.01× | 7; 1.12× |
| COMBINED2 | 23; 1.00× | 23; 1.08× |
| COMBINED3 | 6; 1.00× | 6; 1.05× |

#### UHA04

| Family | Starting Rust: n; ratio | Newer C: n; ratio | Frozen C: n; ratio |
| --- | --- | --- | --- |
| STORE | 8; 1.01× | 8; 0.87× | 8; 0.94× |
| RLE | 5; 1.01× | 5; 0.89× | 5; 0.98× |
| LZ78 | 12; 1.01× | 12; 0.96× | 12; 1.02× |
| LZP | 15; 1.34× | 15; 1.22× | 15; 1.40× |
| PPM | 18; 1.13× | 18; 1.22× | 18; 1.22× |
| COMBINED1 | 9; 1.02× | 9; 0.99× | 9; 1.10× |
| COMBINED2 | 26; 1.02× | 26; 0.98× | 26; 1.06× |
| COMBINED3 | 10; 1.02× | 10; 1.03× | 10; 1.12× |

UHA02 executable combined-mode controls repeat 10.54–11.40% less elapsed time
versus starting Rust, while general originals remain mixed. Six derived run
controls are separate and do not increase original-fixture coverage. Independent
valid UHA03 method-78/79 original fixtures remain deferred.

### Retained changes and rejected experiments

The previous [codec campaign](docs/validation/codec-performance-15.md) established
the starting implementation. This campaign retains 17 task outcomes, rejects ten,
and adds one safe auto-vectorization investigation. No SIMD dependency, unsafe
core exception, new format or architecture dispatch was added.

| Area | Retained work and evidence |
| --- | --- |
| Legacy PPM and UHA02 models | Direct PPM cost queries, buffered arithmetic input, stable-context runs and widened rescaling ([1](docs/validation/legacy-neon-01.md), [2](docs/validation/legacy-neon-02.md), [3](docs/validation/legacy-neon-03.md), [10](docs/validation/legacy-neon-10.md)). |
| Legacy LZP and ALZ | Smaller LZP summaries, fused fallback rows, caller-specific descending search and initialized ALZ copies ([4](docs/validation/legacy-neon-04.md), [5](docs/validation/legacy-neon-05.md), [12](docs/validation/legacy-neon-12.md), [13](docs/validation/legacy-neon-13.md)). |
| Modern ALZ | Direct encoder totals and bounded match comparison ([11](docs/validation/legacy-neon-11.md), [14](docs/validation/legacy-neon-14.md)). |
| Modern LZP and RLE | Guarded word comparisons/run counting and bounded initialized LZP output spans ([15](docs/validation/legacy-neon-15.md), [17](docs/validation/legacy-neon-17.md), [27](docs/validation/legacy-neon-27.md)). |
| Filters | Portable executable-marker scanning, forward media strides 1/2/3, inverse stride 3 and scalar fax transposition ([19](docs/validation/legacy-neon-19.md), [21](docs/validation/legacy-neon-21.md), [22](docs/validation/legacy-neon-22.md), [26](docs/validation/legacy-neon-26.md)). |

Parallel symbol searches, update/rescale variants, RLE literal scans, UHA02 marker
scans, relocation shuffling, predictor/error arithmetic, record lookup and LZ78
emission candidates were rejected where archive results did not justify them.
Their tests and negative evidence remain in the
[28-task review](docs/validation/legacy-neon-29-final.md#review-of-every-experiment).
These measurements compare particular implementations and compilers, not languages.

### Measurement method and reproduction

Each binary/operation gets one excluded warmup and **eight alternating measured
pairs**. Timing is serial, without overlapping builds, tests or profilers. Caches
are warm; there is no CPU pinning, cache flush or fsync. Hash/tree verification
and cleanup occur outside each timed child. Wall/user/system/CPU time, peak RSS,
archive sizes, commands, identities, failures and raw samples are in the
[structured evidence](docs/validation/legacy-neon-29-final.json).

After preparing the pinned Silesia inputs with the
[developer guide](tools/uharc-dev/README.md), a standard comparison in a new output
directory can be run with:

```sh
cargo build --release --locked -p uharc-cli -p uharc-dev
./target/release/uharc-dev benchmark \
  --baseline-binary references/c/macos-arm64/uharc \
  --binary target/release/uharc \
  --corpus build/parity/corpus-v1/inputs \
  --output build/performance/new-comparison \
  --repetitions 8
```

The [full reproduction record](docs/validation/legacy-neon-29-final.md#reproduction-and-resumption)
adds every control, legacy run, reference preflight and per-process checkpoint.
The retained reference bundle, historical binaries and pinned inputs are required
for the exact comparison; they are not all supplied by a fresh checkout. Identify
any native reference rebuilt on another host. C source is recoverable from pinned
history and is not an active Rust dependency. Original Windows executables remain
external inputs for optional original-binary comparisons or Windows SFX creation.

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
  parallelism, further architecture-specific SIMD work and larger dictionaries
  remain future investigations, beyond the completed safe-vector experiments.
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
[latest performance acceptance](docs/validation/legacy-neon-29-final.md),
[preceding codec acceptance](docs/validation/codec-performance-15.md),
[original-compression parity specification](docs/original-compression-parity.md)
and [roadmap](docs/roadmap.md) provide the detailed history and remaining scope.
Generated compilation artifacts and temporary reports under `target/` and
`build/` are ignored; retained validation reports and reference identities live
with the source.
