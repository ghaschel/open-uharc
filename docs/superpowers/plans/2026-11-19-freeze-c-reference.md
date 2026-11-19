# Complete parity steps 3–6 and freeze C

Spec: `docs/original-compression-parity.md`. User authorized all remaining
parity steps together; Rust implementation remains the following milestone.

## Scope and decisions

- Work in the existing authorized workspace. Root Git attachment is still
  pending; use content hashes and a reproducible source/binary snapshot, without
  inventing a commit or touching the parent repository.
- Preserve the passing 374-case report as historical evidence. New harness
  changes require focused regression tests and fresh final reports.
- macOS ARM64 only. Keep literal-dot collection behavior and metadata extensions
  separate from original-format parity. Never normalize payloads or name tables.
- Download the independent Silesia corpus from its university publisher. Pin
  download and member hashes, verify published sizes/MD5s, and keep third-party
  corpus bytes out of Git. Retain source provenance and reproducible fetching.
- Retain original-generated reference archives in ignored baseline storage;
  check in compact fixtures and reports. No historical executable is bundled.

## Tasks

- [x] 3: Extend manifest/harness coverage to CLI selection, lists/exclusions and
  remaining option interactions. Test false-positive/unsafe manifest rejection.
  Diagnose differences and retain original fixtures before fixes.
- [x] 4: Add pinned independent real inputs, additional boundary/media/solid
  cases tied to codec constants, and run exact comparisons plus cross-decoding.
- [x] 5: Resolve failures, run the complete final manifests, regular macOS and
  ASan/UBSan suites, metadata and malformed-input checks. Obtain a fresh review
  and fix important findings with reproducing tests.
- [x] 6: Freeze validated source, binary, fixtures, manifests, toolchain/options,
  reports and normalization rules. Provide a verifier and replay instructions.
  Validate a clean rebuild and baseline integrity before declaring readiness.

## Review focus

Selection expectations must be independent of encoders; no excluded member may
silently vanish from verification. Original repeatability and all four decoding
directions must pass. Corpus input pinning must fail on changed bytes, unsafe ZIP
members or partial downloads. Baseline identity must include the actual tested
files and distinguish build identity from a Git revision. No existing report may
be rewritten to conceal failure. Avoid universal correctness or speed claims.

## Execution ledger

2026-11-19: Read saved implementation order and current evidence. Downloading
Silesia; source snapshot captured in `build/parity/pre-freeze-source.tar.gz` for
review. Pre-flight: harness consumes manifests; freeze consumes reports and
source hashes, so finalize harness before final matrix runs and freeze last.

Gate expansion: implemented 220 selection/list/exclusion/path/empty-directory,
entry-count, buffer-boundary and media cases, plus a separately reported 16-case
full-path interoperability matrix (Windows drive prefixes are real differences).
Pinned and fetched all 12 Silesia members (211,938,580 bytes); full corpus probe
runs 112 cases including solid and already-compressed inputs. Added strict ZIP
and selection-manifest validation tests. The original treats a literal directory
argument differently; keep native directory arguments as a documented extension.

Reproduced and corrected explicit-file `-pe` stripping, excluded-directory
searches, `-ed-` empty-directory retention and legacy directory extraction.
Saved six original CLI/PPM fixtures. Full regular regression suite passed after
these changes and the PPM symbol-clock correction (log in /tmp).

The independent corpus found a full Mozilla PPM mismatch. Reduced prefixes
identified signed-byte delta truncation in the family cost estimator. Further
16 slices exposed ten tail-selection differences and one real cross-decoding
failure. Native and original probability tables/predictors matched at the first
bad symbol; instrumented original state proved that native initial ring offsets
failed to seed three last-symbol predictor banks. Initializing those offsets
restored all 64 decoding directions and exact parity for that failing slice.
Tail traces then proved the initial block-length scan used the wrong lookahead
origin and discarded statistics needed by a final 256-byte scan. The corrected
scan matches original histogram state and fixes the first tail witness.

