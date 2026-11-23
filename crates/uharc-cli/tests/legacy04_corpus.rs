//! Entire original 0.4 corpus, including the 14 historical PPM regressions.
mod support;
use std::{collections::BTreeMap, fs};
use support::*;
use uharc_dev::sha256;

#[test]
fn all_103_original_archives_test_and_extract_the_independent_c_tree() {
    let base = root().join("tests/fixtures/rust-native/legacy04/archives");
    let manifest: serde_json::Value =
        serde_json::from_slice(&fs::read(base.join("manifest.json")).unwrap()).unwrap();
    let archives = manifest["archives"].as_array().unwrap();
    assert_eq!(archives.len(), 103);
    for case in archives {
        let name = case["name"].as_str().unwrap();
        let archive = base.join(name);
        let raw = fs::read(&archive).unwrap();
        assert_eq!(raw.len() as u64, case["size"].as_u64().unwrap());
        assert_eq!(sha256(&raw), case["sha256"].as_str().unwrap(), "{name}");
        let work = Temp::new();
        let archive = archive.to_str().unwrap();
        let password = format!("-pw{}", case["password"].as_str().unwrap());
        work.ok(&["t", "-y", "-d0", &password, archive]);
        work.ok(&["x", "-y", "-d0", &password, "-tout", archive]);
        let actual: BTreeMap<_, _> = files(&work.path("out"))
            .into_iter()
            .map(|(p, data)| (p.to_str().unwrap().replace('\\', "/"), sha256(&data)))
            .collect();
        let expected: BTreeMap<_, _> = case["expected_files_sha256"]
            .as_object()
            .unwrap()
            .iter()
            .map(|(name, hash)| (name.clone(), hash.as_str().unwrap().to_owned()))
            .collect();
        assert_eq!(actual, expected, "{name}");
    }
}
