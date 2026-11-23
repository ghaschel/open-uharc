# Rust-native redesign baseline and inventory

Task 1 completed on 2026-11-20 in `.worktrees/rust`, branch `rust/migration`.
This is an inventory of the accepted implementation, before the ownership and
API redesign. It changes documentation and evidence only.

The [machine-readable baseline](../validation/rust-native-baseline.json) contains
per-file hashes and migration assignments, foreign declarations and call-site
locations, Rust functions with inherited ABIs, mutable statics, pointer fields,
allocator calls, initialization/reset functions, and exact parity case IDs.
Use it with the [numbered tasks](../superpowers/plans/2026-11-20-rust-native-redesign.md).

## Identity and existing evidence

| Item checked now | Result |
| --- | --- |
| Accepted Rust source/configuration manifest | All 164 files match |
| Accepted release and debug executables | Both hashes match |
| Frozen C source under `src/` | All 175 files match |
| External frozen reference bundle | All 741 files match, including its binary and source archive |
| Full Silesia benchmark inputs | All 12 hashes match |
| Saved release/debug replay reports | All four report hashes match |

Release binary: `target/release/uharc`, SHA-256
`5da55083b03b56182c83cb1a539771654dd5189a477f115ae728e455ce87195e`.
Debug binary: `target/debug/uharc`, SHA-256
`1676bc8d516f1fc64351e00eb3436b84f800480be9444a9212329b233dba666e`.

The C bundle is at `../../build/parity/c-reference-2026-11-19` relative to this
worktree. Its executable hash is
`12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000`.
Its index, source archive, complete file hashes and original executable/wibo
provenance are pinned in the baseline. This bundle remains external reference
material; ordinary Cargo builds do not compile or link it.

The accepted source manifest has no drift. Existing uncommitted full-port,
benchmark and planning work predates this inventory; HEAD remains
`7248be551b1bd9eff31788d1095fde9778de513b`. A source manifest identifies the actual
accepted working tree more accurately than HEAD alone. No historical evidence
was overwritten and no Git checkpoint was created.

Reuse the existing [Rust acceptance](../validation/rust-complete.md): 731 release
cases (374 expanded, 224 gate, 133 corpus), 66 debug cases, and the separately
recorded full-path interoperability and functionality checks. These are finite
case results, not a proof about every possible input. Windows/Linux runtime
acceptance remains deferred. The previous cross-target compilation evidence
remains in the accepted report.

The [existing performance measurements](../validation/c-vs-rust-performance-2026-11-20.md)
cover all eight modes on a 12 MiB mixed sample plus full Mozilla with `-m3
-md32768 -b32768`. The baseline retains flags, input/binary hashes, compressed
sizes, comparison results, timing and memory summaries; the original report
retains raw samples. Each case used one warm-up and six measured repetitions
per operation/binary. No benchmarks, builds, codec tests or parity replays were
run for this documentation task.

## Scope and how to read the inventory

The source catalog covers non-ignored project source/configuration, including
untracked files and all three platform backends. Generated build products are
pinned separately. Research databases and binary fixtures are not treated as
executable source. A `.c` file used as a compression input remains a fixture.

The declaration inventory is lexical, with source locations and manually
reviewed subsystem contracts. It deliberately includes unused SDK layouts,
frozen diagnostic branches and target-specific declarations. It is not a
compiler reachability analysis or a proof of ownership/unsafe correctness.
Counts include repeated declarations across modules and platforms:

| Inventory item | Count |
| --- | ---: |
| Source/configuration files | 476 |
| Foreign-block declarations, including internal Rust symbol references | 785 |
| Rust function definitions retaining `extern "C"` or `extern "system"` | 1,485 |
| Rust `static mut` declarations, including function-local caches and tables | 882 |
| Raw-pointer or callback fields in structs/unions | 234 |
| Named initialization/reset/allocation/cleanup functions | 85 |
| Lexical `malloc`/`calloc`/`realloc`/`free` calls | 1,231 |

Many mutable tables are effectively constants. Their presence does not mean
882 independent runtime state machines. Likewise, an `extern "C"` Rust function
does not mean its implementation is written in C.

## Responsibility and migration map

