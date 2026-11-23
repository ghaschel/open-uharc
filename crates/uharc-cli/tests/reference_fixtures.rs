//! Preserve the independent manifests used by the former Python behavior suites.
mod support;
use serde_json::Value;
use std::{
    collections::{BTreeMap, BTreeSet},
    fs,
    path::{Path, PathBuf},
    time::{Duration, UNIX_EPOCH},
};
use support::*;
use uharc_dev::{comparator, fixtures::generate, sha256};

fn manifest(group: &str) -> (PathBuf, Value) {
    let directory = root().join("tests/fixtures").join(group);
    let manifest =
        serde_json::from_slice(&fs::read(directory.join("manifest.json")).unwrap()).unwrap();
    (directory, manifest)
}
fn strings(value: &Value) -> Vec<&str> {
    value
        .as_array()
        .unwrap()
        .iter()
        .map(|s| s.as_str().unwrap())
        .collect()
}
fn stamp(path: &Path, seconds: u64) {
    let time = UNIX_EPOCH + Duration::from_secs(seconds);
    fs::File::options()
        .write(true)
        .open(path)
        .unwrap()
        .set_times(fs::FileTimes::new().set_accessed(time).set_modified(time))
        .unwrap();
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        fs::set_permissions(path, fs::Permissions::from_mode(0o644)).unwrap();
    }
}
fn pinned(directory: &Path, case: &Value) -> comparator::Archive {
    let raw = fs::read(directory.join(format!("{}.uha", case["id"].as_str().unwrap()))).unwrap();
    assert_eq!(sha256(&raw), case["archive_sha256"]);
    comparator::parse(&raw).unwrap()
}
fn check(
    work: &Temp,
    input: &Path,
    args: &[&str],
    reference: &comparator::Archive,
) -> comparator::Archive {
    let output = run(input, args);
    assert!(output.status.success(), "{args:?}: {output:?}");
    let actual = comparator::parse(&fs::read(work.path("archive.uha")).unwrap()).unwrap();
    assert_eq!(
        comparator::compare(reference, &actual)["normalized_archive_equal"],
        true,
        "{args:?}"
    );
    actual
}
#[test]
fn original_empty_containers_and_collection_groups() {
    let (directory, manifest) = manifest("container");
    assert_eq!(manifest["cases"].as_array().unwrap().len(), 5);
    for case in manifest["cases"].as_array().unwrap() {
        let options = if case["id"] == "empty" {
            ["-m0", "-mr", "-mw", "-mz", "-mx", "-m1", "-m2", "-m3"]
                .into_iter()
                .map(|m| vec![m, "-p-"])
                .collect()
        } else {
            vec![strings(&case["options"])]
        };
        let reference = pinned(&directory, case);
        for options in options {
            let work = Temp::new();
            let expected: BTreeMap<_, _> = case["files"]
                .as_object()
                .unwrap()
                .iter()
                .map(|(n, v)| (PathBuf::from(n), v.as_str().unwrap().as_bytes().to_vec()))
                .collect();
            for (name, data) in &expected {
                work.write(Path::new("input").join(name), data);
                stamp(
                    &work.path(Path::new("input").join(name)),
                    manifest["fixed_mtime"].as_u64().unwrap(),
                );
            }
            let mut args = vec!["a", "--metadata=off", "-d0"];
            args.extend(options);
            args.push("../archive.uha");
            args.extend(strings(&case["arguments"]));
            check(&work, &work.path("input"), &args, &reference);
            work.ok(&["x", "-y", "-d0", "-toutput", "archive.uha"]);
            assert_eq!(files(&work.path("output")), expected);
        }
    }
}
#[test]
fn original_dictionary_window_and_multimedia_options() {
    let (directory, manifest) = manifest("encoder-options");
    let default = fs::read(root().join(manifest["input"].as_str().unwrap())).unwrap();
    assert_eq!(sha256(&default), manifest["input_sha256"]);
    assert_eq!(manifest["cases"].as_array().unwrap().len(), 14);
    for case in manifest["cases"].as_array().unwrap() {
        let data = case
            .get("generator")
            .map(|s| generate(s).unwrap())
            .unwrap_or_else(|| default.clone());
        assert_eq!(
            sha256(&data),
            *case
                .get("input_sha256")
                .unwrap_or(&manifest["input_sha256"])
        );
        let work = Temp::new();
        let name = case["member"].as_str().unwrap_or("mixed.bin");
        work.write(name, data);
        stamp(&work.path(name), manifest["fixed_mtime"].as_u64().unwrap());
        let mut args = vec!["a", "--metadata=off", "-d0"];
        args.extend(strings(&case["options"]));
        args.extend(["archive.uha", name]);
        let actual = check(&work, &work.0, &args, &pinned(&directory, case));
        for (key, expected) in case["expected_header"].as_object().unwrap() {
            assert_eq!(
                actual.header[key],
                expected.as_u64().unwrap(),
                "{key}: {}",
                case["id"]
            );
        }
    }
}
fn directories(path: &Path) -> BTreeSet<PathBuf> {
    fn visit(root: &Path, path: &Path, found: &mut BTreeSet<PathBuf>) {
        for entry in fs::read_dir(path).unwrap() {
            let entry = entry.unwrap();
            let kind = entry.file_type().unwrap();
            assert!(!kind.is_symlink(), "unexpected extracted link");
            if kind.is_dir() {
                found.insert(entry.path().strip_prefix(root).unwrap().to_owned());
                visit(root, &entry.path(), found);
            }
        }
    }
    let mut found = BTreeSet::new();
    visit(path, path, &mut found);
    found
}
#[test]
fn original_selection_fixtures_preserve_explicit_comparison_contracts() {
    let (directory, manifest) = manifest("cli-selection");
    assert_eq!(manifest["cases"].as_array().unwrap().len(), 16);
    for case in manifest["cases"].as_array().unwrap() {
        let work = Temp::new();
        let input = work.path("input");
        fs::create_dir(&input).unwrap();
        if let Some(dirs) = case["directories"].as_array() {
            for dir in dirs {
                fs::create_dir_all(input.join(dir.as_str().unwrap())).unwrap();
            }
        }
        for (name, source) in case["files"].as_object().unwrap() {
            let data = fs::read(root().join(source.as_str().unwrap())).unwrap();
            assert_eq!(
                sha256(&data),
                manifest["input_sha256"][source.as_str().unwrap()]
            );
            work.write(Path::new("input").join(name), data);
            stamp(&input.join(name), manifest["fixed_mtime"].as_u64().unwrap());
        }
        if let Some(lists) = case["listfiles"].as_object() {
            for (name, text) in lists {
                work.write(Path::new("input").join(name), text.as_str().unwrap());
            }
        }
        let mut args = vec!["a", "--metadata=off", "-d0"];
        args.extend(strings(&case["options"]));
        args.push("../archive.uha");
        args.extend(strings(&case["arguments"]));
        let output = run(&input, &args);
        assert!(output.status.success(), "{}: {output:?}", case["id"]);
        let native = comparator::parse(&fs::read(work.path("archive.uha")).unwrap()).unwrap();
        let comparison = comparator::compare(&pinned(&directory, case), &native);
        let differences: BTreeSet<_> = comparison["header_differences"]
            .as_object()
            .unwrap()
            .keys()
            .map(String::as_str)
            .collect();
        let regions = match case["comparison"].as_str().unwrap_or("normalized") {
            "posix-hidden-attribute" => {
                assert_eq!(
                    comparator::hex(
                        &native
                            .regions
                            .iter()
                            .find(|r| r.0 == "attributes")
                            .unwrap()
                            .2
                    ),
                    case["native_attributes_hex"]
                );
                assert_eq!(differences, BTreeSet::from(["attributes_checksum"]));
                vec!["payload", "crc_table", "names"]
            }
            "canonical-leading-dot" => {
                assert!(differences.is_subset(&BTreeSet::from([
                    "names_unpacked_bytes",
                    "names_packed_bytes",
                    "contents_checksum"
                ])));
                vec!["payload", "crc_table", "attributes"]
            }
            "normalized" => {
                assert_eq!(
                    comparison["normalized_archive_equal"], true,
                    "{}: {comparison}",
                    case["id"]
                );
                vec![]
            }
            contract => panic!("unknown comparison {contract}"),
        };
        for region in regions {
            assert_eq!(comparison["regions"][region]["equal"], true);
        }
        work.ok(&["x", "-y", "-d0", "-toutput", "archive.uha"]);
        let expected: BTreeMap<_, _> = case["outputs"]
            .as_object()
            .unwrap()
            .iter()
            .map(|(dest, source)| {
                (
                    PathBuf::from(dest),
                    fs::read(input.join(source.as_str().unwrap())).unwrap(),
                )
            })
            .collect();
        assert_eq!(files(&work.path("output")), expected);
        let expected_dirs: BTreeSet<PathBuf> =
            if let Some(dirs) = case["expected_directories"].as_array() {
                dirs.iter()
                    .map(|d| PathBuf::from(d.as_str().unwrap()))
                    .collect()
            } else {
                expected
                    .keys()
                    .flat_map(|p| {
                        p.ancestors()
                            .skip(1)
                            .filter(|p| !p.as_os_str().is_empty())
                            .map(Path::to_owned)
                    })
                    .collect()
            };
        assert_eq!(
            directories(&work.path("output")),
            expected_dirs,
            "{}",
            case["id"]
        );
    }
}
#[test]
fn local_dos_timestamps_retain_dst_rollover_and_two_second_precision() {
    for (zone, stamp_value, expected) in [
        ("UTC", 1705322097, "15-Jan-2024  12:34:56"),
        ("UTC", 1721046897, "15-Jul-2024  12:34:56"),
        ("America/Sao_Paulo", 1705322097, "15-Jan-2024  09:34:56"),
        ("America/Sao_Paulo", 1721046897, "15-Jul-2024  09:34:56"),
        ("Europe/Berlin", 1705322097, "15-Jan-2024  13:34:56"),
        ("Europe/Berlin", 1721046897, "15-Jul-2024  14:34:56"),
        ("America/Sao_Paulo", 1704070801, "31-Dec-2023  22:00:00"),
    ] {
        let work = Temp::new();
        work.write("file.bin", b"legacy timestamp\n");
        stamp(&work.path("file.bin"), stamp_value);
        for args in [
            vec![
                "a",
                "--metadata=off",
                "-m0",
                "-p-",
                "archive.uha",
                "file.bin",
            ],
            vec!["l", "-d2", "archive.uha"],
            vec!["x", "-y", "-toutput", "archive.uha"],
        ] {
            let output = execute(command(&work.0).args(&args).env("TZ", zone));
            assert!(output.status.success(), "{output:?}");
            if args[0] == "l" {
                assert!(
                    String::from_utf8_lossy(&output.stdout).contains(expected),
                    "{zone}: {output:?}"
                );
            }
        }
        assert_eq!(
            fs::read(work.path("output/file.bin")).unwrap(),
            b"legacy timestamp\n"
        );
        assert_eq!(
            fs::metadata(work.path("output/file.bin"))
                .unwrap()
                .modified()
                .unwrap()
                .duration_since(UNIX_EPOCH)
                .unwrap()
                .as_secs(),
            stamp_value - 1
        );
    }
}