Investigation continues: do not freeze or claim completion while these failures
remain. Historical probe reports retain their failures and build identities.
Temporary instrumented executables and logs are under /tmp, never baseline
artifacts. Original unmodified executable remains the comparison oracle.

Further PPM results: all 16 reduced slices and then all 20 prefix/slice witnesses
passed (80 decoding checks). All 54 PPM cases of the earlier expanded manifest
also passed after the first corrections. Full Mozilla exposed additional real
paths: stereo family choice needs even/odd channel histograms, not separate
lookahead/body totals. A deterministic 16 KiB generated witness failed before
and passed after; retained it as a seventh compact original fixture.

Family-cost simulations now reuse the actual multimedia predictor routines on
private copies and continue a live family instead of always resetting it. This
removes the duplicate predictor implementation (including its signed-delta
bug). The complete mixed Silesia solid archive now matches the original and
extracts correctly. Full Mozilla still differs after compressed offset 4,258,911.
At raw position 8,458,732, native live histogram/recency arrays exactly equal the
instrumented original, while the raw-prefix replay used by the cost estimator
has different counters. Replaced that estimated seed with the actual model and
its dictionary mask; validation is running. No baseline has been frozen.

Added strict freeze validation and artifact verification (3 passing unit tests),
a baseline replay tool for future Rust candidates, a predictor-bank C regression,
and bounded truncation/payload-damage checks across eight modes. The updated
regular suite passed before the distance-model change. Final sanitizers, full
fresh gate reports, clean rebuild, independent review and freeze remain pending.
The long initial 112-case probe stopped at 105 cases when execution was
interrupted; preserve that report as incomplete. Do not count it as a final run.

The distance-model fix passes full Mozilla and all 54 expanded PPM cases
(216/216 cross-decoding checks). The final fresh-context review is now in
progress. Preparing full fresh matrices, sanitizers and a clean reproducible
rebuild; no completion claim or baseline exists yet.

Final review: fresh reviewer identified eight actionable issues. Reproduced
hidden-name stripping, redundant-directory extraction, excluded-empty -ed+
behavior and POSIX directory modes with failing CLI checks. Nine additional
pinned original fixtures retained; fixes now pass all 16 collection fixtures
and six CLI regression methods. The legacy default now uses -ed- when metadata
is off, while metadata archives retain empty directories by default.

Final: fixed zero-distance neighbor fallback — focused dictionary-wrap state
test failed then passed for both 64 KiB and 128 KiB masks. No independent
archive mismatch was attributed specifically to this state bug.
Final: fixed evidence inventory, published-index verification and distinct
full-path directions/oracle identities — six freeze regression tests RED→GREEN.
Artifact copies now check prevalidated hashes; snapshot hashes derive from the
actual bytes written. The full test dependency inventory includes fixtures,
corpus archives/inputs and the Ghidra helper.

Bounded independent case execution added (default one, max eight). Three-worker
ordering/bounds regression RED→GREEN; 26 harness tests pass. Final corpus runs
will use three workers, each in separate directories/processes; timings from
these contended runs are not speed benchmarks.

Final: Ruling: native POSIX dotfiles retain the pre-existing DOS H mapping and
leading './' is canonicalized in relative names — these are explicitly limited
semantic fixture checks, not normalized archive matches — callers needing exact
Windows attributes/name spellings must use the declared legacy matrix scope.
Final: Ruling: overlapping selectors remain deduplicated by the native collector
where original UHARC may emit duplicate members — this predates this work and
the exact matrix uses unique members — duplicate-member CLI equivalence is not
claimed. Full-path Windows/POSIX spellings likewise retain a separate
interoperability contract.
Final: Ruling: the finite macOS gate and source/binary hashes define this C
reference — exhaustive correctness, speed claims, Windows/Linux execution and
Rust remain outside this milestone — later platform/input testing may reveal
additional defects. No minor review findings were deferred.

