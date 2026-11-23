use serde_json::{Value, json};
use std::{fs, path::Path, process::Command, time::Duration};
use uharc_dev::{audit, comparator, manifest, paths::Scratch, process, sha256};
fn change_header(raw: &[u8], offset: usize, data: &[u8]) -> Vec<u8> {
    let mut out = raw.to_vec();
    for i in 0..31 {
        out[4 + i] ^= raw[37].wrapping_add((i * i) as u8);
    }
    out[offset..offset + data.len()].copy_from_slice(data);
    let crc = uharc_core::shared::crc32::ieee(&out[4..35]) as u16;
    out[37..39].copy_from_slice(&crc.to_le_bytes());
    for i in 0..31 {
        out[4 + i] ^= (crc as u8).wrapping_add((i * i) as u8);
    }
    out
}
fn archive() -> Vec<u8> {
    fs::read(Path::new(env!("CARGO_MANIFEST_DIR")).join("../../corpus/archives/hello.txt__m3.uha"))
        .unwrap()
}
#[test]
fn comparator_only_normalizes_creation_and_checks_every_stored_region() {
    let raw = archive();
    let original = comparator::parse(&raw).unwrap();
    let created = comparator::parse(&change_header(&raw, 4, &[1, 2, 3, 4])).unwrap();
    let result = comparator::compare(&original, &created);
    assert_eq!(result["normalized_archive_equal"], true);
    assert_eq!(result["exact_archive_equal"], false);
    for (name, offset, bytes) in &original.regions {
        if *name == "header" || bytes.is_empty() {
            continue;
        }
        let mut changed = raw.clone();
        changed[*offset] ^= 1;
        let diff = comparator::compare(&original, &comparator::parse(&changed).unwrap());
        assert_eq!(diff["normalized_archive_equal"], false);
        assert_eq!(diff["regions"][name]["first_difference"], 0);
        assert_eq!(diff["regions"][name]["right_archive_offset"], *offset);
    }
    for (offset, bytes, field) in [
        (10, vec![0], "order"),
        (
            35,
            ((original.header["attributes_checksum"] as u16) ^ 1)
                .to_le_bytes()
                .to_vec(),
            "attributes_checksum",
        ),
    ] {
        let diff = comparator::compare(
            &original,
            &comparator::parse(&change_header(&raw, offset, &bytes)).unwrap(),
        );
        assert_eq!(diff["normalized_archive_equal"], false);
        assert!(diff["header_differences"].get(field).is_some());
    }
    let end = original.regions[2].1;
    let mut changed = raw.clone();
    changed.insert(end, 0);
    let changed = change_header(
        &changed,
        17,
        &((original.header["packed_bytes"] + 1) as u32).to_le_bytes(),
    );
    let diff = comparator::compare(&original, &comparator::parse(&changed).unwrap());
    assert_eq!(diff["regions"]["payload"]["first_difference"], end - 39);
    assert_eq!(diff["regions"]["names"]["equal"], true);
    assert_eq!(
        diff["regions"]["names"]["right_offset"],
        original.regions[3].1 + 1
    );
    for invalid in [
        raw[..raw.len() - 1].to_vec(),
        [raw.clone(), b"extra".to_vec()].concat(),
        [b"MZ".to_vec(), raw.clone()].concat(),
        change_header(&raw, 8, &[8]),
        change_header(&raw, 21, &[0, 0, 0]),
    ] {
        assert!(comparator::parse(&invalid).is_err());
    }
    assert_eq!(
        comparator::compare_bytes(b"abc", b"abc!")["first_difference"],
        3
    );
    assert_eq!(comparator::compare_bytes(b"", b"")["equal"], true);
}
fn fixture_manifest(root: &Path) -> Value {
    fs::write(root.join("data"), b"original input").unwrap();
    json!({"version":1,"fixed_mtime":1720000000,"input_sets":{"single":{"data":"data"}},"input_sha256":{"data":sha256(b"original input")},"cases":[{"id":"single-m0","inputs":"single","options":["-m0","-p-"]}]})
}
fn load(root: &Path, value: &Value) -> uharc_dev::Result<manifest::Manifest> {
    let path = root.join("manifest.json");
    fs::write(&path, serde_json::to_vec(value).unwrap()).unwrap();
    manifest::load(root, &path)
}
#[test]
fn manifest_rejects_wrong_pins_unsafe_names_ambiguous_options_and_false_expectations() {
    let work = Scratch::new("uha-manifest").unwrap();
    let original = fixture_manifest(work.path());
    let loaded = load(work.path(), &original).unwrap();
    assert_eq!(loaded.cases.len(), 1);
    assert!(manifest::selected(&loaded.cases, &["no-match".into()]).is_err());
    assert_eq!(
        manifest::selected(&loaded.cases, &["single-m[0-3]".into()])
            .unwrap()
            .len(),
        1
    );
    let mutations = [
        ("/cases/0/expected_header/order", json!(-1)),
        ("/cases/0/expected_header/creation_date", json!(0)),
        ("/cases/0/expected_header/flags", json!(256)),
        ("/cases/0/options", json!(["-m0", "-mx", "-p-"])),
        ("/cases/0/options", json!(["-m0", "-p-", "-o+"])),
        ("/input_sha256/data", json!(sha256(b"wrong"))),
        ("/input_sets/single", json!({"../escape":"data"})),
        ("/input_sets/single", json!({"data":"missing"})),
        ("/cases/0/arguments", json!(["*"])),
        ("/cases/0/listfiles", json!({"list":["@nested"]})),
    ];
    for (pointer, value) in mutations {
        let mut m = original.clone();
        let parts: Vec<_> = pointer.trim_start_matches('/').split('/').collect();
        let mut at = &mut m;
        for part in &parts[..parts.len() - 1] {
            if at.is_array() {
                at = &mut at[part.parse::<usize>().unwrap()];
            } else {
                if at.get(part).is_none() {
                    at[*part] = json!({});
                }
                at = &mut at[*part];
            }
        }
        at[parts[parts.len() - 1]] = value;
        assert!(load(work.path(), &m).is_err(), "{pointer}");
    }
    let mut duplicate = original.clone();
    duplicate["cases"]
        .as_array_mut()
        .unwrap()
        .push(original["cases"][0].clone());
    assert!(load(work.path(), &duplicate).is_err());
    fs::write(work.path().join("data"), b"changed").unwrap();
    assert!(load(work.path(), &original).is_err());
}
#[test]
fn baseline_requires_independent_inventory_and_unchanged_artifacts() {
    let work = Scratch::new("uha-baseline").unwrap();
    let root = work.path();
    let mut files = serde_json::Map::new();
    for name in [
        "uharc",
        "source.tar.gz",
        "reports/expanded.json",
        "reports/gate.json",
        "reports/corpus.json",
        "reports/full_path.json",
        "reports/checks.json",
        "logs/regular.log",
        "logs/sanitizers.log",
        "logs/clean_rebuild.log",
        "references/one.uha",
    ] {
        let p = root.join(name);
        fs::create_dir_all(p.parent().unwrap()).unwrap();
        fs::write(&p, name).unwrap();
        files.insert(name.into(), json!(sha256(name.as_bytes())));
    }
    let index = json!({"schema_version":1,"exact_cases":1,"references":{"expanded/one":"references/one.uha"},"files":files});
    let bytes = serde_json::to_vec(&index).unwrap();
    fs::write(root.join("baseline.json"), &bytes).unwrap();
    fs::write(root.join("published.json"), &bytes).unwrap();
    audit::verify(root, &root.join("published.json")).unwrap();
    fs::write(root.join("references/one.uha"), b"changed").unwrap();
    assert!(audit::verify(root, &root.join("published.json")).is_err());
    fs::write(root.join("references/one.uha"), b"references/one.uha").unwrap();
    fs::write(root.join("published.json"), b"{}").unwrap();
    assert!(audit::verify(root, &root.join("published.json")).is_err());
    for name in ["../outside", "/absolute", "a/../b", "a//b"] {
        assert!(uharc_dev::paths::checked(root, name).is_err());
    }
}
#[test]
#[ignore = "child fixture, invoked only by command_outcomes_and_timeouts"]
#[allow(clippy::zombie_processes)] // Deliberately orphan a pipe-owning child to test timeout cleanup.
fn child_fixture() {
    match std::env::var("UHARC_DEV_TEST_CHILD").as_deref() {
        Ok("sleep") => std::thread::sleep(Duration::from_secs(3)),
        Ok(mode @ ("descendant" | "orphan")) => {
            let mut child = Command::new(std::env::current_exe().unwrap())
                .args(["--ignored", "--exact", "child_fixture", "--nocapture"])
                .env("UHARC_DEV_TEST_CHILD", "sleep")
                .spawn()
                .unwrap();
            if mode == "descendant" {
                child.wait().unwrap();
            } else {
                std::process::exit(0);
            }
        }
        Ok("fail") => std::process::exit(7),
        _ => println!("child output"),
    }
}
#[test]
fn command_outcomes_and_timeouts() {
    for mode in ["pass", "fail", "sleep"] {
        let mut cmd = Command::new(std::env::current_exe().unwrap());
        cmd.args(["--ignored", "--exact", "child_fixture", "--nocapture"])
            .env("UHARC_DEV_TEST_CHILD", mode);
        let row = process::run(&mut cmd, Duration::from_millis(200)).unwrap();
        assert_eq!(row.timed_out, mode == "sleep");
        assert_eq!(row.success(), mode == "pass");
        if mode == "fail" {
            assert_eq!(row.exit_code, Some(7));
        }
    }
}
#[cfg(unix)]
#[test]
fn timeout_also_closes_descendant_output_pipes() {
    for mode in ["descendant", "orphan"] {
        let mut cmd = Command::new(std::env::current_exe().unwrap());
        cmd.args(["--ignored", "--exact", "child_fixture", "--nocapture"])
            .env("UHARC_DEV_TEST_CHILD", mode);
        let started = std::time::Instant::now();
        let row = process::run(&mut cmd, Duration::from_millis(100)).unwrap();
        assert!(row.timed_out, "{mode}");
        assert!(
            started.elapsed() < Duration::from_secs(1),
            "descendant pipes escaped timeout"
        );
    }
}
#[test]
fn full_path_contract_keeps_non_name_differences_fatal() {
    let mut comparison = serde_json::json!({"regions":{"payload":{"equal":true},"crc_table":{"equal":true},"attributes":{"equal":true}},"header_differences":{"names_unpacked_bytes":[1,2],"contents_checksum":[3,4]}});
    assert!(uharc_dev::parity::full_path_comparison(&comparison));
    comparison["regions"]["payload"]["equal"] = serde_json::json!(false);
    assert!(!uharc_dev::parity::full_path_comparison(&comparison));
    comparison["regions"]["payload"]["equal"] = serde_json::json!(true);
    comparison["header_differences"]["flags"] = serde_json::json!([0, 1]);
    assert!(!uharc_dev::parity::full_path_comparison(&comparison));
}
