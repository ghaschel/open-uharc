# Modern CLI release 0.2.0 — implementation checkpoint

Release is pending final local/native validation; no v0.2.0 tag yet.

Primary commands create/extract/list/verify normalize into existing operation
settings. Legacy a/m/x/e/l/t and their switches are preserved. Help, self-test,
version and README examples use readable names. Verify checks the whole archive;
modern selection arguments are rejected rather than silently ignored.

Thirteen focused modern tests pass, along with the existing process and command
suites. Coverage includes all eight methods versus normalized legacy archive
bytes, Unicode/leading-dash paths, native Unix byte parsing, environment precedence,
command scopes, overwrite/flatten, list files/exclusions, source removal and no-match
exit statuses. Existing full workspace validation passed 298 tests before final
review fixes; the final revised full run is still in progress. Seven Python release
helper tests pass. Format/diff checks pass.

Independent review found and resolved disabled-prefix reinterpretation with explicit
named filters, and public-release retries resetting Latest. A controlled disposable
fixture reproduced incorrect source selection before the fix. Named filters now
use typed selection inputs independently from positional legacy prefixes. Follow-up
review identified no-match status guards; all three now use shared selection
presence. Actual no-match list/extract cases pass with metadata on/off.

Local packaged smoke previously passed 173 commands across both interfaces, all
modes and metadata on/off. The final committed binary still needs native rebuilding.
Byte parity uses metadata off and normalizes only the creation timestamp and its
checksum; metadata-on archives capture live access times and are checked through
native round trips rather than serialized timestamp equality.

Evidence and failed attempts remain in build/windows-taxonomy-releases/ with
RESUME.md. General rust.yml remains disabled; only release Actions is enabled.
Final native runs, tag, public downloads and Homebrew evidence will be added after
those steps complete. Prior performance experiments are unchanged.