| Current location or responsibility | Tasks | Intended disposition |
| --- | --- | --- |
| Core options/errors; shared C-layout types | 2, then owning subsystem tasks | Typed Rust interfaces; split types beside their owners |
| `shared/progress.rs`, CLI progress, encoder configuration globals | 3, 22 | Per-operation options and progress sink; no callback reentrancy hazard |
| `shared/rangecoder.rs` and probability primitives | 4 | Owned writer, borrowed input slices, explicit error propagation |
| Safe RLE/CRC plus `shared/codecs.rs` adapters | 5–6, 22–23 | Remove extra allocation/copy, raw output slots, C ABI and oracle hooks |
| Filters, crypto and classification helpers | 7, 12, 15 | Safe transforms; preserve filter ordering and classification decisions |
| `shared/lz78.rs` | 8 | Owned dictionary and bit reader/writer |
| `shared/lzp*.rs` | 9 | Owned model/history with exact boundary resets |
| ALZ state, arenas, shared models | 10 | Owned arenas, immutable tables, explicit reusable scratch |
| ALZ decoding / encoding and parsing | 11 / 12 | Safe decoder / encoder using the owned models |
| PPM models/frontier / decode / encode | 13 / 14 / 15 | Owned model state and precise block transitions |
| Legacy 0.4 dispatch, dec2/dec3 / dec4/dec5 | 16 / 17 | Safe legacy decoders; explicit address/index semantics |
| Archive reading, portable metadata / writing and dispatch | 18 / 19 | Owned members and safe format serialization |
| Filesystem, metadata, console, clocks and platform bindings | 20 | Safe services; retain only necessary native OS interfaces |
| CLI options, paths, workflows and executable entry | 21 | Normal Rust entry and typed options; preserve observable CLI behavior |
| Remaining ABI adapters and shared state | 22 | Remove project C ABI and prove independent operation lifetimes |
| Behavior tests, C harnesses, optional oracle, validation wrappers | 23 | Rust tests; remove `c-oracle`, build script and linked C oracle |
| Corpus/fixtures, parity, reference freezing and replay | 24 | Rust orchestration; retain pinned data and external reference binary |
| `bench/` Python, shell and C harness | 25 | Rust benchmark runner with equivalent measurements and verification |
| Build/package scripts, CI, research orchestration, migration tools | 26 | Rust maintained orchestration; retire one-time translation tools |
| Historical `src/`, C Makefiles and remaining reference audit | 27 | Remove from active project after replacement acceptance; retain provenance externally/history |

Every catalog entry has numbered tasks. Ghidra's two Java scripts are the
specific host-language exception: they call Ghidra's Java API inside its JVM.
`tools/ghidra/organize_exports.py` is ordinary orchestration to migrate in Task
26. Decompiled C exports under `research/` are evidence, not application code.

The source catalog classifies 160 files as application/configuration, 83 as
tests/tooling, 230 as retired reference/fixture source, and three as external
research integration. Reference C remains available to transitional tests and
benchmarks; “retired reference” means excluded from production, not already
deleted. CRC/RLE sources/headers are additionally classified as active test
inputs because the optional oracle includes them directly.

## Runtime and build boundaries

`uharc-core` uses safe Rust and the standard library. `uharc-engine` depends on
it, with `libc` only on Linux (locked 0.2.185; manifest requirement 0.2.174).
`uharc-cli` depends on the engine. Production on macOS has no external Cargo
runtime dependency. Native system libraries remain normal OS dependencies.

`crates/uharc-engine/build.rs` returns immediately unless `c-oracle` is enabled.
That optional feature runs `xcrun clang`/`ar` for `tests/oracle.c`, which includes
the frozen CRC/RLE sources under renamed symbols. Remove the feature, `links`
key, build script and tests' foreign oracle declarations in Task 23.

| Existing foreign interface | Migration rule |
| --- | --- |
| Allocation, byte copying, string parsing, sorting, numeric math | Rust ownership, slices, parsing/sorting/math; no permanent C wrapper |
| C `FILE`, formatted output/input, standard stream globals | Rust I/O and formatting, preserving redirection, errors and SIGPIPE behavior |
| Project `uha_*` and frozen research symbols declared through foreign blocks | Internal Rust references/adapters to remove; not OS exceptions |
| Optional `c_reference_*` functions | Test-only oracle, Task 23 |
| `stat`/directory handles, `openat`/no-follow operations, symlink and time services | Use safe Rust where behavior permits; retain reviewed platform bindings where required |
| macOS xattrs/ACLs/flags, Linux xattrs, Windows reparse/security/stream APIs | Concrete native OS capabilities; safe platform-owned wrappers in Task 20 |
| Console modes, priority, process arguments and clocks | Rust APIs where sufficient; otherwise narrow OS integration in Tasks 20–21 |

