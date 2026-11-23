# Original container regression fixtures

These five archives were generated and integrity-tested with original UHARC
0.6b through the installed Wibo/Rosetta runner on macOS, on 2026-11-19. They are
small regression inputs, not historical executables or disposable test builds.

`manifest.json` records exact source contents, source argument order, options,
fixed Unix mtime, UTC timezone, each archive's SHA-256 and the original/runner
SHA-256s. Source files use mode `0644`. The original receives Windows separators
for explicit nested arguments. Output archives are outside the input tree.

| Fixture | Behavior retained |
| --- | --- |
| `empty.uha` | Canonical zero-byte stream descriptor, shared by all eight modes |
| `nested-explicit.uha` | Three explicit file arguments create three directory entries, including a repeated parent |
| `nested-wildcards.uha` | Two wildcard searches share directory entries within each search |
| `nested-recursive.uha` | Recursive search retains its unused root directory entry before the two subdirectories |
| `nested-reversed.uha` | Source directory order is retained when payload/member sorting changes file order |

`cargo test --locked -p uharc-cli --test reference_fixtures` reconstructs these
inputs and compares the
complete native archive after normalizing only archive creation time and its
dependent header checksum. It also extracts every archive and checks paths and
contents. The original-generated empty fixture is compared against all eight
native modes. No external original binary is required for ordinary regression
tests. Regeneration requires the pinned tools and should be reviewed as a
reference change, not performed automatically when a test fails.
