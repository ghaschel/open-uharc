# Directory metadata correction

The native writer could produce archives whose file contents and metadata
checksums were valid but whose file table could not be decoded correctly.

The directory count occupies two bytes in UHARC 0.6. The old native writer
stored only its low byte, so 1,815 per-member directory entries were advertised
as 23. The reader then interpreted the remaining directory strings as file
names. A separate mismatch arose when input members were sorted: directory
indices referred to command-line ranks rather than the stored directory table.

The writer now:

- Writes both bytes of the directory count and directory indices.
- Preserves CLI source-search directory entries in discovery order and carries
  each member's search index through payload sorting. Explicit file arguments
  get separate entries; wildcard searches share entries within each directory.
  Recursive searches retain their root entry, even when it has no direct files.
- Uses backslashes in stored directory strings so original Windows UHARC can
  create the directory tree during extraction.
- Stores empty search-group entries in default pathless mode; `-p-` shares one
  empty entry. API callers without collection provenance retain a compact
  directory table. CLI searches exceeding 65,535 entries also use that fallback
  where representable, without claiming original byte identity for such cases.
- Rejects unrepresentable directory counts, single-byte string lengths,
  24-bit metadata lengths and file counts, and 32-bit total input sizes.

This changes metadata written for new archives. It does not repair existing
archives or change compressed payload bytes.

The original count/index repair first deduplicated directory strings. That
produced valid archives but differed from original UHARC's source-search layout.
The 2026-11-19 [parity correction](validation/original-parity-container-fixes.md)
retains the count/index fix while matching the tested original grouping rules.
Five pinned original archives cover empty input and explicit, wildcard,
recursive and reversed directory searches.

## Validation

The original C regression run passed 15 cases: 14 CLI scenarios, each checked
and extracted by both native and original UHARC, plus direct writer API limits.
The maintained Rust regression checks directory boundaries and the 1,815-member
bundle through the writer and CLI:

```sh
cargo test --locked -p uharc-cli --test directory_limits
```

The historical CLI cases cover 255, 256, and 257 directories; flat/default archives; sorted
members with repeated basenames, empty files, nested directories, and root
files; all explicit path modes; and 300 members sharing one directory.
A synthetic 1,815-file tree in 19 directories also passes with the reported
`-ph+ -d2 -ed+ -pf -r+ -m3 -mm+ -md+ -md32768 -b32768` options.
Full paths are extracted below the requested target directory. The shared-parent
explicit-file case has 300 search entries; the recursive bundle case has 20
(one root plus 19 subdirectories). The mixed seven-file cases have seven entries.

API checks accept 65,535 distinct directories, reject 65,536, accept 65,536
members sharing one directory, and check string and metadata field limits.

A historical comparison against `build/refactor-baseline/uharc` covered all
eight codec modes (`m0`, `mr`, `mw`, `mz`, `mx`, `m1`, `m2`, and `m3`) with
default, `-p-`, `-pr`, `-pf`, and `-pe` paths. All 40 cases preserved exact
payload bytes. Small default and `-p-` archives also preserved their metadata
bytes. No user archives or application bundles were modified.
