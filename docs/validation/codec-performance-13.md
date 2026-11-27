# Performance task 13 — legacy version review

Date: 2026-11-25. The version/family review is complete, with a **known pending
UHA03 PPM implementation**. This is not complete legacy-format support.

Added bounded, owned Rust decoding for UHA02 and the non-PPM UHA03 families.
Retained existing UHA04 behavior. No performance-only production optimization
was accepted in this task; the new paths now have correctness and timing baselines.
No C linkage, dependency/build-flag changes, commits, pushes or Actions changes.

## Compatibility and evidence

| Version | Wire methods / reference entry | Rust result | Independent original-archive evidence |
| --- | --- | --- | --- |
| UHA02 | 0 STORE, 1 RLE, 2–7 LSB LZ78; `uha02_codec.c` | Supported | 8 STORE, 8 RLE, 8 LZ78 archives |
| UHA02 | 8–43 combined PPM/LZ, three settings; `uha02_dec3.c` | Supported; separate 16-bit arithmetic model | 24 archives, all three settings; executable/media/text/random/one-byte |
| UHA03 | 0 STORE, 1 RLE, 2–7 LSB LZ78; `uha03_codec.c` | Supported | 4 STORE, 3 RLE, 5 LZ78 archives |
| UHA03 | 8–21 LZP; `uha03_dec3.c` | Supported; separate range/model semantics | 10 archives |
| UHA03 | 22–35 PPM; `uha03_dec4_*.c` | **Payload unsupported; listing works** | 10 C-verified archives retained; Rust explicitly rejects test/extract without publishing files |
| UHA03 | 36–77 combined model, CLI calls it ALZ; `uha03_dec5.c` | Supported; distinct from UHA04 ALZ | 36 archives across three settings |
| UHA03 | 78/79 combined aliases, 80 STORE alias | Implemented; limited evidence | 80 has a synthetic descriptor check; no independent valid 78/79 archives, only bounded malformed-input checks |
| UHA04 | 0 STORE, 1 RLE, 2–7 LZ78, 8–23 LZP, 24–39 PPM, 40–87 ALZ | Existing support preserved | All 103 original archives, plus 78 independent raw basic/model witnesses |

The archive counts sum to **48 UHA02, 68 UHA03, 103 UHA04**. Rust verifies and
extracts all 48 UHA02, 58 UHA03 and 103 UHA04 archives to expected member paths
and SHA-256 hashes. All 116 new early-format archives are listed. The 10 unsupported
PPM payloads are asserted failures, never skipped or routed through UHA04.
Individual method ranges describe implementation dispatch, not coverage of every
possible order, dictionary, input or malformed stream.

| Container behavior | UHA02 | UHA03 | UHA04 regression |
| --- | --- | --- | --- |
| Header / tables | 48-byte header; full 32-bit header and combined table CRC; default-key cipher; original interleaved directory/size fields | 44-byte header; independent section CRCs; LZP names, LZ78 attributes | All retained archives pass |
| Member boundaries | Solid streams and per-member executable restoration | Solid LZP resets, combined streams and per-member external filters | Existing raw boundary/reset/concurrent checks pass |
| Transform evidence | Original EXE/MED archives, including E8/E9 and MZ/ZM | Multimedia combined-model archives, LZ78/LZP fax; PPM-dependent transforms remain pending | Executable, multimedia, fax and PPM cases retained |
| Passwords | Reference facade exposes no user-password mode; default cipher is for tables | Payload/header passwords checked, wrong password publishes no files | Password corpus retained |
| SFX | Synthetic MZ wrapper, invalid earlier header candidate | Same synthetic check | Existing archive-reader SFX coverage |
| Errors / ownership | Header every-byte corruption, all truncation points on a small archive, tables, upper CRC bits, limits, payload CRC, output canaries, concurrent jobs | Same plus STORE alias, unsupported PPM and decoder reuse after failure | Existing malformed/reset/isolation checks retained |

SFX tests validate archive discovery, not running an original executable stub.
No new legacy encoder or archive-byte format is introduced. Core decoders may
write partial caller output on error; the engine validates the complete payload
and member CRCs before publishing files.

## Independent sources and one C correction

