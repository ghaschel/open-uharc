# Reference corpus

- `input/`: original uncompressed test inputs.
- `archives/`: historical UHARC archives corresponding to those inputs.
- `archives/extra/`: additional upstream multi-file reference archives.

The tests depend on these fixtures. Keep their names and bytes stable; do not
treat `.uha` files here as leftover archives. Test scripts are in `tests/`.

Larger downloaded benchmark datasets belong under `bench/corpus/` or
`bench/ext_corpus/` and are excluded from Git. New focused LZ78 regression
fixtures live in `tests/fixtures/lz78/`.