The JSON distinguishes declarations from lexical call references and marks
target/context. Some unresolved research extern declarations only occur in
discarded branches; their existence is not evidence that a shipped executable
depends on those symbols. They are cleanup items, not interfaces to preserve.

## CLI defaults, switches and environment

The current default is **`-m2`**, because `method=1` and `alz_class=1` select ALZ
class 1. Other defaults from `cli/entry.rs`:

| Setting | Effective initial value |
| --- | --- |
| Dictionary | Default selection (`dict_kb=0`, `have_md=0`); global initially 0 |
| Multimedia | Enabled (`nomm=0`); CLI writes this each invocation |
| Header encryption | `ph_mode=1`, meaningful with a password |
| Metadata / empty directories | Metadata on; empty directories initially auto (`-1`), resolves to metadata setting |
| Paths / target | Automatic path mode (`-1`); recursion changes automatic to relative; target `.` |
| Display | 1 |
| Buffer setting | 1,024 KiB parsed; currently ignored by archive creation |
| Overwrite / yes | Prompt; no automatic yes |
| List / exclusion prefixes | `@` / `!` |
| Recursion, archive-bit clear, bits/byte, idle priority, pause, SFX, VM, Unix paths, bare listing | Off |
| Password, attribute mask, log path, SFX stub | Empty/unset |

These are the accepted parser forms; unsupported or ignored behavior is recorded
explicitly rather than silently fixed during redesign. Switches accept `-` and
the legacy `/` prefix when a slash-prefixed argument is unambiguously a switch.
`--` stops switch parsing.

| Forms after the prefix | Meaning / constraint |
| --- | --- |
| `m0`, `mr`, `mw`, `mz`, `mx`, `m1`, `m2`, `m3` | Store, RLE, LZ78, LZP, PPM, ALZ classes 0/1/2 |
| `md`, `md+`; `md-`; `md[a..p]`; `md<number>` | Default; disable ALZ matching; powers of two 1–32,768 KiB (letter form case-insensitive); numeric values must be powers of two in that range |
| `mm`, `mm+`, `mm-` | Multimedia enabled/disabled; executable transform remains independently eligible |
| `pw<text>`; `pw` | Password, at most 255 bytes stored; prompt when omitted |
| `ph`, `ph+`, `ph-` | Header encryption enabled/disabled |
| `p-`, `pr`, `pf`, `pe` | Path modes 0, 1, 2, 3; preserve existing path semantics |
| `op`; `o`, `o+`; `o-` | Prompt; overwrite; skip |
| `t<dir>` or `t <dir>` | Extraction target, at most 1,023 bytes stored |
| `y`, `y+`, `yes`, `y-` | Assume yes / disable |
| `ac`, `ac+`, `ac-` | Clear source archive attribute / disable |
| `ae<mask>` | Attribute exclusion mask, at most 63 bytes stored |
| `bpb`, `bpb+`, `bpb-` | Bits-per-byte listing display / disable |
| `b<number>` | Buffer value via existing integer parser, minimum 50 KiB; passed through but not consumed by create implementation |
| `d0`, `d1`, `d2` | Display level |
| `ed`, `ed+`, `ed-` | Include/exclude empty directories |
| `idle` | Request idle process priority |
| `lg<file>` or `lg <file>` | Log path, at most 1,023 bytes stored |
| `px` | Pause at exit |
| `r`, `r+`, `r-` | Recursive scan / disable |
| `sfx[stub]` | Request SFX; optional stub path, at most 1,023 bytes stored; platform/stub restrictions remain |
| `vm`, `vm+`, `vm-` | Parsed into `vm_mode`; no consumer in current application |
| `@<char>`, `!<char>` | Replace list/exclusion prefix character |
| `u`, `--unix`; `1`, `--bare` | Unix-style paths; bare listing |
| `--metadata=on`; `--metadata=off`, `--legacy` | Metadata extension on/off |

The double-hyphen forms above are complete spellings, not an extra prefix.
Commands `a/m` create/move, `x/e` extract with paths/flat, `l` lists, `t` tests.
`-1`/`--bare` in command position also selects listing. Help forms are `-h`,
`--help`, `-?`, `/?`, `help`; `--selftest`/`--test` invoke self-test. No arguments
shows help. The command parser accepts letters from `amxelvth`, but `v`/`h`
have no dispatch branch and fail; do not infer a working verbose/help command
from that character list. Invalid switches/command or missing archive use 255.

