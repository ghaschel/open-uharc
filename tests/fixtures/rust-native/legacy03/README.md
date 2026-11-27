# Original UHA03 interoperability fixtures

`archives/manifest.json` pins 68 original archives, sizes, SHA-256 hashes and
expected member hashes from the independent C reference. Archives come from
`seb3773/uharc` commit `dde87c26501855069580ea44359b00519f9e4eaf`, `corpus/archives_03`.
The reference identity and build command are recorded in the manifest.

All 68 archives are listed, tested and extracted by Rust, including the ten PPM
archives (methods 22–35) implemented and validated in task 13a.
Method 80 STORE alias and SFX wrapping are synthetic compatibility checks,
not original-file coverage. Methods 78/79 lack independent valid fixtures.

See `docs/validation/codec-performance-13a.md` for PPM acceptance and
`docs/validation/codec-performance-15.md` for final coverage and remaining limits.
