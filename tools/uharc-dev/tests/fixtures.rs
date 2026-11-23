use serde_json::json;
use std::{fs, path::Path};
use uharc_core::shared::filter;
use uharc_dev::fixtures::{generate, unhex, write_pinned};
#[test]
fn deterministic_boundaries_seeded_noise_and_media_headers() {
    assert_eq!(
        generate(&json!({"kind":"cycle","size":260})).unwrap(),
        (0..=255).chain(0..4).collect::<Vec<_>>()
    );
    assert_eq!(
        generate(&json!({"kind":"repeat","size":7,"hex":"414243"})).unwrap(),
        b"ABCABCA"
    );
    assert!(
        generate(&json!({"kind":"repeat","size":0,"hex":"ff"}))
            .unwrap()
            .is_empty()
    );
    let expected=unhex("76108f84396dc2d72ce275fdb0e0ef37b229b2898bf5a31d576fea11a766a42b70bed0fe3b332b7b0468b742e709ccafb169be47b6ebdd993b030e9ad5afbc").unwrap();
    assert_eq!(
        generate(&json!({"kind":"noise","size":63,"seed":7})).unwrap(),
        expected
    );
    assert_eq!(
        generate(&json!({"kind":"noise","size":8,"seed":7})).unwrap(),
        expected[..8]
    );
    assert_ne!(
        generate(&json!({"kind":"noise","size":63,"seed":8})).unwrap(),
        expected
    );
    let wav = generate(&json!({"kind":"wave","frames":1024,"channels":2,"bits":16})).unwrap();
    assert_eq!(wav.len(), 44 + 4096);
    assert_eq!(&wav[..4], b"RIFF");
    assert_eq!(
        u32::from_le_bytes(wav[4..8].try_into().unwrap()) as usize,
        wav.len() - 8
    );
    let bmp = generate(&json!({"kind":"bmp","width":3,"height":2})).unwrap();
    assert_eq!(bmp.len(), 54 + 24);
    assert_eq!(
        u32::from_le_bytes(bmp[2..6].try_into().unwrap()) as usize,
        bmp.len()
    );
    let near =
        generate(&json!({"kind":"wave","frames":1024,"channels":2,"bits":16,"near_miss":true}))
            .unwrap();
    assert_eq!(near[4..], wav[4..]);
    assert_ne!(near[..4], wav[..4]);
    for bad in [
        json!({"kind":"unknown"}),
        json!({"kind":"noise","size":-1}),
        json!({"kind":"repeat","size":1,"hex":""}),
        json!({"kind":"wave","frames":1,"channels":3,"bits":16}),
        json!({"kind":"noise","size":true}),
        json!({"kind":"noise","seed":-1}),
    ] {
        assert!(generate(&bad).is_err(), "{bad}");
    }
}
#[test]
fn existing_fixture_bytes_are_never_replaced() {
    let dir = std::env::temp_dir().join(format!("uha-pins-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let path = dir.join("fixture.bin");
    write_pinned(&path, b"expected").unwrap();
    write_pinned(&path, b"expected").unwrap();
    fs::write(&path, b"corrupted").unwrap();
    assert!(write_pinned(&path, b"expected").is_err());
    assert_eq!(fs::read(&path).unwrap(), b"corrupted");
    fs::remove_dir_all(dir).unwrap();
}
#[test]
fn generated_media_activates_filters_and_near_misses_bypass() {
    for mut spec in [
        json!({"kind":"wave","frames":8192,"channels":1,"bits":8}),
        json!({"kind":"wave","frames":8192,"channels":2,"bits":16}),
        json!({"kind":"bmp","width":65,"height":65}),
    ] {
        for near in [false, true] {
            spec["near_miss"] = json!(near);
            let data = generate(&spec).unwrap();
            let mut actual = data.clone();
            filter::forward_multimedia(&mut actual);
            assert_eq!(actual == data, near);
            filter::restore_multimedia(&mut actual);
            assert_eq!(actual, data);
        }
    }
    for near in [false, true] {
        for swap in [false, true] {
            let data = generate(&json!({"kind":"x86","size":16384,"near_miss":near})).unwrap();
            let mut actual = data.clone();
            assert_eq!(
                filter::forward_executable(&mut actual, swap).unwrap(),
                !near
            );
            assert_eq!(actual == data, near);
            filter::restore_executable(&mut actual, swap).unwrap();
            assert_eq!(actual, data);
        }
    }
}
#[test]
fn portable_manifest_recipes_match_all_86_independently_pinned_hashes() {
    let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
    let mut checked = 0;
    for suite in ["expanded", "gate", "corpus"] {
        let manifest: serde_json::Value = serde_json::from_slice(
            &fs::read(root.join(format!("tests/fixtures/parity/{suite}.json"))).unwrap(),
        )
        .unwrap();
        for (name, recipe) in manifest["generated_inputs"]
            .as_object()
            .into_iter()
            .flatten()
        {
            // LZ78 imports have their own 26-case CLI fixture test; tail-variant
            // recipes depend on another input and belong to manifest preparation.
            if let Some(spec) = recipe.get("recipe").filter(|s| {
                matches!(
                    s["kind"].as_str(),
                    Some("cycle" | "repeat" | "noise" | "mixed" | "wave" | "bmp" | "x86")
                )
            }) {
                let data = generate(spec).unwrap();
                assert_eq!(data.len() as u64, recipe["bytes"].as_u64().unwrap());
                assert_eq!(
                    uharc_dev::sha256(&data),
                    manifest["input_sha256"][name],
                    "{name}"
                );
                checked += 1;
            }
        }
        for case in manifest["cases"]
            .as_array()
            .unwrap()
            .iter()
            .filter(|c| c["group"] == "solid-ties")
        {
            let sources: Vec<_> = manifest["input_sets"][case["inputs"].as_str().unwrap()]
                .as_object()
                .unwrap()
                .values()
                .filter(|s| {
                    manifest["generated_inputs"][s.as_str().unwrap()]["bytes"]
                        .as_u64()
                        .is_some_and(|n| n > 0)
                })
                .collect();
            let sizes: std::collections::BTreeSet<_> = sources
                .iter()
                .map(|s| {
                    manifest["generated_inputs"][s.as_str().unwrap()]["bytes"]
                        .as_u64()
                        .unwrap()
                })
                .collect();
            assert_eq!(sizes.len(), 1);
            let hashes: std::collections::BTreeSet<_> = sources
                .iter()
                .map(|s| {
                    manifest["input_sha256"][s.as_str().unwrap()]
                        .as_str()
                        .unwrap()
                })
                .collect();
            assert!(hashes.len() > 1);
            assert!(sources.len() > hashes.len());
        }
    }
    assert_eq!(checked, 86);
}
