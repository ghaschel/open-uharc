//! Sequential alternating process measurements; verification is outside timing.
use crate::{
    Result, comparator, file_sha256, manifest,
    parity::{save_report, summarize_tree},
    process, sha256,
};
use serde_json::{Value, json};
use std::{
    fs,
    io::Read,
    path::{Path, PathBuf},
    process::Command,
    time::{Duration, UNIX_EPOCH},
};
#[cfg(unix)]
use std::{process::Stdio, time::Instant};
#[derive(Clone, Copy, Debug)]
pub struct Sample {
    pub wall_seconds: f64,
    pub cpu_seconds: f64,
    pub peak_rss_bytes: u64,
}
impl Sample {
    fn json(self) -> Value {
        json!({"wall_seconds":self.wall_seconds,"cpu_seconds":self.cpu_seconds,"peak_rss_bytes":self.peak_rss_bytes})
    }
}
pub struct Scheduled {
    pub binary: usize,
    pub warmup: bool,
    pub repetition: usize,
}
pub fn schedule(repetitions: usize, case: usize) -> Result<Vec<Scheduled>> {
    if repetitions < 2 || !repetitions.is_multiple_of(2) {
        return Err("use an even repetition count of at least two".into());
    }
    let mut output = Vec::new();
    for iteration in 0..=repetitions {
        let first = (iteration.saturating_sub(1) + case) % 2;
        for binary in [first, 1 - first] {
            output.push(Scheduled {
                binary,
                warmup: iteration == 0,
                repetition: iteration.saturating_sub(1),
            });
        }
    }
    Ok(output)
}
pub fn rss_bytes(value: i64, darwin: bool) -> Result<u64> {
    u64::try_from(value)?
        .checked_mul(if darwin { 1 } else { 1024 })
        .ok_or_else(|| "RSS byte count overflow".into())
}
pub fn summarize(samples: &[Sample]) -> Result<Value> {
    if samples.is_empty() {
        return Err("no measured samples".into());
    }
    let mut result = json!({});
    for (field, values) in [
        (
            "wall_seconds",
            samples.iter().map(|s| s.wall_seconds).collect::<Vec<_>>(),
        ),
        (
            "cpu_seconds",
            samples.iter().map(|s| s.cpu_seconds).collect(),
        ),
        (
            "peak_rss_bytes",
            samples.iter().map(|s| s.peak_rss_bytes as f64).collect(),
        ),
    ] {
        let mut values = values;
        if values.iter().any(|v| !v.is_finite() || *v < 0.0) {
            return Err("invalid measurement".into());
        }
        values.sort_by(f64::total_cmp);
        let n = values.len();
        let median = if n.is_multiple_of(2) {
            (values[n / 2 - 1] + values[n / 2]) / 2.0
        } else {
            values[n / 2]
        };
        result[field] = json!({"median":median,"min":values[0],"max":values[n-1]});
    }
    Ok(result)
}
#[cfg(unix)]
pub fn measure(command: &mut Command, log: &Path, timeout: Duration) -> Result<Sample> {
    let output = fs::File::create(log)?;
    crate::platform::isolate(command);
    command
        .stdin(Stdio::null())
        .stdout(output.try_clone()?)
        .stderr(output);
    let start = Instant::now();
    let mut child = command.spawn()?;
    let pid = child.id();
    let (send, receive) = std::sync::mpsc::channel();
    let waiter = std::thread::spawn(move || {
        let usage = crate::platform::wait_usage(pid);
        let elapsed = start.elapsed().as_secs_f64();
        let _ = send.send((usage, elapsed));
    });
    let (usage, wall) = match receive.recv_timeout(timeout) {
        Ok(result) => result,
        Err(_) => {
            crate::platform::terminate(&mut child);
            let _ = receive.recv_timeout(Duration::from_secs(5));
            let _ = waiter.join();
            return Err("benchmark child timed out".into());
        }
    };
    waiter.join().map_err(|_| "resource waiter panicked")?;
    let (status, cpu, rss) = usage?;
    // The wait4 waiter reaps the child; std Child deliberately does not wait twice.
    if !status.success() {
        return Err(format!(
            "benchmark child failed: {status}; {}",
            String::from_utf8_lossy(&fs::read(log)?)
        )
        .into());
    }
    Ok(Sample {
        wall_seconds: wall,
        cpu_seconds: cpu,
        peak_rss_bytes: rss_bytes(rss, cfg!(target_os = "macos"))?,
    })
}
#[cfg(not(unix))]
pub fn measure(_: &mut Command, _: &Path, _: Duration) -> Result<Sample> {
    Err("per-child CPU/RSS benchmarking currently requires macOS or Linux".into())
}
pub struct Options {
    pub baseline: PathBuf,
    pub candidate: PathBuf,
    pub corpus: PathBuf,
    pub output: PathBuf,
    pub repetitions: usize,
    pub patterns: Vec<String>,
    pub timeout: Duration,
}
const SILESIA: [&str; 12] = [
    "dickens", "mozilla", "mr", "nci", "ooffice", "osdb", "reymont", "samba", "sao", "webster",
    "x-ray", "xml",
];
pub fn run(options: &Options) -> Result<bool> {
    schedule(options.repetitions, 0)?;
    if options.output.exists() {
        return Err("choose a new benchmark output directory".into());
    }
    let bins = [
        options.baseline.canonicalize()?,
        options.candidate.canonicalize()?,
    ];
    let keys = ["baseline", "candidate"];
    let identities: Vec<_> = bins
        .iter()
        .map(|p| Ok(json!({"path":p,"bytes":fs::metadata(p)?.len(),"sha256":file_sha256(p)?})))
        .collect::<Result<_>>()?;
    let names = [
        "m0",
        "mr",
        "mw",
        "mz",
        "mx",
        "m1",
        "m2",
        "m3",
        "m3-32m-mozilla",
    ];
    for pattern in &options.patterns {
        if !names.iter().any(|n| manifest::matches(pattern, n)) {
            return Err(format!("unmatched benchmark case: {pattern}").into());
        }
    }
    fs::create_dir_all(&options.output)?;
    let output = options.output.canonicalize()?;
    let mixed = output.join("inputs/mixed-12m");
    let large = output.join("inputs/mozilla-full");
    fs::create_dir_all(&mixed)?;
    fs::create_dir(&large)?;
    let mut source_hashes = json!({});
    for name in SILESIA {
        let source = options.corpus.join(name);
        source_hashes[name] =
            json!({"bytes":fs::metadata(&source)?.len(),"sha256":file_sha256(&source)?});
        let mut data = vec![0; 1024 * 1024];
        fs::File::open(&source)?.read_exact(&mut data)?;
        fs::write(mixed.join(format!("{name}.1m")), data)?;
    }
    fs::copy(options.corpus.join("mozilla"), large.join("mozilla"))?;
    let time = UNIX_EPOCH + Duration::from_secs(1720000000);
    for dir in [&mixed, &large] {
        for entry in fs::read_dir(dir)? {
            let path = entry?.path();
            let file = fs::File::options().write(true).open(path)?;
            file.set_times(fs::FileTimes::new().set_accessed(time).set_modified(time))?;
            #[cfg(unix)]
            {
                use std::os::unix::fs::PermissionsExt;
                file.set_permissions(fs::Permissions::from_mode(0o644))?;
            }
        }
    }
    let mut report = json!({"schema_version":2,"status":"running","platform":std::env::consts::OS,"architecture":std::env::consts::ARCH,"repetitions":options.repetitions,"method":"one excluded warmup per binary/operation; sequential alternating pairs; per-child wait4 CPU/RSS; verification outside timed interval; warm OS cache; no fsync or affinity","binaries":{"baseline":identities[0],"candidate":identities[1]},"source_corpus":source_hashes,"cases":[]});
    let report_path = output.join("results.json");
    save_report(&report_path, &report)?;
    let result = (|| -> Result<()> {
        for (case_index, name) in names.iter().enumerate() {
            if !options.patterns.is_empty()
                && !options.patterns.iter().any(|p| manifest::matches(p, name))
            {
                continue;
            }
            let (folder, flags) = if case_index == 8 {
                (
                    &large,
                    vec![
                        "-m3".to_owned(),
                        "-md32768".to_owned(),
                        "-b32768".to_owned(),
                    ],
                )
            } else {
                (&mixed, vec![format!("-{name}")])
            };
            let mut files: Vec<_> = fs::read_dir(folder)?
                .map(|e| e.map(|e| e.file_name()))
                .collect::<std::io::Result<_>>()?;
            files.sort();
            let expected = summarize_tree(folder)?;
            let input_bytes = files
                .iter()
                .map(|n| fs::metadata(folder.join(n)).map(|m| m.len()))
                .collect::<std::io::Result<Vec<_>>>()?
                .iter()
                .sum::<u64>();
            let work = output.join(name);
            fs::create_dir(&work)?;
            let archives = [work.join("baseline.uha"), work.join("candidate.uha")];
            let mut reference_hash = None;
            let mut row = json!({"name":name,"flags":flags,"input_bytes":input_bytes,"inputs":expected["files"],"samples":{},"warmups":{},"commands":{},"summary":{},"archive_bytes":{},"verification":{"all_normalized_archives_equal":true,"all_extracted_hashes_equal":true},"status":"running"});
            println!("Starting {name}: {} bytes", input_bytes);
            for operation in ["compress", "extract"] {
                let mut samples: [Vec<Sample>; 2] = [Vec::new(), Vec::new()];
                row["samples"][operation] = json!({"baseline":[],"candidate":[]});
                row["warmups"][operation] = json!({});
                row["commands"][operation] = json!({});
                for step in schedule(options.repetitions, case_index)? {
                    let key = keys[step.binary];
                    let destination = work.join("extracted");
                    let mut cmd = if operation == "compress" {
                        if archives[step.binary].exists() {
                            fs::remove_file(&archives[step.binary])?;
                        }
                        let mut c = process::clean_command(&bins[step.binary], folder);
                        c.args(["a", "-y", "-d0", "--metadata=off", "-p-"])
                            .args(&flags)
                            .arg(&archives[step.binary])
                            .args(&files);
                        c
                    } else {
                        if destination.exists() {
                            fs::remove_dir_all(&destination)?;
                        }
                        fs::create_dir(&destination)?;
                        let mut c = process::clean_command(&bins[step.binary], &work);
                        let mut target = std::ffi::OsString::from("-t");
                        target.push(&destination);
                        c.args(["x", "-y", "-d0", "--metadata=off"])
                            .arg(&archives[0])
                            .arg(target);
                        c
                    };
                    row["commands"][operation][key] = json!({"argv":std::iter::once(cmd.get_program()).chain(cmd.get_args()).map(|s|s.to_string_lossy()).collect::<Vec<_>>(),"cwd":cmd.get_current_dir()});
                    let sample = measure(
                        &mut cmd,
                        &work.join(format!(
                            "{operation}-{key}-{}.log",
                            if step.warmup {
                                "warmup".to_owned()
                            } else {
                                step.repetition.to_string()
                            }
                        )),
                        options.timeout,
                    )?;
                    if operation == "compress" {
                        let raw = fs::read(&archives[step.binary])?;
                        let archive = comparator::parse(&raw)?;
                        let hash = sha256(&archive.normalized);
                        if reference_hash.as_ref().is_some_and(|r| r != &hash) {
                            return Err(format!("compressed archive differs: {name}/{key}").into());
                        }
                        reference_hash = Some(hash.clone());
                        row["archive_bytes"][key] = json!(raw.len());
                        row["normalized_archive_sha256"] = json!(hash);
                        row["header"] = json!(archive.header);
                    } else if summarize_tree(&destination)? != expected {
                        return Err(format!("extracted tree differs: {name}/{key}").into());
                    }
                    if step.warmup {
                        row["warmups"][operation][key] = sample.json();
                    } else {
                        samples[step.binary].push(sample);
                        row["samples"][operation][key]
                            .as_array_mut()
                            .ok_or("missing samples")?
                            .push(sample.json());
                    }
                    report["active_case"] = row.clone();
                    save_report(&report_path, &report)?;
                }
                row["summary"][operation] =
                    json!({"baseline":summarize(&samples[0])?,"candidate":summarize(&samples[1])?});
                println!(
                    "{name} {operation}: baseline {:.4}s, candidate {:.4}s",
                    row["summary"][operation]["baseline"]["wall_seconds"]["median"]
                        .as_f64()
                        .ok_or("missing median")?,
                    row["summary"][operation]["candidate"]["wall_seconds"]["median"]
                        .as_f64()
                        .ok_or("missing median")?
                );
            }
            if work.join("extracted").exists() {
                fs::remove_dir_all(work.join("extracted"))?;
            }
            row["status"] = json!("complete");
            report["cases"]
                .as_array_mut()
                .ok_or("missing cases")?
                .push(row);
            report
                .as_object_mut()
                .ok_or("invalid report")?
                .remove("active_case");
            save_report(&report_path, &report)?;
        }
        for (i, path) in bins.iter().enumerate() {
            if Some(file_sha256(path)?.as_str()) != identities[i]["sha256"].as_str() {
                return Err("binary changed during benchmark".into());
            }
        }
        Ok(())
    })();
    match result {
        Ok(()) => report["status"] = json!("complete"),
        Err(e) => {
            report["status"] = json!("failed");
            report["error"] = json!(e.to_string());
        }
    }
    save_report(&report_path, &report)?;
    println!("Results: {}", report_path.display());
    Ok(report["status"] == "complete")
}