`UHARC_OPT` is the application's explicit environment option source, read before
arguments so later switches override it. Tokenization supports whitespace and
double quotes, with a 1,024-byte token buffer. Native time conversion still
depends on process timezone; parity harnesses pin `TZ=UTC`, `LC_ALL=C`, `LANG=C`
and remove `UHARC_`/`UHA_` variables. Preserve that reproducibility contract.

The many literal `UHA_*` labels in ALZ are **not active environment switches**:
`alz_promoted_feature_enabled` ignores its argument and returns 1. Other old
experimental hooks are frozen to null/default choices; do not reactivate
`getenv` while making them idiomatic. Cargo build variables belong to the
optional oracle/build workflow; `CC` and `UHARC_SFX_STUB` belong to transitional
test tooling, not compressor options.

## Codec choices and reset contracts

Dictionary default, disabled and explicit values must remain distinct. General
order selection starts at 1 KiB, default cap 4,096 KiB, explicit cap at most
32,768 KiB. It grows while the current size is **less than or equal** to the
input size, until capped. Disabled uses a 1 KiB descriptor and separately turns
off ALZ matching; it is not interchangeable with default or an empty buffer.

| Codec | Order / initial behavior | Reset and continuation to preserve | Tasks |
| --- | --- | --- | --- |
| Store | Order 0; concatenate solid members | Stateless copying; progress at bounded chunks | 19 |
| RLE | Order 1; safe core with raw adapter | Stateless per solid payload; empty solid input has its existing special wrapper encoding; decoder may initialize only a prefix before error | 5–6 |
| LZ78 (`mw`) | Orders 2–7; default/capped dictionary 32 KiB | One dictionary spans all solid members. Initial width 9, previous code NONE; encoder next code FIRST, decoder next RUN. Stream control/rebuild rules reset it, not each member | 8 |
| LZP (`mz`) | Orders 8–23; `lzp_reset` seeds range coder, model, zero history and sentinel hash/pair positions | Boundary selection groups members around 64 KiB targets, including small descending-size groups. At selected boundaries reset literal model and reduce decision split/total with `(split+7)>>3`, `(total+15)>>3`; retain history/coder continuity | 9 |
| PPM (`mx`) | Orders 24–39; allocate/initialize model, read/emit block header, reset block tables | Boundary target depends on byte class (`0x40000 >> (class*2)`), E0 length, detransform threshold and member ends. Class promotion and BC1 reset/block-reset are distinct. Global classifiers, cost state and frontier state currently remain shared | 13–15 |
| ALZ (`m1..m3`) | Orders 40–87, 16 per class; invalid API class coerces to 0; CLI default class 1 | Mode-specific state/range setup, block/member transitions, prepass/main-pass resets and cached workspace reuse all matter. Scratch capacity retention must not retain semantic state across independent operations | 10–12 |
| Legacy 0.4 | Archive dispatch selects dec2/3/4/5; decode only | Preserve decoder-specific init/free, block boundaries, fixed-width arithmetic and dec4 virtual-address/index wrapping. No encoder defaults to invent | 16–17 |

For nonempty LZ78/LZP, default family 3 allows executable and multimedia
transforms; `mm-` chooses family 1. ALZ and PPM use family 1, with their own
internal multimedia/class decisions; PPM also requests the executable filter's
byte-swap behavior. Eligible members are at least 1,024 bytes; executable
classification precedes the separate multimedia transform when family bit 2
permits it. Store/RLE wrapper families and empty-input special cases must remain
exact. Metadata may internally use LZP, with progress paused around wrapping so
internal work does not replace the visible payload counters.

ALZ dispatch supplies `escape_sel=0`, `min_len=2`, `tok2_min=2`, `lazy=1`;
the driver clamps minimum lengths to 2 and lazy depth to 1. PPM computes its
initial byte class/E0 boundary from member data. Initial class selection is 0
when byte class is 0, multimedia is disabled, or the first nonempty member is
shorter than `0x3100` bytes; otherwise it runs the existing cost selector on
at most that window. The current Rust dispatcher decodes and compares its
encoded PPM candidate before accepting it, including in release builds, then
resets `uharc_ppm_class` to 0. Keep that cost and behavior visible when Task 15
separates encoding from optional verification; it is not a Task 1 change.