Full fresh matrices, updated sanitizer suite and clean-source full regression
run are next; baseline creation remains blocked on their actual results.

Updated full regular and ASan/UBSan suites passed after review fixes. Twenty
reduced PPM cases also passed with ASan/UBSan (80 cross-decoding checks). The
224-case gate passed (896 checks), and full-path interoperability passed 16/16
(64 checks; zero normalized name-table matches, as explicitly expected).

Clean snapshot full suite initially rejected fixture ownership inherited from
/tmp's wheel group. Corrected only the disposable test copy's ownership to the
invoking user/primary group, rebuilt every object with -B and passed the complete
suite. Binary SHA-256 is identical to the workspace build:
8284686069541141c9c2c61bb869e46b7ee017f7e0415fe5b17242834d69022e.
Source identity remains 84f8c72ea468fc3c98877332a4404eb7ad5918ed6ef36fe49fd6070e67635720.
Evidence saved in docs/validation/c-reference-checks.json. Expanded and corpus
matrices remain in progress; final freeze still waits for them.

Final expanded matrix passed 374/374 exact normalized archive comparisons and
1496/1496 decoding checks. Complete expanded/gate reports and all retained
original reference hashes pass the freeze validator. Only the full-size corpus
run remains before freeze and offline baseline replay.

Freeze blocked: final corpus silesia-samba-m3 has the same pre-existing payload
difference as the initial probe (the earlier summarized handoff incorrectly
listed only PPM failures). Original payload 4,002,303 bytes; native 4,002,143;
first mismatch at payload offset 2,063,487. All four decoding directions pass.
Other prior PPM corpus differences seen so far are fixed. Investigating ALZ -m3
with an instrumented copy under /tmp/uharc-alz-debug; canonical binary/source
remain unchanged while the full corpus run continues. No C baseline frozen.

ALZ cause identified: raw position 6,975,007, literal winner 2 fails the first
histogram gate; original 0x414099 branches to the fallback, chooses family 4
and emits selector 9. Native only entered that fallback for winners 0/3 and
emitted selector 2. Full-file decoder token traces locate this first difference.
A seven-million-byte prefix reproduces the exact mismatch and passes all four
decoding directions before/after; 21 smaller slices did not reproduce it.

Extracted the candidate-family decision into a small static helper, reproduced
the observed histogram state in tests/test_alz_state.c (assertion failed), then
corrected the fallback and passed the state regression. The candidate matches
the full Samba payload and the reduced prefix's complete normalized archive
(4/4 decoding checks). The initial direct full-file probe had different DOS
timestamp attributes because it omitted TZ=UTC; final harness runs control TZ.

The corpus manifest now has 133 cases, including the pinned Samba prefix.
Final verified-v2 source: 51bd49b71d0c6099403ff321023af013e454e8a832820b0368fa08255e4f0f8b.
Candidate binary: 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000
at /tmp/uharc-final-v2/uharc. Its full regular suite passed. Fresh full runs
use docs/validation/original-parity-verified-{expanded,gate,corpus,full-path}.json
and build/parity/verified-*-references (never overwrite the failed first run).
Expanded/gate use 2 workers, corpus 3. Sessions: expanded 79505, gate 7060,
corpus 45525, full-path 77126, sanitizer suite 79477, regular 32509, clean build
and full suite 13550. A 21-case sanitized corpus subset is also running.
The earlier 132-case corpus run (session 85759) still runs the unchanged
canonical binary; do NOT rebuild build/macos-arm64/uharc until it completes.
No freeze yet. After it finishes rebuild canonical, verify candidate identity,
collect v2 check logs, then freeze only the verified reports and replay offline.

