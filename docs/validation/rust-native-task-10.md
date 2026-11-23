# Task 10: owned ALZ state and arena storage

Completed on 2026-11-20 in `.worktrees/rust`, branch `rust/migration`.
This resumes the partially implemented state/table migration and completes
Task 10 without starting the decoder and parser migrations in Tasks 11–12.
Existing work from earlier tasks is preserved. No Git metadata was written.

## Implementation

- `uharc-core::shared::alz` owns the state, delta scorer, literal scorer,
  four auxiliary value-model layouts, and ten immutable reference tables.
  Core retains `#![forbid(unsafe_code)]`.
- `ArenaStorage` provides fallible contiguous storage with checked index access.
  Growth cannot coexist with borrowed model references. Failed construction
  drops partially constructed models and preserves existing model values.
- Delta snapshots contain independent values. Literal rows and seed banks belong
  to their arena instance; reset retains storage but clears learned state.
- The translated callers execute the safe core scorer operations. Their former
  arena malloc/calloc sites now use explicit Rust owners, including carry state,
  literal prepasses, snapshots and retained caches. Carry objects are initialized
  as Rust values; byte-zeroing an object containing a Vec was removed.
- Preserved recency order, WORD counters, DWORD budgets, special seed updates,
  Fenwick updates, rescale thresholds, and pre-learning cost calculations.
  Review caught and fixed a DWORD-to-WORD truncation in budget rearming; its
  regression failed before the correction and now passes.

## Verification

| Check | Result |
| --- | --- |
| Core ALZ state tests, debug and release | 9 passed in each configuration |
| Focused engine tests | 4 passed, including the existing multimedia histogram fallback and snapshot/restore regression |
| Reference model events | 12,320 passed: 80 probability vectors, 2,000 total vectors, 4,096 literal events, 6,144 master events |
| Frozen ALZ archives | 168/168 normalized byte comparisons passed; both frozen and candidate archives tested/extracted to expected file hashes |
| Workspace/all-target host compilation and release CLI build | Passed on macOS ARM64 |
| ALZ formatting and Git whitespace checks | Passed |
| Immutable tables | All 20,333 entries agree with their pre-migration references |
| Clippy | No diagnostics in Task 10 files; six existing LZP style warnings remain |

The archive selection covers ALZ levels 1–3, dictionary choices, solid members,
empty files, encryption combinations, buffer boundaries, multimedia inputs, x86
filter cases, and `corpus/samba-prefix-7000000`. It does not rerun unrelated codec
or filesystem suites or the full 731-case acceptance. The scope follows the
user's impact-based verification policy: state/model ownership can affect ALZ
bytes and extraction, so those paths receive targeted replay. No performance
benchmark ran; no speed or memory improvement is claimed. Other platforms were
not executed during this task.

Strict `cargo clippy -p uharc-core --all-targets -- -D warnings` initially failed.
After correcting the ALZ diagnostics, ordinary all-target Clippy reports only
six pre-existing LZP warnings: two `collapsible_if` and four
`manual_isolate_lowest_one`, in `encoders/lzp.rs`, `decoders/lzp.rs`, and
`shared/lzp/model.rs`. Those files were left unchanged. This is not a claim of a
workspace-wide warning-free Clippy gate.

## Temporary boundaries

Task 10 does not make the complete engine reentrant. The core state and arenas
are independent; the translated engine still has its existing single-operation
contract. Its borrowed-pointer wrappers, numeric error adapters, progress state
and retained scratch caches are tracked for Tasks 11–12 and 22.

| Boundary | Removal task |
| --- | --- |
| `engine/shared/alz/state.rs` and `tables.rs` names used by translated callers | 11–12 |
| `engine/shared/alz/arena2d.rs` and `arena_c4.rs` borrowed-pointer wrappers | 12 |
| `engine/shared/alz/storage.rs` raw views, carry state and literal live state | 12 |
| Retained arena owners in `selector`, `parse_score`, `literal_cost`, `literal_prepass`, `literal_live` and `encoders/alz` | 12 |
| Existing arena diagnostic globals (`g_a3_*`) | 12 |
| Pointer-bearing decoder/output models | 11–12 |

The old pointer views borrow initialized storage; owners must not grow or clear
while a view is used. Decoder state and immutable tables already execute from
core through their aliases. Moving the remaining algorithm control flow into
owned codec instances is the next phase.

See [machine-readable evidence](rust-native-task-10.json) for commands, hashes,
case results and the exact source snapshot. No historical baseline evidence was
rewritten.