The JSON's lifecycle list points to actual initialization/reset/free functions.
Some initialization is inline in encode/decode drivers rather than a separately
named function. Consult those drivers as well as the list when migrating a codec.

## Ownership, allocation and operation isolation

| Current data | Ownership contract and migration hazard |
| --- | --- |
| Encoder input, member ends, `uha_member` data/name | Borrowed for the call; caller keeps backing storage live |
| Decoder output pointer | Borrowed writable storage; errors can leave only a prefix initialized |
| Encoder `out`/`outlen` slots | Borrowed slots; successful allocation transfers to caller, which uses C `free` today; never construct a Rust `Vec` from a C allocation |
| `uha_rcw.buf` | Realloc-managed owned buffer; successful encoders detach it before writer cleanup; prepasses can retain scratch separately |
| `uha_reader.data`, LZ78 reader | Borrowed compressed input |
| RLE adapter | Safe `Vec` output is copied to a second malloc buffer; remove this copy in Task 5 |
| LZ78 dictionary/writer; LZP history/hash tables | Operation-owned allocations; dictionaries/history have codec-specific continuation rules |
| PPM model | Owns allocated tables/history freed by `ppm_model_free`; writer pointer and classifier/cost views borrow other storage |
| ALZ decoder/context | Output/writer are borrowed; decoder owns its window, while encoder binds context pointers into retained global scratch. Do not free every non-null field independently |
| ALZ arenas, oracle traces, cost blocks | Explicit owned allocations, sometimes retained globally or exposed as views; snapshots and pass reuse must retain the same semantic reset order |
| `uha_alz_ws` / `uha_alz_encode_ws` | Legacy workspace-shaped type; the wrapper ignores its workspace argument and delegates to global-scratch encoding. It does not establish instance isolation |
| Entry list and directory table | Owns entry names, item array, directory pointer array and shared directory storage; directory pointers can alias the storage pool |
| Metadata records/attributes | Own names, values, link target and attribute arrays; callback/context are borrowed; temporary lookup keys may be borrowed rather than owned |
| CLI file lists and source layout | Own strings/arrays; scan contexts and sort keys borrow them |
| Legacy dec2/3/5 | Model and I/O allocations are owned; callback contexts and cumulative member boundaries are borrowed; predictor/history cursors may alias owned buffers |
| Legacy dec4 | Owned spans/arenas plus many views into those spans, with virtual addresses; `blkord` aliases block pointers. Use an explicit arena/index model, not independent ownership per field |
| Filesystem roots, paths, native handles | Context owns tracked paths/handles; close/release exactly once on success and partial failure |
| C stream/locale/SDK layouts | Runtime-owned/borrowed or unused translated declarations; not allocations to wrap as Rust-owned data |

The JSON assigns each pointer/callback field a contract group and migration task;
function signatures retain parameter types and source locations. Alias-heavy
legacy arenas still need their owning migration's focused safety review. The
inventory does not certify that all current error paths are safe.

`run_cli` explicitly requires **one call, on the main thread, with no concurrent
or reentrant engine calls**. Progress callback/context and pause depth are
process-global; the context remains borrowed until callback removal. Encoder
dictionary/multimedia setters, ALZ scratch/pass state, PPM globals and some
initialization caches also remain shared. A mutex around one codec would not
make the application independent. Task 3 starts local progress/configuration;
Tasks 8–17 move codec state; Task 22 removes residual adapters and verifies
sequential, interleaved and concurrent operation isolation.

## Task 1 completion

All inventoried source/interface records have migration tasks or the concrete
Ghidra/OS exceptions above. The saved source, binary, bundle, corpus and report
hashes match. Task 2 can now introduce typed options/errors against this baseline
without guessing defaults or preserving an unnecessary project C interface.

## Tasks 3–8 implementation

The core now owns progress controllers, byte/range coding, RLE payloads,
transforms, encryption streams and LZ78 dictionaries. The core crate still
forbids unsafe code. RLE/LZ78 archive creation receives typed options built from
that CLI invocation and passes a borrowed Rust payload to the old archive
writer. Their production encoders no longer allocate a second C output buffer.
The old allocating RLE adapter is test-only; the three old LZ78 modules and
internal LZ78 ABI entry points are gone.

