# ALZ state and arena reference vectors

These fixtures are inputs to `cargo test -p uharc-core --test alz_state`.
Normal tests read these files directly and do not compile C or run a reference
executable. Expected results are never generated from the candidate model.

| File | Rows | Provenance and coverage |
| --- | ---: | --- |
| `arena2d-score.tsv` | 80 | Existing original-UHARC `image.raw` vectors from `src/alz_arena2d_vecs.inc`: row, delta, probability before update, total before update |
| `arena2d-total.tsv` | 2,000 | Existing `src/alz_arena2d_total_vecs.inc`: row, delta, total before update; includes rescaling |
| `literal-events.tsv` | 4,096 | Frozen pre-Task-10 Rust literal scorer: row, symbol, escape flag, escape symbol, special flag, cost, hot/cold/commit/seed/special-seed counters after the event |
| `master-events.tsv` | 6,144 | Frozen pre-Task-10 Rust delta scorer: aging mode, row, symbol, frequency, total, counter, aging budget and master total after the event |

The last two fixtures are differential evidence against the accepted translated
implementation, not additional original-executable observations. Their source
hashes, fixture hashes and generation procedure are recorded in
[`rust-native-task-10.json`](../../../../docs/validation/rust-native-task-10.json).

Literal sequence: `i = 0..4096`; row is 0 for `i < 1024`, otherwise `i % 5`;
symbol is `i % 256` when `i % 7 == 0`, otherwise 7; escape symbol is
`(i * 17) % 256`, escape is enabled when `i % 3 == 0`, and special is set when
`i % 19 == 0`. Prediction and event cost must agree before learning.

Master sequence: restart at increment 32 for each aging mode 0, 1 and 2;
`i = 0..2048`; row is 0 for `i < 512`, otherwise `i % 3`; symbol is `i % 256`
when `i % 5 == 0`, otherwise 7. Record the post-learning fields after every event.
The reference uses its original runtime table generator, not the candidate's
immutable arrays. The reference harness is retained under the ignored
`build/parity/rust-native-task-10/reference/` checkpoint.
