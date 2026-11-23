# Rust-native primitive reference vectors

These bytes were produced from the accepted Rust translation of the C reference,
before replacing the corresponding modules in Tasks 3–8. They supplement the
independently original-verified archive corpus; they are not an independent
original-UHARC oracle. `manifest.json` pins the source and fixture hashes.

- `range-0.bin`: 8,192 single-symbol intervals, total 257, cumulative `(i*73)%257`.
- `range-1.bin`: 8,192 top-symbol intervals `[255,256)` with total 256,
  exercising carry and pending `0xff` bytes.
- `range-2.bin`: fixed-12-bit intervals, cumulative `(i*19)%4096`, frequency 1.
- `range-binary.bin`: 8,192 interleaved generic-binary, fixed-12 and adaptive
  binary intervals. Bits are `(i*73)%101 < 37`; splits are 113/257, 3001/4096,
  and adaptive (initially 2048), with shifts `1+i%12`. Generated from the
  preserved pre-redesign coder sources.
- `filter-0`: ELF x86 calls/jumps; `filter-1`: DOS MZ relocation transposition
  and executable addresses. The `-ppm` files include the PPM byte swap.
- `filter-2`: BMP; `filter-3`: mono 8-bit WAV; `filter-4`: stereo 16-bit WAV;
  `filter-5`: Creative Voice; `filter-6`: fax inverse permutation.
- `crypto`: 1,024 bytes, password bytes `70 ff 77`, version 6, flags 6.
  Payload `[0,256)`, CRC `[256,384)`, names `[384,512)`, attributes `[512,640)`.
  Header sections reset both user/default streams; remaining bytes are untouched.
- `metadata-crypto`: the same input/password with core CRC `0x1234abcd`,
  prefixed by ASCII `UHARC metadata v1 1234ABCD:` before key derivation.

Input bytes use seed `0x12345678`, updated with `seed*1664525+1013904223`
modulo 2^32; output each high byte. Transform inputs are 8,197 bytes (unaligned
endings), except the 513,216-byte fax input. Their complete input bytes are pinned,
so tests need no generator or compiler for the old implementation.

Core APIs receive password bytes explicitly. The current CLI adapter preserves
its NUL-terminated password convention at its boundary. Empty passwords are
rejected when a protected archive/metadata section requires one. Chunked cipher
updates continue one stream; archive sections always start separate streams.
