use super::*;
use uharc_dev::paths::Scratch;

fn root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("../..")
}
fn case(name: &str) -> Case {
    select_cases(&[name.into()]).unwrap()[0]
}
fn source_fixture_for(base: &Path, large: bool) -> Value {
    let selected = case(if large {
        "alz3-32m-mozilla-encode"
    } else {
        "lz78-encode"
    });
    let fixture = if large { "alz3-large" } else { "lz78" };
    let directory = root().join("tests/fixtures/rust-native/codec-timing");
    let folder = if large {
        "inputs/mozilla-full"
    } else {
        "inputs/mixed-12m"
    };
    let bytes = fs::read(directory.join(format!("{fixture}.uha"))).unwrap();
    let manifest: Value =
        serde_json::from_slice(&fs::read(directory.join("manifest.json")).unwrap()).unwrap();
    assert_eq!(sha256(&bytes), manifest["cases"][fixture]["archive_sha256"]);
    let plain = [255];
    assert_eq!(sha256(&plain), manifest["input_sha256"]);
    fs::create_dir_all(base.join(selected.workload)).unwrap();
    fs::create_dir_all(base.join(folder)).unwrap();
    fs::write(base.join(selected.workload).join("baseline.uha"), &bytes).unwrap();
    fs::write(base.join(folder).join("data.bin"), plain).unwrap();
    let source = json!({"schema_version":2,"status":"complete","cases":[{
        "name":selected.workload,"status":"complete","flags":selected.flags(),"input_bytes":1,
        "normalized_archive_sha256":sha256(&comparator::parse(&bytes).unwrap().normalized),
        "inputs":{"data.bin":{"bytes":1,"sha256":sha256(&plain)}}
    }]});
    fs::write(
        base.join("results.json"),
        serde_json::to_vec(&source).unwrap(),
    )
    .unwrap();
    source
}
fn source_fixture(base: &Path) -> Value {
    source_fixture_for(base, false)
}
#[test]
fn full_mozilla_selector_uses_large_workload_directory_and_options() {
    let work = Scratch::new("uha-codec-large").unwrap();
    let source = source_fixture_for(work.path(), true);
    for name in ["alz3-32m-mozilla-encode", "alz3-32m-mozilla-decode"] {
        let selected = case(name);
        let data = prepare(work.path(), &source, selected).unwrap();
        verify(selected, &data, &run(selected, &data).unwrap()).unwrap();
    }
}
#[test]
fn rejects_unknown_and_duplicate_selectors_before_timing() {
    for names in [
        vec!["store-encode".into()],
        vec!["alz4-decode".into()],
        vec!["ppm-encode".into(), "ppm-encode".into()],
    ] {
        assert!(select_cases(&names).is_err());
    }
}
#[test]
fn refuses_incomplete_or_unsupported_report() {
    let work = Scratch::new("uha-codec-source").unwrap();
    for source in [
        json!({"schema_version":2,"status":"running"}),
        json!({"schema_version":1,"status":"complete"}),
    ] {
        fs::write(
            work.path().join("results.json"),
            serde_json::to_vec(&source).unwrap(),
        )
        .unwrap();
        assert!(read_source(work.path()).is_err());
    }
}
#[test]
fn original_archive_preparation_and_both_directions_agree() {
    let work = Scratch::new("uha-codec-reference").unwrap();
    source_fixture(work.path());
    let source = read_source(work.path()).unwrap();
    for name in ["lz78-encode", "lz78-decode"] {
        let selected = case(name);
        let data = prepare(work.path(), &source, selected).unwrap();
        verify(selected, &data, &run(selected, &data).unwrap()).unwrap();
        assert!(verify(selected, &data, b"wrong").is_err());
    }
}
#[test]
fn refuses_tampered_inputs_archives_options_and_coverage() {
    let work = Scratch::new("uha-codec-tamper").unwrap();
    let source = source_fixture(work.path());
    let selected = case("lz78-encode");
    fs::write(work.path().join("inputs/mixed-12m/data.bin"), [254]).unwrap();
    assert!(
        prepare(work.path(), &source, selected)
            .err()
            .expect("tampered input must fail")
            .to_string()
            .contains("independent pin")
    );
    fs::write(work.path().join("inputs/mixed-12m/data.bin"), [255]).unwrap();
    for change in 0..5 {
        let mut bad = source.clone();
        match change {
            0 => bad["cases"][0]["flags"] = json!(["-mw", "-mm-"]),
            1 => bad["cases"][0]["status"] = json!("running"),
            2 => bad["cases"][0]["inputs"]["extra"] = json!({"bytes":0,"sha256":sha256(&[])}),
            3 => bad["cases"][0]["normalized_archive_sha256"] = json!("invalid"),
            _ => {
                let row = bad["cases"][0].clone();
                bad["cases"].as_array_mut().unwrap().push(row);
            }
        }
        assert!(prepare(work.path(), &bad, selected).is_err());
    }
    let archive = work.path().join("mw/baseline.uha");
    let mut raw = fs::read(&archive).unwrap();
    *raw.last_mut().unwrap() ^= 1;
    fs::write(archive, raw).unwrap();
    assert!(prepare(work.path(), &source, selected).is_err());
}
fn payload_fixture(
    selected: Case,
    folder: &str,
    name: &str,
    order: u8,
    family: u8,
    ends: Vec<u32>,
) -> Prepared {
    let directory = root().join("tests/fixtures/rust-native").join(folder);
    let mut plain = fs::read(directory.join(format!("{name}.input"))).unwrap();
    let packed = fs::read(directory.join(format!("{name}.packed"))).unwrap();
    let decoder = DecoderOptions::from_header(6, family, order).unwrap();
    let profile = if selected.mode == CompressionMode::Ppm {
        Some(PpmTextProfile::from_members(&plain, &ends).unwrap())
    } else {
        None
    };
    let mut start = 0;
    for end in ends
        .iter()
        .copied()
        .map(|n| n as usize)
        .chain(std::iter::once(plain.len()))
    {
        forward_filter(
            &mut plain[start..end],
            &FilterOptions {
                flags: decoder.filters,
                ppm_byte_swap: selected.mode == CompressionMode::Ppm,
                legacy04: false,
            },
        )
        .unwrap();
        start = end;
    }
    let encoder = EncoderOptions {
        mode: selected.mode,
        dictionary: DictionarySetting::Limit(decoder.order.dictionary_size().unwrap()),
        ..Default::default()
    };
    Prepared {
        plain,
        packed,
        ends,
        decoder,
        encoder,
        profile,
        filter_seconds: 0.0,
        classification_seconds: 0.0,
        archive_sha256: String::new(),
    }
}
#[test]
fn all_alz_levels_and_ppm_dispatch_match_frozen_payloads() {
    for level in 1..=3 {
        let name = format!("pattern-alphabet-m{level}");
        for direction in ["encode", "decode"] {
            let selected = case(&format!("alz{level}-{direction}"));
            let data = payload_fixture(
                selected,
                "alz/decode",
                &name,
                43 + (level - 1) * 16,
                1,
                vec![4096],
            );
            verify(selected, &data, &run(selected, &data).unwrap()).unwrap();
        }
    }
    for (name, order, size) in [
        ("pattern-alphabet-mx", 27, 4096),
        ("media-wav16-mx-on", 30, 32812),
    ] {
        for direction in ["encode", "decode"] {
            let selected = case(&format!("ppm-{direction}"));
            let data = payload_fixture(selected, "ppm", name, order, 1, vec![size]);
            verify(selected, &data, &run(selected, &data).unwrap()).unwrap();
        }
    }
}
#[test]
fn lzp_dispatch_keeps_independent_fixture_equality() {
    for direction in ["encode", "decode"] {
        let selected = case(&format!("lzp-{direction}"));
        let data = payload_fixture(selected, "lzp", "wrap", 8, 0, vec![]);
        verify(selected, &data, &run(selected, &data).unwrap()).unwrap();
    }
}
#[test]
fn rle_dispatch_matches_nonempty_frozen_c_oracle() {
    let raw = fs::read(root().join("tests/fixtures/rust-native/raw-codecs/oracle.bin")).unwrap();
    assert_eq!(&raw[..8], b"UHRAW001");
    let mut pos = 12;
    // Four byte values per length: the thirteenth case is a three-zero run.
    for index in 0..13 {
        let size = u32::from_le_bytes(raw[pos..pos + 4].try_into().unwrap()) as usize;
        pos += 16; // input length and three CRC values
        let packed_size = u32::from_le_bytes(raw[pos..pos + 4].try_into().unwrap()) as usize;
        pos += 4;
        let packed = raw[pos..pos + packed_size].to_vec();
        pos += packed_size;
        if index == 12 {
            assert_eq!(size, 3);
            for direction in ["encode", "decode"] {
                let selected = case(&format!("rle-{direction}"));
                let data = Prepared {
                    plain: vec![0; 3],
                    packed: packed.clone(),
                    ends: vec![3],
                    decoder: DecoderOptions::from_header(6, 0, 1).unwrap(),
                    encoder: selected.encoder().unwrap(),
                    profile: None,
                    filter_seconds: 0.0,
                    classification_seconds: 0.0,
                    archive_sha256: String::new(),
                };
                verify(selected, &data, &run(selected, &data).unwrap()).unwrap();
            }
        }
        for size in [0, 1, 2, 3, 16, 257] {
            pos += 4 + size;
        }
    }
}