Pinned seb3773 revision `dde87c26501855069580ea44359b00519f9e4eaf` supplies
reference semantics and the UHA03 corpus. Its README states MIT distribution and
credits roytam1 and Uwe Herklotz; attribution is retained in
[THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md). The separately built legacy
C executable is SHA-256 `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df`.
Sources are ignored research scratch, not restored as active build dependencies.

UHA02 archives and original source-file hashes are independently pinned to
roytam1 revision `adc1c2652f16ebcb913124388833a12533c910c2`.
Its `tools/gen02.py` records original UHARC02 generation and explicit member
lists. We did not run the original Windows executable locally.

Both inspected C facades read UHA02 directory indices as byte planes, although
the original data stores interleaved little-endian u16 indices. C silently moves
invalid indices to the root. The original inputs and generation lists establish
the correct paths in **12 EXE/MED archives**. Rust preserves those paths and
strict index checks. Manifests retain the differing C trees separately; content
hashes agree. The C executable was not patched. Timed `t` operations therefore
check content, while separate extraction tests establish path correctness.

The campaign's frozen C executable remains
`12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000`.
Probes confirm that it and the preceding Rust build reject UHA02/UHA03. New
versions have **no preceding-Rust speed baseline**; they use the separate legacy C.
UHA04 uses the frozen campaign C and preceding Rust `f21ef311…`.

## Ordinary release measurements

Median elapsed milliseconds, eight samples after one excluded warmup per binary.
`C Δ` is Rust elapsed time relative to the applicable C executable; negative is
less time. These are CLI **test** operations, including reading, header/table
work, decoding, transforms and CRC, without extraction filesystem writes.
Largest available archive per family; different rows have different workloads.

| Family | Output MiB | Rust ms | C ms | C Δ | Preceding Rust ms | Rust / C RSS MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 02-store | 1.673 | 6.99 | 6.99 | +0.1% | — | 5.8 / 5.5 |
| 02-combined1 | 1.673 | 43.37 | 34.16 | +27.0% | — | 6.9 / 6.4 |
| 02-combined2 | 1.673 | 42.50 | 33.27 | +27.7% | — | 6.9 / 6.4 |
| 02-combined3 | 1.673 | 40.90 | 31.88 | +28.3% | — | 6.9 / 6.3 |
| 02-rle | 1.673 | 6.42 | 6.56 | -2.2% | — | 5.8 / 5.5 |
| 02-lz78 | 1.673 | 16.98 | 19.22 | -11.7% | — | 5.5 / 5.2 |
| 03-combined2 | 0.235 | 8.89 | 13.16 | -32.5% | — | 6.0 / 5.3 |
| 03-lz78 | 0.979 | 7.97 | 8.19 | -2.6% | — | 6.0 / 5.2 |
| 03-ppm | 0.982 | unsupported | 381.81 | — | — | — / 24.7 |
| 03-lzp | 0.979 | 12.45 | 12.99 | -4.2% | — | 7.5 / 7.3 |
| 03-combined1 | 0.235 | 8.28 | 12.07 | -31.4% | — | 6.0 / 5.3 |
| 03-store | 0.095 | 3.20 | 2.95 | +8.5% | — | 6.0 / 5.2 |
| 03-combined3 | 0.235 | 5.97 | 6.41 | -6.8% | — | 6.0 / 5.3 |
| 03-rle | 0.095 | 3.16 | 2.90 | +8.8% | — | 5.9 / 5.1 |
| 04-alz2 | 1.204 | 74.81 | 90.58 | -17.4% | 75.28 | 8.9 / 9.5 |
| 04-alz3 | 1.233 | 61.78 | 68.93 | -10.4% | 61.54 | 8.9 / 9.5 |
| 04-lz78 | 1.785 | 16.99 | 19.32 | -12.1% | 17.01 | 8.3 / 9.4 |
| 04-ppm | 2.681 | 295.68 | 263.80 | +12.1% | 280.15 | 30.7 / 29.6 |
| 04-lzp | 1.785 | 98.54 | 119.75 | -17.7% | 100.44 | 12.5 / 11.7 |
| 04-store | 1.204 | 4.47 | 4.27 | +4.7% | 4.41 | 7.1 / 9.0 |
| 04-alz1 | 1.204 | 75.75 | 89.93 | -15.8% | 74.29 | 8.9 / 9.5 |
| 04-rle | 1.204 | 4.16 | 4.44 | -6.3% | 4.23 | 7.0 / 8.9 |

