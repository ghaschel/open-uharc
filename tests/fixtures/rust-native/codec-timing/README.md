# Codec timing preparation witnesses

These two tiny archives are independent outputs of the immutable C executable
identified in `manifest.json`. Both contain `data.bin`, one byte `0xff`.

- `lz78.uha` uses default `-mw` options, including enabled multimedia filtering.
- `alz3-large.uha` uses `-m3 -md32768 -b32768`. The one-byte input naturally
  selects a small effective dictionary; this is a workload-routing/options test,
  not a 32-MiB memory or performance test. The real full Mozilla benchmark covers
  the large effective dictionary.

The timing example's tests arrange these under the appropriate benchmark input
folders, then verify preparation and both codec directions. Deliberately changed
input, archive, options, status and member coverage must fail. Other codecs use
existing independent raw payload fixtures and the frozen C RLE oracle.

The manifest retains the C executable/source identity, commands, input hash and
archive hashes. Creation timestamps are captured evidence; regenerating an
archive later may change its header timestamp and checksum. Expected files must
never be regenerated from the Rust candidate.
