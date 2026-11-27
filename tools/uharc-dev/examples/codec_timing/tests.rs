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

#[test]
fn safe_probe_both_paths_preserve_wrapping_tail_and_guard_bytes() {
    use neon_probe::Kernel::*;
    let input = [0, 1, 2, 3, 32767, 32768, 65534, 65535, 255, 256, 257];
    let expected = [0, 1, 1, 2, 16384, 16384, 32767, 0, 128, 128, 129];
    for kernel in [Portable, Chunks] {
        let mut output = [0xa5a5; 15];
        kernel.apply(&input, &mut output[2..13]).unwrap();
        assert_eq!(&output[2..13], &expected);
        assert_eq!(&output[..2], &[0xa5a5; 2]);
        assert_eq!(&output[13..], &[0xa5a5; 2]);
    }
}

#[test]
fn safe_probe_exhausts_u16_values_without_rounding_or_saturation_changes() {
    let input: Vec<u16> = (0..=u16::MAX).collect();
    // Widen before modular arithmetic: independent of each kernel's u16 implementation.
    let expected: Vec<u16> = input
        .iter()
        .map(|&v| (((u32::from(v) + 1) % 65536) / 2) as u16)
        .collect();
    for kernel in [neon_probe::Kernel::Portable, neon_probe::Kernel::Chunks] {
        let mut output = vec![123; input.len()];
        kernel.apply(&input, &mut output).unwrap();
        assert_eq!(output, expected);
    }
}

#[test]
fn safe_probe_handles_empty_unaligned_and_chunk_boundaries() {
    for offset in 0..16 {
        for length in (0..=33).chain([63, 64, 65, 255, 256, 257, 4096]) {
            let input: Vec<u16> = (0..offset + length + 16)
                .map(|i| (i * 40503 + 17) as u16)
                .collect();
            let selected = &input[offset..offset + length];
            let expected: Vec<u16> = selected
                .iter()
                .map(|&v| (((u32::from(v) + 1) % 65536) / 2) as u16)
                .collect();
            for kernel in [neon_probe::Kernel::Portable, neon_probe::Kernel::Chunks] {
                let mut output = vec![0xa5a5; input.len()];
                for _ in 0..2 {
                    kernel
                        .apply(selected, &mut output[offset..offset + length])
                        .unwrap();
                    assert_eq!(&output[offset..offset + length], expected);
                    assert!(
                        output[..offset]
                            .iter()
                            .chain(&output[offset + length..])
                            .all(|&v| v == 0xa5a5)
                    );
                }
            }
        }
    }
}

#[test]
fn safe_probe_rejects_length_mismatch_before_mutating_output() {
    for kernel in [neon_probe::Kernel::Portable, neon_probe::Kernel::Chunks] {
        for (input_len, output_len) in [(0, 1), (1, 0), (7, 8), (8, 7), (16, 17)] {
            let input = vec![u16::MAX; input_len];
            let mut output = vec![0xa5a5; output_len];
            assert!(kernel.apply(&input, &mut output).is_err());
            assert!(output.iter().all(|&v| v == 0xa5a5));
        }
    }
}

#[test]
fn safe_probe_report_separates_warmups_alternates_pairs_and_refuses_overwrite() {
    let work = Scratch::new("uha-neon-probe-report").unwrap();
    let output = work.path().join("probe.json");
    let args = [output.as_os_str().to_owned(), "2".into(), "1".into()];
    neon_probe::run(&args).unwrap();
    let before = fs::read(&output).unwrap();
    let report: Value = serde_json::from_slice(&before).unwrap();
    assert_eq!(report["status"], "complete");
    assert_eq!(report["pairs"], 2);
    let cases = report["cases"].as_array().unwrap();
    let one = cases
        .iter()
        .find(|row| row["length_u16"] == 1 && row["offset_u16"] == 0)
        .unwrap();
    assert_eq!(one["input_u16le_sha256"], sha256(&[17, 0]));
    assert_eq!(one["output_u16le_sha256"], sha256(&[9, 0]));
    assert!(cases.iter().any(|row| row["length_u16"] == 0));
    assert!(
        cases
            .iter()
            .any(|row| row["length_u16"] == 17 && row["offset_u16"] == 1)
    );
    for row in report["cases"].as_array().unwrap() {
        assert_eq!(row["warmups"].as_array().unwrap().len(), 2);
        assert_eq!(row["samples"].as_array().unwrap().len(), 2);
        assert_eq!(row["samples"][0][0]["kernel"], "portable");
        assert_eq!(row["samples"][0][1]["kernel"], "chunks");
        assert_eq!(row["samples"][1][0]["kernel"], "chunks");
        assert_eq!(row["samples"][1][1]["kernel"], "portable");
        for sample in row["warmups"].as_array().unwrap().iter().chain(
            row["samples"]
                .as_array()
                .unwrap()
                .iter()
                .flat_map(|p| p.as_array().unwrap()),
        ) {
            assert_eq!(sample["verified"], true);
            assert_eq!(sample["iterations"], 1);
            assert!(sample["seconds"].as_f64().unwrap() >= 0.0);
        }
    }
    assert!(neon_probe::run(&args).is_err());
    assert_eq!(fs::read(&output).unwrap(), before);
}

#[test]
fn safe_probe_rejects_invalid_arguments_without_creating_a_report() {
    let work = Scratch::new("uha-neon-probe-args").unwrap();
    let output = work.path().join("probe.json");
    for values in [
        vec!["0", "1"],
        vec!["1", "0"],
        vec!["oops", "1"],
        vec!["1"],
        vec!["1", "1", "extra"],
    ] {
        let mut args = vec![output.as_os_str().to_owned()];
        args.extend(values.into_iter().map(OsString::from));
        assert!(neon_probe::run(&args).is_err());
        assert!(!output.exists());
    }
}