UHA04 PPM initially appeared 5.5% slower than preceding Rust, with substantial
sample variation. An additional independent eight-pair run measured **279.28 ms
Rust / 280.94 ms preceding Rust / 263.28 ms C**:
-0.59% versus preceding Rust and
+6.08% versus C. The initial regression did not
reproduce; both runs and all unfavorable samples remain in the evidence.

There is no all-model speedup claim. UHA02 combined decoding is slower than C
on this executable workload; tested UHA03 combined decoding is faster. Existing
UHA04 PPM remains slower than C in the repeat. STORE/RLE and several early-format
cases take only a few milliseconds and are too small for a robust codec-speed
claim; startup and scheduling are material. Peak RSS is per process, not live
model size. CPU and full per-child wall/RSS samples, workload paths and executable
identities are in the [raw evidence](codec-performance-13.json).

## Family profile and decisions

An isolated instrumented executable profiles all **21 supported version/family
rows**, then independently checks its extraction trees. One warmup plus three
passes; hot spans sampled every 1,024 calls. Spans are inclusive and overlap;
clock/counter overhead perturbs the decoder, so these are diagnostic observations,
not an additive CPU breakdown or normal-build timing.

| Family | Observation / outcome |
| --- | --- |
| UHA02 combined, all settings | Payload work dominates; executable setting1 has 566,452 literal decisions, 60,025 matches and 1,380,352 range thresholds. Next speed hypothesis: reduce bit-reader/model-update overhead while preserving exact arithmetic. No speculative rewrite retained. |
| UHA02 LZ78 | Shared bounded LSB decoder passes independent original outputs; phrase expansion dominates this workload. Keep current implementation. |
| UHA03 LZP | Version-specific match/literal/threshold counters establish a baseline; dictionary/model setup is small relative to its largest payload. Keep validated model. |
| UHA03 combined, all settings | Payload arithmetic, literal updates and matches dominate; 1 KiB and larger windows have different workloads. Keep validated model pending broader corpus measurements. |
| UHA03 PPM | No Rust function profile: implementation missing. C timing is a reference only. Port before optimizing. |
| UHA04 ALZ/LZP/LZ78 | Existing model paths unchanged; profiles remain payload-heavy and paired results give no reason for a speculative shared-model change. |
| UHA04 PPM | Setup/block rebuilding is a small fraction of the instrumented run; literal/match cascade is the relevant future target. Repeat rules out a confirmed new regression on this case. |
| STORE/RLE across versions | Very short payloads; header/table/CRC/process overhead matters. Need larger independently generated original-format workloads before retaining a speed change. |

## Validation and remaining work

- **200 workspace tests pass in debug and 200 in release**, including every
  available legacy archive, modern frozen codec/CLI fixtures, metadata, archive
  writes/reads and operation isolation. Formatting and Clippy with warnings
  denied pass.
- Full original corpus: **209 successful extraction trees**, plus **10 expected
  unsupported PPM failures**, in each build mode. All archived input hashes checked.
- 78 UHA04 raw witnesses remain covered. The separate external 731-case modern
  replay passed task12 and was not rerun; this step changes no encoder.
- All preceding Rust source hashes are preserved except the eight explicitly
  audited integration/options/visibility files. New core code remains safe Rust.
- No workflow, Cargo dependency, build-profile, reference-binary or git-history
  changes. Actions settings were not touched or dispatched.

Next compatibility work is the [UHA03 PPM port](legacy03-ppm-pending.md), with
original cases already pinned. It must complete before claiming full legacy
support. Obtain valid independent method78/79 fixtures and broader dictionary,
SFX and data workloads before expanding coverage claims. Performance-only
changes should then target measured model/reader costs, one change at a time.

Raw evidence embeds the reproducible runners, profile instrumentation, compiler,
source/build identities, corpus manifests, original generator, sample logs and
verification logs. Reference C is built from pinned upstream source without
patches; its build recipe is included. Timings never overlap builds, tests,
profiles or other controlled benchmarks.