Resumed after connection interruption. Verified-v2 expanded 374/374, gate 224/224,
full-path 16/16 (64 decoding checks), and 21 sanitized PPM/ALZ witnesses (84
decoding checks) completed with exit 0. Regular and strict ASan/UBSan full
suites completed with exit 0. Clean-copy extraction inherited wheel group even
after tar member metadata was adjusted; explicitly corrected the disposable
copy to the invoking primary group, then make -B -j8 test passed with exit 0.
Clean binary matches candidate 12e9b242... byte for byte. Verified evidence is
docs/validation/c-reference-checks-verified.json. Source identity unchanged.
Full corpus sessions survived interruption; final freeze still awaits all 133
verified corpus cases.

The older run also found silesia-zip-m1: selector 6 changed to 8 in the original
but 1 in the old native binary at raw byte 22,012,046. A focused offline replay
with the corrected v2 candidate now matches the full original normalized archive
and extracts both streams correctly (build/parity/zip-m1-candidate.json). This
is covered by the existing full corpus case; no new production change needed.
The complete final corpus run will still perform all four decoding directions.

Older 132-case corpus completed with four ALZ differences: Samba-m3
and ZIP-m1/m2/m3. ZIP mismatches start near compressed offset 21.8 MiB; the
ZIP-m1 trace identifies the selector transition at raw byte 22,012,046. Canonical build/macos-arm64/uharc was rebuilt only after that
run completed and now matches the validated v2 candidate SHA-256 12e9b242... .
Step 3 coverage is complete; steps 4–6 await the final full corpus and freeze.

Focused v2 offline comparisons also pass the full ZIP in m2 and m3: all three
ZIP ALZ archives match saved original normalized bytes and both streams decode
correctly. No further production edits were needed after the fallback fix.

Verified corpus checkpoint: full Mozilla/Ooffice/Reymont/Samba PPM cases and
Samba-m3 all pass normalized identity and every decoding direction. The original
132-case run's four failures stay preserved as historical evidence; the newer
133-case report is the prospective freeze input. Canonical build is now current.

A second environment/connection refresh lost the active process handles at
105/133 corpus cases. Preserved the exact report bytes as
docs/validation/original-parity-verified-corpus-checkpoint.json after validating
all 105 case results, source/binary/oracle identities and saved-reference hashes.
Started the remaining 28 cases with unchanged inputs and binaries in a fresh
report: original-parity-resumed-corpus-tail.json (4 workers). The wrapper records
actual process exit status. A one-off assembly script in build/parity validates
the disjoint prefix/tail, unchanged contract and all 133 results before writing
a NEW combined report with segment hashes and case IDs. The incomplete original
report remains unchanged; it will not be passed off as a completed run.

The resumed-report assembly guard was exercised before completion: it rejected
the unfinished tail and wrote no combined report. Final evidence remains blocked
on all cases and the actual successful process exit.

Resumed tail completed 28/28, 112/112 decoding checks, actual exit 0. The
identity-checked combined corpus report is complete: 133/133 exact normalized
matches, 532/532 decoding checks. Together with expanded/gate and separate
full-path cases: 731 exact cases and 2,988 decoding checks, all passing.
Step 4 and step 5 are complete. Created build/parity/c-reference-2026-11-19 and
docs/validation/c-reference-2026-11-19.json; freeze exited 0. Independent
verification against the published index validated all 741 artifacts, exit 0.
A 66-case offline replay is now checking the clean-rebuilt binary, including
all modes, passwords, exclusions, PPM witnesses/full files and the Samba prefix.
Step 6 remains open until replay and documentation finish.

Final acceptance: offline replay completed 66/66 with actual process exit 0.
The candidate clean-rebuilt binary and trusted baseline index hashes match the
frozen reference. Current source inventory and canonical binary still match
the published identities. Updated README, parity specification, roadmap, test
notes and C reference record; their relative links resolve. Step 6 complete.
All requested steps 3–6 are complete for the declared macOS ARM64 scope.
Rust implementation and native Windows/Linux execution remain subsequent work.
