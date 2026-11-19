# Supporting tools

| Location | Purpose |
| --- | --- |
| `ghidra/ExportUharc.java` | Exports analyzed C/header files and a function index from Ghidra |
| `ghidra/ApplyFunctionNames.java` | Applies the reviewed address/name map and evidence comments; verifies program memory is unchanged |
| `ghidra/organize_exports.py` | Validates complete function-map coverage and splits a named export into responsibility modules |
| `build/Makefile.portable` | Upstream GCC/Linux and MinGW/Windows build rules, included by root `Makefile` outside macOS |
| `build/build-linux.sh` | Upstream Linux build wrapper; requires GNU tools such as `nproc` |
| `packaging/build_deb.sh` | Optional Debian package builder; requires Linux packaging tools |
| `packaging/build_dist.sh` | Optional upstream Linux/Windows release packaging |

For ordinary Apple Silicon development, use `make`, `make test`, and
`make sanitize` at the repository root. These helpers are not runtime
dependencies. Packaging scripts retain upstream metadata and should be reviewed
before publishing this project's own releases.
