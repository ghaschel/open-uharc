use std::{
    collections::{BTreeMap, BTreeSet},
    ffi::OsString,
    path::{Path, PathBuf},
    time::Duration,
};
use uharc_dev::{Result, audit, benchmark, fixtures, package, parity};
fn usage() {
    println!(
        "uharc-dev audit --baseline DIR --index FILE\nuharc-dev fixtures --manifest FILE [--root DIR]\nuharc-dev parity --binary FILE --report NEW_FILE [--root DIR] [--case GLOB ...] [--timeout SECONDS] [--keep-all]\n  frozen:   --baseline DIR --index FILE\n  external: --manifest FILE --original FILE [--runner FILE]\nuharc-dev benchmark --baseline-binary FILE --binary FILE --corpus DIR --output NEW_DIR [--repetitions 6] [--case GLOB ...]\n\nReports never overwrite existing runs. Only creation fields normalize.\nuharc-dev package --output NEW_DIR [--binary FILE] [--target TRIPLE] [--version 0.6b.1] [--deb-depends FIELD]\nUse parity --full-path with the external original for platform-specific path compatibility."
    );
}
fn main() {
    match run() {
        Ok(passed) => {
            if !passed {
                std::process::exit(1);
            }
        }
        Err(e) => {
            eprintln!("uharc-dev: {e}");
            std::process::exit(2);
        }
    }
}
fn run() -> Result<bool> {
    let mut args = std::env::args_os().skip(1);
    let Some(command) = args.next() else {
        usage();
        return Ok(true);
    };
    if command == "--help" || command == "help" {
        usage();
        return Ok(true);
    }
    let mut values: BTreeMap<String, OsString> = BTreeMap::new();
    let mut flags = BTreeSet::new();
    let mut patterns = Vec::new();
    while let Some(key) = args.next() {
        let key = key.into_string().map_err(|_| "invalid option name")?;
        if key == "--keep-all" || key == "--full-path" {
            if !flags.insert(key) {
                return Err("duplicate flag".into());
            }
            continue;
        }
        if ![
            "--root",
            "--baseline",
            "--index",
            "--manifest",
            "--binary",
            "--original",
            "--runner",
            "--report",
            "--case",
            "--timeout",
            "--baseline-binary",
            "--corpus",
            "--output",
            "--repetitions",
            "--target",
            "--version",
            "--deb-depends",
        ]
        .contains(&key.as_str())
        {
            return Err(format!("unknown option: {key}").into());
        }
        let value = args.next().ok_or("missing option value")?;
        if key == "--case" {
            patterns.push(
                value
                    .into_string()
                    .map_err(|_| "case selector must be UTF-8")?,
            );
        } else if values.insert(key, value).is_some() {
            return Err("duplicate option".into());
        }
    }
    let required = |key: &str| -> Result<PathBuf> {
        values
            .get(key)
            .map(PathBuf::from)
            .ok_or_else(|| format!("missing {key}").into())
    };
    let root = values
        .get("--root")
        .map(PathBuf::from)
        .unwrap_or_else(|| Path::new(env!("CARGO_MANIFEST_DIR")).join("../.."))
        .canonicalize()?;
    match command.to_str() {
        Some("package") => {
            let string = |key: &str| -> Result<Option<String>> {
                values
                    .get(key)
                    .map(|v| {
                        v.to_str()
                            .map(str::to_owned)
                            .ok_or_else(|| "expected UTF-8 option value".into())
                    })
                    .transpose()
            };
            package::run(&package::Options {
                root,
                binary: values.get("--binary").map(PathBuf::from),
                target: string("--target")?,
                version: string("--version")?.unwrap_or_else(|| "0.6b.1".into()),
                output: required("--output")?,
                deb_depends: string("--deb-depends")?,
            })
        }
        Some("benchmark") => {
            let repetitions = values
                .get("--repetitions")
                .map(|v| {
                    v.to_str()
                        .ok_or("invalid repetitions")?
                        .parse::<usize>()
                        .map_err(|_| "invalid repetitions")
                })
                .transpose()?
                .unwrap_or(6);
            benchmark::run(&benchmark::Options {
                baseline: required("--baseline-binary")?,
                candidate: required("--binary")?,
                corpus: required("--corpus")?.canonicalize()?,
                output: required("--output")?,
                repetitions,
                patterns,
                timeout: Duration::from_secs(900),
            })
        }
        Some("audit") => {
            let index = audit::verify(&required("--baseline")?, &required("--index")?)?;
            println!(
                "Verified {} frozen artifacts and {} reference cases",
                index["files"].as_object().ok_or("missing files")?.len(),
                index["exact_cases"]
            );
            Ok(true)
        }
        Some("fixtures") => {
            let count = fixtures::prepare(&root, &required("--manifest")?)?;
            println!("Verified {count} pinned inputs");
            Ok(true)
        }
        Some("parity") => {
            let seconds = values
                .get("--timeout")
                .map(|s| {
                    s.to_str()
                        .ok_or("invalid timeout")?
                        .parse::<f64>()
                        .map_err(|_| "invalid timeout")
                })
                .transpose()?
                .unwrap_or(900.0);
            if !seconds.is_finite() || seconds <= 0.0 {
                return Err("timeout must be positive and finite".into());
            }
            let absolute = |key: &str| -> Result<Option<PathBuf>> {
                values
                    .get(key)
                    .map(|p| PathBuf::from(p).canonicalize().map_err(Into::into))
                    .transpose()
            };
            let baseline = absolute("--baseline")?;
            let index = absolute("--index")?;
            let original = absolute("--original")?;
            let runner = absolute("--runner")?;
            let manifest = absolute("--manifest")?;
            if baseline.is_some() != index.is_some()
                || baseline.is_some() == original.is_some()
                || runner.is_some() && original.is_none()
            {
                return Err(
                    "choose frozen --baseline/--index OR external --manifest/--original [--runner]"
                        .into(),
                );
            }
            parity::run(&parity::Options {
                root,
                binary: required("--binary")?.canonicalize()?,
                baseline,
                index,
                manifest,
                original,
                runner,
                report: required("--report")?,
                patterns,
                timeout: Duration::try_from_secs_f64(seconds)?,
                keep_all: flags.contains("--keep-all"),
                full_path: flags.contains("--full-path"),
            })
        }
        _ => Err("unknown command; use --help".into()),
    }
}
