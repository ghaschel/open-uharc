//! Frozen replay and optional original-binary cross comparisons with checkpoints.
use crate::{
    Result, audit, comparator, file_sha256,
    manifest::{self, Case, Manifest},
    paths, process, sha256,
};
use serde_json::{Value, json};
use std::{
    collections::{BTreeMap, BTreeSet},
    fs,
    io::Write,
    path::{Path, PathBuf},
    process::Command,
    time::{Duration, UNIX_EPOCH},
};
pub struct Options {
    pub root: PathBuf,
    pub binary: PathBuf,
    pub baseline: Option<PathBuf>,
    pub index: Option<PathBuf>,
    pub manifest: Option<PathBuf>,
    pub original: Option<PathBuf>,
    pub runner: Option<PathBuf>,
    pub report: PathBuf,
    pub patterns: Vec<String>,
    pub timeout: Duration,
    pub keep_all: bool,
    pub full_path: bool,
}
/// Full-path archives deliberately retain platform-specific name differences.
pub fn full_path_comparison(comparison: &Value) -> bool {
    ["payload", "crc_table", "attributes"]
        .iter()
        .all(|name| comparison["regions"][name]["equal"] == true)
        && comparison["header_differences"]
            .as_object()
            .is_some_and(|fields| {
                fields.keys().all(|k| {
                    [
                        "names_unpacked_bytes",
                        "names_packed_bytes",
                        "contents_checksum",
                    ]
                    .contains(&k.as_str())
                })
            })
}
fn full_path_cases(root: &Path, manifest: &mut Manifest) -> Result<()> {
    let mut members = Vec::new();
    for (name, source) in [
        ("tree/one.txt", "corpus/input/hello.txt"),
        ("tree/sub/two.bin", "corpus/input/mixed.bin"),
    ] {
        let source_path = paths::checked(root, source)?;
        let hash = manifest.raw["input_sha256"][source]
            .as_str()
            .ok_or("missing full-path input pin")?;
        if file_sha256(&source_path)? != hash {
            return Err("changed full-path input".into());
        }
        members.push(manifest::Member {
            name: name.into(),
            source: source_path,
            output: Some(name.into()),
            hash: hash.into(),
        });
    }
    manifest.cases.clear();
    for mode in ["m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3"] {
        for selection in ["explicit", "recursive"] {
            let mut row = json!({"options": [format!("-{mode}"), "-pf", "-r+"]});
            if selection == "recursive" {
                row["arguments"] = json!(["tree/*"]);
            }
            manifest.cases.push(Case {
                id: format!("full-{mode}-{selection}"),
                row,
                members: members.clone(),
            });
        }
    }
    Ok(())
}
pub fn summarize_tree(root: &Path) -> Result<Value> {
    fn visit(
        root: &Path,
        dir: &Path,
        files: &mut BTreeMap<String, Value>,
        dirs: &mut BTreeSet<String>,
        other: &mut BTreeSet<String>,
    ) -> Result<()> {
        for entry in fs::read_dir(dir)? {
            let entry = entry?;
            let path = entry.path();
            let name = path
                .strip_prefix(root)?
                .to_str()
                .ok_or("non-UTF-8 extraction name")?
                .replace('\\', "/");
            let kind = entry.file_type()?;
            if kind.is_symlink() {
                other.insert(name);
            } else if kind.is_dir() {
                dirs.insert(name);
                visit(root, &path, files, dirs, other)?;
            } else if kind.is_file() {
                files.insert(
                    name,
                    json!({"bytes":entry.metadata()?.len(),"sha256":file_sha256(&path)?}),
                );
            } else {
                other.insert(name);
            }
        }
        Ok(())
    }
    let (mut files, mut dirs, mut other) = (BTreeMap::new(), BTreeSet::new(), BTreeSet::new());
    visit(root, root, &mut files, &mut dirs, &mut other)?;
    Ok(json!({"files":files,"directories":dirs,"other_entries":other}))
}
pub fn expected_tree(case: &Case) -> Result<Value> {
    let mut files = BTreeMap::new();
    let mut dirs = BTreeSet::new();
    let mut parents = |name: &str, include: bool| {
        let path = Path::new(name);
        for p in path.ancestors().skip(usize::from(!include)) {
            if !p.as_os_str().is_empty() {
                dirs.insert(p.to_string_lossy().replace('\\', "/"));
            }
        }
    };
    for member in &case.members {
        if let Some(output) = &member.output {
            parents(output, false);
            files.insert(
                output.clone(),
                json!({"bytes":fs::metadata(&member.source)?.len(),"sha256":member.hash}),
            );
        }
    }
    if let Some(extra) = case.row.get("output_directories") {
        for dir in manifest::strings(extra)? {
            parents(&dir, true);
        }
    }
    Ok(json!({"files":files,"directories":dirs,"other_entries":[]}))
}
fn execute(cmd: &mut Command, timeout: Duration, row: &mut Value) -> Result<()> {
    let result = process::run(cmd, timeout)?;
    row["commands"]
        .as_array_mut()
        .ok_or("missing commands")?
        .push(result.json(cmd));
    if !result.success() {
        return Err(format!(
            "command failed: exit {:?}, timeout {}; {}{}",
            result.exit_code, result.timed_out, result.stdout_tail, result.stderr_tail
        )
        .into());
    }
    Ok(())
}
fn stage(case: &Case, manifest: &Manifest, dir: &Path) -> Result<PathBuf> {
    let input = dir.join("input");
    fs::create_dir_all(&input)?;
    if let Some(dirs) = case.row.get("directories") {
        for name in manifest::strings(dirs)? {
            fs::create_dir_all(paths::checked(&input, &name)?)?;
        }
    }
    let time = UNIX_EPOCH
        + Duration::from_secs(
            manifest.raw["fixed_mtime"]
                .as_u64()
                .ok_or("missing fixed time")?,
        );
    for member in &case.members {
        let data = fs::read(&member.source)?;
        if sha256(&data) != member.hash {
            return Err(format!("changed input: {}", member.source.display()).into());
        }
        let path = paths::checked(&input, &member.name)?;
        fs::create_dir_all(path.parent().ok_or("missing parent")?)?;
        let mut file = fs::File::create(&path)?;
        file.write_all(&data)?;
        file.set_times(fs::FileTimes::new().set_accessed(time).set_modified(time))?;
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            file.set_permissions(fs::Permissions::from_mode(0o644))?;
        }
    }
    if let Some(lists) = case.row["listfiles"].as_object() {
        for (name, items) in lists {
            let path = paths::checked(&input, name)?;
            fs::create_dir_all(path.parent().ok_or("missing list parent")?)?;
            let text = manifest::strings(items)?
                .into_iter()
                .map(|s| format!("\"{}\"\r\n", s.replace('/', "\\")))
                .collect::<String>();
            fs::write(path, text)?;
        }
    }
    Ok(input)
}
fn oracle(options: &Options, cwd: &Path) -> Result<Command> {
    let original = options
        .original
        .as_ref()
        .ok_or("missing original executable")?;
    let mut cmd = if let Some(runner) = &options.runner {
        #[cfg(all(target_os = "macos", target_arch = "aarch64"))]
        {
            let mut cmd = process::clean_command(Path::new("/usr/bin/arch"), cwd);
            cmd.arg("-x86_64").arg(runner);
            cmd
        }
        #[cfg(not(all(target_os = "macos", target_arch = "aarch64")))]
        {
            process::clean_command(runner, cwd)
        }
    } else {
        return Ok(process::clean_command(original, cwd));
    };
    cmd.arg(original);
    Ok(cmd)
}
fn run_case(
    case: &Case,
    manifest: &Manifest,
    reference: Option<&Path>,
    dir: &Path,
    options: &Options,
) -> Value {
    let mut row = json!({"id":case.id,"passed":false,"commands":[],"replay_cwd":dir.join("input")});
    let result = (|| -> Result<()> {
        let input = stage(case, manifest, dir)?;
        let arguments = case
            .row
            .get("arguments")
            .map(manifest::strings)
            .transpose()?
            .unwrap_or_else(|| case.members.iter().map(|m| m.name.clone()).collect());
        let switches = manifest::strings(&case.row["options"])?;
        execute(
            process::clean_command(&options.binary, &input)
                .args(["a", "-y", "-d0", "--metadata=off"])
                .args(&switches)
                .arg("../native.uha")
                .args(&arguments),
            options.timeout,
            &mut row,
        )?;
        let frozen = if let Some(reference) = reference {
            fs::copy(reference, dir.join("original.uha"))?;
            false
        } else {
            for name in ["original.uha", "repeat.uha"] {
                execute(
                    oracle(options, &input)?
                        .args(["a", "-y", "-d0"])
                        .args(&switches)
                        .arg(format!("..\\{name}"))
                        .args(arguments.iter().map(|a| a.replace('/', "\\"))),
                    options.timeout,
                    &mut row,
                )?;
            }
            true
        };
        let original = comparator::parse(&fs::read(dir.join("original.uha"))?)?;
        let native = comparator::parse(&fs::read(dir.join("native.uha"))?)?;
        row["comparison"] = comparator::compare(&original, &native);
        if frozen {
            row["repeatability"] = comparator::compare(
                &original,
                &comparator::parse(&fs::read(dir.join("repeat.uha"))?)?,
            );
            if row["repeatability"]["normalized_archive_equal"] != true {
                return Err("unstable original output".into());
            }
        }
        if options.full_path {
            if !full_path_comparison(&row["comparison"]) {
                return Err("full-path non-name regions differ".into());
            }
        } else if row["comparison"]["normalized_archive_equal"] != true {
            return Err("different compressed archive".into());
        }
        if let Some(fields) = case.row["expected_header"].as_object() {
            for (field, value) in fields {
                let value = value.as_u64().ok_or("invalid header expectation")?;
                if original.header[field] != value || native.header[field] != value {
                    return Err(format!("header setting not exercised: {field}").into());
                }
            }
        }
        let mut expected_case = case.clone();
        if options.full_path {
            for member in &mut expected_case.members {
                let absolute = input.join(&member.name);
                let name = absolute
                    .to_str()
                    .ok_or("full-path test requires UTF-8 workspace")?
                    .replace('\\', "/");
                let name = if name.as_bytes().get(1) == Some(&b':') {
                    &name[2..]
                } else {
                    &name
                };
                member.output = Some(name.trim_start_matches('/').to_owned());
            }
        }
        let expected = expected_tree(&expected_case)?;
        let passwords: Vec<_> = switches.iter().filter(|s| s.starts_with("-pw")).collect();
        row["decoding"] = json!([]);
        for encoder in ["original", "native"] {
            for external in [false, true] {
                if external && !frozen {
                    continue;
                }
                let decoder = if external { "original" } else { "native" };
                let output = format!("extract-{encoder}-{decoder}");
                fs::create_dir(dir.join(&output))?;
                let archive = format!("../{encoder}.uha");
                let target = format!("-t../{output}");
                for args in [
                    vec!["t", "-d0", &archive],
                    vec!["x", "-y", "-o+", "-d0", &target, &archive],
                ] {
                    let args: Vec<_> = args
                        .into_iter()
                        .map(|a| {
                            if external {
                                a.replace('/', "\\")
                            } else {
                                a.to_owned()
                            }
                        })
                        .collect();
                    let mut cmd = if external {
                        oracle(options, &input)?
                    } else {
                        process::clean_command(&options.binary, &input)
                    };
                    execute(
                        cmd.arg(&args[0]).args(&passwords).args(&args[1..]),
                        options.timeout,
                        &mut row,
                    )?;
                }
                let actual = summarize_tree(&dir.join(&output))?;
                let passed = actual == expected;
                row["decoding"].as_array_mut().ok_or("missing decoding array")?.push(json!({"encoder":encoder,"decoder":decoder,"passed":passed,"actual":actual}));
                if !passed {
                    return Err(format!("wrong extracted tree: {encoder}/{decoder}").into());
                }
            }
        }
        let stamp = manifest.raw["fixed_mtime"]
            .as_u64()
            .ok_or("missing timestamp")?;
        for member in &case.members {
            let source = input.join(&member.name);
            if file_sha256(&source)? != member.hash
                || fs::metadata(source)?
                    .modified()?
                    .duration_since(UNIX_EPOCH)?
                    .as_secs()
                    != stamp
            {
                return Err(format!("child modified staged input: {}", member.name).into());
            }
        }
        Ok(())
    })();
    match result {
        Ok(()) => row["passed"] = json!(true),
        Err(error) => row["error"] = json!(error.to_string()),
    };
    row
}
pub fn save_report(path: &Path, report: &Value) -> Result<()> {
    let temporary = path.with_extension("json.checkpoint");
    let mut file = fs::OpenOptions::new()
        .write(true)
        .create_new(true)
        .open(&temporary)?;
    serde_json::to_writer_pretty(&mut file, report)?;
    file.write_all(b"\n")?;
    file.sync_all()?;
    drop(file);
    #[cfg(windows)]
    if path.exists() {
        fs::remove_file(path)?;
    }
    fs::rename(temporary, path)?;
    Ok(())
}
pub fn run(options: &Options) -> Result<bool> {
    if options.full_path && (options.baseline.is_some() || options.original.is_none()) {
        return Err("--full-path requires the pinned external original".into());
    }
    if options.report.exists() || options.report.with_extension("json.checkpoint").exists() {
        return Err("choose a new report path".into());
    }
    let binary_hash = file_sha256(&options.binary)?;
    let mut loaded = Vec::new();
    let mut baseline_hash = None;
    let index = if let Some(baseline) = &options.baseline {
        let index = audit::verify(
            baseline,
            options
                .index
                .as_ref()
                .ok_or("--baseline requires --index")?,
        )?;
        baseline_hash = Some(file_sha256(&baseline.join("baseline.json"))?);
        for suite in ["expanded", "gate", "corpus"] {
            let name = format!("tests/fixtures/parity/{suite}.json");
            let path = paths::checked(&options.root, &name)?;
            if Some(file_sha256(&path)?.as_str()) != index["source_snapshot_files"][&name].as_str()
            {
                return Err(format!("changed manifest: {name}").into());
            }
            let mut manifest = manifest::load(&options.root, &path)?;
            for case in &mut manifest.cases {
                case.id = format!("{suite}/{}", case.id);
            }
            loaded.push(manifest);
        }
        Some(index)
    } else {
        let path = options
            .manifest
            .as_ref()
            .ok_or("external comparison requires --manifest")?;
        let mut manifest = manifest::load(&options.root, path)?;
        if options.full_path {
            full_path_cases(&options.root, &mut manifest)?;
        }
        let original_hash = file_sha256(
            options
                .original
                .as_ref()
                .ok_or("missing --original or --baseline")?,
        )?;
        if !manifest.raw["original_sha256"]
            .as_array()
            .ok_or("missing original pins")?
            .iter()
            .any(|h| h.as_str() == Some(&original_hash))
        {
            return Err("original executable differs from manifest pin".into());
        }
        if let Some(runner) = &options.runner
            && Some(file_sha256(runner)?.as_str()) != manifest.raw["runner_sha256"].as_str()
        {
            return Err("runner differs from manifest pin".into());
        }
        loaded.push(manifest);
        None
    };
    let all: Vec<_> = loaded
        .iter()
        .flat_map(|m| m.cases.iter().cloned())
        .collect();
    let selected = manifest::selected(&all, &options.patterns)?;
    let selected_ids: BTreeSet<_> = selected.iter().map(|c| c.id.as_str()).collect();
    let artifacts = options.report.with_extension("artifacts");
    if artifacts.exists() {
        return Err("choose new artifact directory".into());
    }
    if let Some(p) = options.report.parent() {
        fs::create_dir_all(p)?;
    }
    fs::create_dir(&artifacts)?;
    let mut initial = fs::OpenOptions::new()
        .create_new(true)
        .write(true)
        .open(&options.report)?;
    initial.write_all(b"{}\n")?;
    drop(initial);
    let original_hash = options.original.as_deref().map(file_sha256).transpose()?;
    let runner_hash = options.runner.as_deref().map(file_sha256).transpose()?;
    let manifest_hashes = if let Some(index) = &index {
        json!({"expanded":index["source_snapshot_files"]["tests/fixtures/parity/expanded.json"],"gate":index["source_snapshot_files"]["tests/fixtures/parity/gate.json"],"corpus":index["source_snapshot_files"]["tests/fixtures/parity/corpus.json"]})
    } else {
        json!({"external":file_sha256(options.manifest.as_deref().ok_or("missing manifest")?)?})
    };
    let mut report = json!({"schema_version":2,"completion":"running","baseline_sha256":baseline_hash,"candidate_sha256":binary_hash,"original_sha256":original_hash,"runner_sha256":runner_hash,"manifest_sha256":manifest_hashes,"full_manifest_selected":selected.len()==all.len(),"selected_cases":selected.iter().map(|c|&c.id).collect::<Vec<_>>(),"cases":[]});
    report["comparison_contract"] = json!(if options.full_path {
        "Full-path interoperability: exact payload/CRC/attributes and extracted trees; platform name-table differences retained. A pass does not claim normalized archive equality."
    } else {
        "Exact normalized archive: only creation date/time and dependent header checksum may differ; extracted trees must match."
    });
    save_report(&options.report, &report)?;
    for manifest in &loaded {
        for case in &manifest.cases {
            if !selected_ids.contains(case.id.as_str()) {
                continue;
            }
            let dir = artifacts.join(case.id.replace('/', "__"));
            fs::create_dir(&dir)?;
            let dir = dir.canonicalize()?;
            let reference = if let (Some(index), Some(root)) = (&index, &options.baseline) {
                let relative = index["references"][&case.id]
                    .as_str()
                    .ok_or("missing reference archive")?;
                let path = paths::checked(root, relative)?;
                if Some(file_sha256(&path)?.as_str()) != index["files"][relative].as_str() {
                    return Err("reference changed during replay".into());
                }
                Some(path)
            } else {
                None
            };
            let row = run_case(case, manifest, reference.as_deref(), &dir, options);
            let passed = row["passed"] == true;
            println!(
                "{} {}",
                case.id,
                if passed {
                    "PASS"
                } else {
                    row["error"].as_str().unwrap_or("FAIL")
                }
            );
            report["cases"]
                .as_array_mut()
                .ok_or("missing report cases")?
                .push(row);
            save_report(&options.report, &report)?;
            if passed && !options.keep_all {
                fs::remove_dir_all(dir)?;
            }
        }
    }
    let passed = report["cases"]
        .as_array()
        .ok_or("missing cases")?
        .iter()
        .filter(|r| r["passed"] == true)
        .count();
    let unchanged = file_sha256(&options.binary)? == binary_hash;
    let oracle_unchanged = options.original.as_deref().map(file_sha256).transpose()?
        == original_hash
        && options.runner.as_deref().map(file_sha256).transpose()? == runner_hash;
    report["passed"] = json!(passed);
    report["candidate_unchanged"] = json!(unchanged);
    report["oracle_unchanged"] = json!(oracle_unchanged);
    report["completion"] = json!("complete");
    save_report(&options.report, &report)?;
    Ok(unchanged && oracle_unchanged && passed == selected.len())
}
