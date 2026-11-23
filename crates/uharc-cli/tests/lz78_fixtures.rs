//! Same LCG, boundary lengths and dictionary sizes as the original LZ78 suite.
mod support;
use std::{collections::BTreeMap, fs, path::PathBuf};
use support::*;
use uharc_dev::sha256;
fn noise(size: usize, alphabet: u32) -> Vec<u8> {
    let mut state = 0x1234_5678u32;
    (0..size)
        .map(|_| {
            state = state.wrapping_mul(1664525).wrapping_add(1013904223);
            ((state >> 24) % alphabet) as u8
        })
        .collect()
}
#[test]
fn original_payloads_and_cli_roundtrips_cover_all_lz78_boundaries() {
    let directory = root().join("tests/fixtures/lz78");
    let manifest: serde_json::Value =
        serde_json::from_slice(&fs::read(directory.join("manifest.json")).unwrap()).unwrap();
    let mut cases = vec![
        ("one".to_owned(), 1, vec![("data.bin", vec![255])]),
        (
            "equal_size".to_owned(),
            1,
            vec![("data.bin", b"AAA".to_vec())],
        ),
        (
            "kwkwk".to_owned(),
            1,
            vec![("data.bin", b"ABABABA".repeat(100))],
        ),
        (
            "alphabet".to_owned(),
            1,
            vec![("data.bin", (0..=255).cycle().take(256 * 30).collect())],
        ),
        (
            "random".to_owned(),
            32,
            vec![("data.bin", noise(65536, 256))],
        ),
        (
            "long_phrase".to_owned(),
            32,
            vec![("data.bin", b"ABC".repeat(150000))],
        ),
        (
            "mixed".to_owned(),
            32,
            vec![(
                "data.bin",
                fs::read(root().join("corpus/input/mixed.bin")).unwrap(),
            )],
        ),
        (
            "solid".to_owned(),
            4,
            vec![
                ("a.bin", noise(10000, 8)),
                ("b.bin", b"hi!".repeat(9000)),
                ("empty", vec![]),
            ],
        ),
        ("empty".to_owned(), 1, vec![("empty", vec![])]),
        (
            "embedded_runs".to_owned(),
            4,
            vec![(
                "data.bin",
                [
                    noise(4096, 8),
                    vec![b'A'; 300],
                    vec![b'B'; 1000],
                    noise(4096, 256),
                    vec![b'Z'; 70145],
                    b"CDE".repeat(7000),
                ]
                .concat(),
            )],
        ),
    ];
    for n in [255, 256, 257, 511, 512, 4607, 4608, 70143, 70144, 70145] {
        cases.push((format!("run_{n}"), 1, vec![("data.bin", vec![0x91; n])]));
    }
    for kb in [1, 2, 4, 8, 16, 32] {
        cases.push((
            format!("prune_{kb}"),
            kb,
            vec![("data.bin", noise(400000, 8))],
        ));
    }
    assert_eq!(cases.len(), manifest["cases"].as_object().unwrap().len());
    for (name, kb, sources) in cases {
        let work = Temp::new();
        let saved = &manifest["cases"][&name];
        let reference = fs::read(directory.join(format!("{name}.uha"))).unwrap();
        assert_eq!(sha256(&reference), saved["archive_sha256"]);
        let expected: BTreeMap<_, _> = sources
            .into_iter()
            .map(|(n, d)| {
                assert_eq!(sha256(&d), saved["input_sha256"][n]);
                work.write(n, &d);
                (PathBuf::from(n), d)
            })
            .collect();
        work.write("original.uha", reference);
        work.ok(&["e", "-y", "-o+", "-d0", "-tfrom-original", "original.uha"]);
        assert_eq!(
            files(&work.path("from-original")),
            expected,
            "{name} decode"
        );
        let dictionary = format!("-md{kb}");
        let mut args = vec![
            "a",
            "-mw",
            &dictionary,
            "-mm-",
            "-p-",
            "-d0",
            "-y",
            "native.uha",
        ];
        args.extend(expected.keys().map(|p| p.to_str().unwrap()));
        work.ok(&args);
        work.ok(&["e", "-y", "-o+", "-d0", "-troundtrip", "native.uha"]);
        assert_eq!(files(&work.path("roundtrip")), expected, "{name} encode");
        if name == "long_phrase" {
            assert!(fs::metadata(work.path("native.uha")).unwrap().len() <= 10000);
        }
    }
}