The [remaining progress/configuration sites](rust-native-progress-adapters.json)
record each legacy location and its removal task. This is incremental migration,
not a claim that the complete CLI/engine can run concurrently.

| Remaining boundary | Removal task | Current contract |
| --- | --- | --- |
| `shared/progress.rs::LegacySink` and legacy callback registration | 21–22 | Snapshot the renderer endpoint for an owned controller; the renderer and old codecs still require exclusive engine access |
| `encoders/dispatch.rs` dictionary/multimedia globals | 9, 12, 15, 19 | Used by unmigrated LZP/ALZ/PPM paths; migrated RLE/LZ78 use explicit options |
| `shared/rangecoder.rs`, `shared/types.rs::uha_rcw` | 9, 12, 15 | Owned core writer, temporary pointer/count views for old models; final output copied only at their existing C-allocation boundary |
| ALZ `s_pass_writer` | 10–12 | Replaces the old cached raw allocation with an owned writer; remains in the old ALZ global state until its ownership migration |
| Inline old decoder range arithmetic / `uha_reader` views | 9, 11, 14, 16–17 | Initialization uses checked `ByteReader`; later model-specific decoding still migrates with its owner. The new full `RangeDecoder` is available and vector-tested |
| `encoders/dispatch.rs::encode_owned` archive/member pointers | 19 | Owns collected/transformed input and compressed output; only final archive assembly retains the old allocation contract |
| `decoders/dispatch.rs::decode_owned` | 18 | Converts validated input to a slice and malloc output to `MaybeUninit<u8>`; never fabricates initialized bytes before decoding |
| `shared/codecs.rs` raw CRC/RLE decode bridges | 16, 18–23 | Legacy 0.4/archive callers remain private adapters; migrated payload dispatch and crypto use core slices directly |
| `shared/filter.rs` | 21–23 | Small self-test bridges; production filter dispatch uses fallible safe core transforms directly |
| `shared/crypto.rs` | 18–19, 23 | Validates section ranges, preserves section resets and header layering. Existing `uha_decrypt` symbol remains solely for the metadata C harness |
| C metadata harnesses and test-only CRC/RLE ABI hooks | 23 | Progress and LZ78 assertions now run in Rust; metadata tests remain until their owning archive/OS work migrates |

Safe LZ78 instances reset semantic state between calls while retaining capacity.
Their dictionaries keep 16-bit indices (six-byte entries), so moving ownership
does not widen the dictionary or change wire code assignment. Independent core
instances and progress sinks are covered by isolation/concurrency tests.

Filter/crypto storage and computation are safe Rust. Legacy 0.4 header encryption
still applies when its data-encryption bit is set; each section starts a fresh
stream, and protected header sections apply both user and default keys. The
metadata extension retains its core-CRC-derived password prefix. This work does
not change the cipher, archive format, or compression ratio.

## Task 10 checkpoint: ALZ models and storage

Core now owns `AlzState`, `DeltaArena`, `LiteralArena`, `ArenaStorage` and four
auxiliary value-model layouts. Ten immutable tables replace the former ALZ
runtime-generated/mutable table storage. Production translated callers use
these models and retain their arrays through explicit Rust owners; arena
construction failures preserve prior values and clean up partial construction.

The raw-pointer adapters and cached owners in engine `shared/alz/storage.rs`,
`arena2d.rs`, `arena_c4.rs`, `state.rs`, `tables.rs`, `selector.rs`,
`parse_score.rs`, `literal_cost.rs`, `literal_prepass.rs`, `literal_live.rs` and
`encoders/alz.rs` are temporary boundaries, removed with Tasks 11–12. Existing
`g_a3_*` diagnostic counters remain in the engine through Task 12. This is not
whole-engine reentrancy: the current single-operation caller contract remains.

Validation: [Task 10 acceptance](../validation/rust-native-task-10.md). Task 9
implementation and its existing evidence were preserved during this resume.

## Tasks 11–12 checkpoint: ALZ production migration

The safe core now owns ALZ decoding, encoding, tree search, parser and live block scoring. The engine shared/ALZ modules and encoder are removed. Its private archive allocation bridge remains until Tasks 18–19; progress renderer ownership remains until Task 21. Inactive multipass/debug experiments are not production options. Earlier inventory rows describe the original snapshot.

Acceptance: [Task 11](../validation/rust-native-task-11.md), [Task 12](../validation/rust-native-task-12.md).
