//! Original 0.2/0.3 archives, source-file hashes and independent C expectations.
mod support;
use std::{collections::BTreeMap, fs};
use support::*;
use uharc_dev::sha256;

#[test]
fn original_early_archives_list_test_and_extract() {
    for (version, count) in [(2, 48), (3, 68)] {
        let base = root().join(format!(
            "tests/fixtures/rust-native/legacy{version:02}/archives"
        ));
        let manifest: serde_json::Value =
            serde_json::from_slice(&fs::read(base.join("manifest.json")).unwrap()).unwrap();
        let archives = manifest["archives"].as_array().unwrap();
        assert_eq!(archives.len(), count);
        for case in archives {
            let name = case["name"].as_str().unwrap();
            let archive = base.join(name);
            let raw = fs::read(&archive).unwrap();
            assert_eq!(raw.len() as u64, case["size"].as_u64().unwrap());
            assert_eq!(sha256(&raw), case["sha256"].as_str().unwrap(), "{name}");
            let work = Temp::new();
            let archive = archive.to_str().unwrap();
            let password = format!(
                "-pw{}",
                case["password"]
                    .as_str()
                    .filter(|p| !p.is_empty())
                    .unwrap_or("unused")
            );
            work.ok(&["l", "-y", "-d0", &password, archive]);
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
}

use std::io::Cursor;
use uharc_core::{
    decoders::{legacy02, legacy03},
    error::CodecError,
    progress::NoProgress,
    shared::crc32,
};
use uharc_engine::archive::{ArchiveError, ArchiveReader, Header, ReadLimits, ReadOptions};

fn archive(version: u8, name: &str) -> Vec<u8> {
    fs::read(root().join(format!(
        "tests/fixtures/rust-native/legacy{version:02}/archives/{name}"
    )))
    .unwrap()
}
fn reader(raw: &[u8]) -> Result<ArchiveReader<Cursor<&[u8]>>, ArchiveError> {
    ArchiveReader::new(Cursor::new(raw), ReadOptions::default())
}
fn remask(raw: &mut [u8], change: impl FnOnce(&mut [u8])) {
    let (encoded, check) = if raw[3] == 2 { (40, 44) } else { (36, 42) };
    let salt = raw[check];
    for i in 0..encoded {
        raw[4 + i] ^= salt.wrapping_add((i * i) as u8);
    }
    change(raw);
    let crc = crc32::ieee(&raw[4..4 + encoded]);
    for i in 0..encoded {
        raw[4 + i] ^= (crc as u8).wrapping_add((i * i) as u8);
    }
    let count = if raw[3] == 2 { 4 } else { 2 };
    raw[check..check + count].copy_from_slice(&crc.to_le_bytes()[..count]);
}

#[test]
fn early_headers_tables_limits_and_sfx_are_bounded() {
    for (version, name, length) in [(2, "R02ONE0.UHA", 48), (3, "single_one_m0.uha", 44)] {
        let raw = archive(version, name);
        for cut in 0..raw.len() {
            assert!(reader(&raw[..cut]).is_err(), "{name} cut {cut}");
        }
        for pos in 0..length {
            let mut bad = raw.clone();
            bad[pos] ^= 1;
            assert!(reader(&bad).is_err(), "{name} header {pos}");
        }
        let h = Header::parse(&raw).unwrap();
        for section in [h.crcs, h.names, h.attributes, h.attributes2] {
            let mut bad = raw.clone();
            // The first UHA03 range byte is a discarded stream marker.
            for byte in &mut bad[section.clone()] {
                *byte ^= 0x80;
            }
            assert!(reader(&bad).is_err(), "{name} section {section:?}");
        }
        for limits in [
            ReadLimits {
                archive_bytes: raw.len() as u64 - 1,
                ..Default::default()
            },
            ReadLimits {
                decoded_bytes: 0,
                ..Default::default()
            },
            ReadLimits {
                members: 0,
                ..Default::default()
            },
        ] {
            assert!(matches!(
                ArchiveReader::new(
                    Cursor::new(&raw),
                    ReadOptions {
                        limits,
                        ..Default::default()
                    }
                ),
                Err(ArchiveError::LimitExceeded(_))
            ));
        }
        let mut wrapped = vec![0; 128];
        wrapped[..2].copy_from_slice(b"MZ");
        wrapped[16..20].copy_from_slice(&[b'U', b'H', b'A', version]); // Invalid candidate before the real header.
        wrapped.extend_from_slice(&raw);
        let mut sfx = reader(&wrapped).unwrap();
        assert_eq!(sfx.header().offset, 128);
        assert_eq!(
            sfx.decode(&mut NoProgress).unwrap(),
            reader(&raw).unwrap().decode(&mut NoProgress).unwrap()
        );
    }
    // UHA02's table checksum is 32 bits, including its upper half.
    let mut raw = archive(2, "R02ONE0.UHA");
    remask(&mut raw, |plain| plain[43] ^= 1);
    assert!(matches!(
        reader(&raw),
        Err(ArchiveError::Checksum("directory tables"))
    ));
}

#[test]
fn early_name_tables_reject_structurally_impossible_sizes() {
    let original = archive(2, "R02ONE0.UHA");
    let header = Header::parse(&original).unwrap();
    let bound = 256 * (u32::from(header.directory_count) + header.file_count);
    for length in [bound + 1, 65_536] {
        let mut raw = original.clone();
        remask(&mut raw, |plain| {
            plain[24..28].copy_from_slice(&length.to_le_bytes())
        });
        assert!(
            matches!(reader(&raw), Err(ArchiveError::Invalid("directory tables"))),
            "length {length}"
        );
    }
}

#[test]
fn original_early_decoders_report_coarse_progress_for_every_family() {
    use uharc_core::progress::{ProgressEvent, ProgressSink, Stage};
    #[derive(Default)]
    struct Events(Vec<ProgressEvent>);
    impl ProgressSink for Events {
        fn update(&mut self, event: ProgressEvent) {
            self.0.push(event);
        }
    }
    for (version, names) in [
        (
            2,
            vec![
                "R02ONE0.UHA",
                "R02ONE1.UHA",
                "R02ONE2.UHA",
                "R02ONE3.UHA",
                "R02ONE4.UHA",
                "R02ONE5.UHA",
            ],
        ),
        (
            3,
            vec![
                "single_one_m0.uha",
                "single_one_mr.uha",
                "single_one_mw.uha",
                "single_one_mz.uha",
                "single_one_mx.uha",
                "single_one_m1.uha",
                "single_one_m2.uha",
                "single_one_m3.uha",
            ],
        ),
    ] {
        for name in names {
            let raw = archive(version, name);
            let mut archive = reader(&raw).unwrap();
            let size = u64::from(archive.header().unpacked_size);
            let packed = u64::from(archive.header().packed_size);
            let mut events = Events::default();
            archive.decode(&mut events).unwrap();
            assert_eq!(
                events.0,
                [
                    ProgressEvent {
                        stage: Stage::Decompressing,
                        completed: 0,
                        total: Some(size),
                        packed: 0
                    },
                    ProgressEvent {
                        stage: Stage::Decompressing,
                        completed: size,
                        total: Some(size),
                        packed
                    },
                ],
                "{name}"
            );
            events.0.clear();
            archive.decode(&mut events).unwrap();
            assert!(events.0.is_empty(), "cached decode {name}");
        }
    }
}

fn filtered_store_alias() -> Vec<u8> {
    let mut raw = archive(3, "single_image_m0.uha");
    let data = Header::parse(&raw).unwrap().data;
    assert!(uharc_core::shared::filter::forward_multimedia(
        &mut raw[data]
    ));
    remask(&mut raw, |plain| {
        plain[10] = 80;
        plain[9] = 2;
    });
    raw
}

#[test]
fn store_alias_restores_member_filters_like_the_independent_c_reference() {
    let raw = filtered_store_alias();
    let original = archive(3, "single_image_m0.uha");
    // This derived archive was independently extracted with the pinned legacy C
    // executable; both outputs equal the original fixture's 90,054-byte BMP.
    let expected = reader(&original)
        .unwrap()
        .decode(&mut NoProgress)
        .unwrap()
        .to_vec();
    let mut decoded = reader(&raw).unwrap();
    assert_eq!(decoded.decode(&mut NoProgress).unwrap(), expected);
    let work = Temp::new();
    work.write("alias.uha", raw);
    work.ok(&["t", "-y", "-d0", "alias.uha"]);
    work.ok(&["x", "-y", "-d0", "-tout", "alias.uha"]);
    assert_eq!(
        files(&work.path("out")).into_values().collect::<Vec<_>>(),
        [expected]
    );
}

#[test]
fn verbose_legacy_listing_uses_version_specific_codec_names() {
    for (version, name, codec) in [
        (2, "R02ONE1.UHA", "PPM/LZ"),
        (3, "single_one_mx.uha", "PPM"),
    ] {
        let work = Temp::new();
        work.write("input.uha", archive(version, name));
        let output = work.ok(&["l", "-y", "-d2", "input.uha"]);
        assert!(
            String::from_utf8_lossy(&output.stdout).contains(&format!("({codec}-mode)")),
            "{name}: {output:?}"
        );
    }
    let work = Temp::new();
    work.write("alias.uha", filtered_store_alias());
    let output = work.ok(&["l", "-y", "-d2", "alias.uha"]);
    assert!(
        String::from_utf8_lossy(&output.stdout).contains("(STORE-mode)"),
        "{output:?}"
    );
}

#[test]
fn store_alias_and_crc_password_ppm_failures_publish_no_files() {
    let raw = archive(3, "single_one_m0.uha");
    let mut alias = raw.clone();
    remask(&mut alias, |plain| {
        plain[10] = 80;
        plain[9] = 0xff;
    });
    let mut decoded = reader(&alias).unwrap();
    assert_eq!(decoded.header().codec_name(), "STORE");
    assert_eq!(
        decoded.decode(&mut NoProgress).unwrap(),
        reader(&raw).unwrap().decode(&mut NoProgress).unwrap()
    );
    for (version, name) in [(2, "R02ONE0.UHA"), (3, "single_one_m0.uha")] {
        let mut bad = archive(version, name);
        let data = Header::parse(&bad).unwrap().data;
        bad[data.start] ^= 0x80;
        let mut decoded = reader(&bad).unwrap();
        for _ in 0..2 {
            assert!(matches!(
                decoded.decode(&mut NoProgress),
                Err(ArchiveError::MemberChecksum { .. })
            ));
        }
        let work = Temp::new();
        work.write("bad.uha", bad);
        work.fails(&["x", "-y", "-d0", "-tout", "bad.uha"]);
        assert!(files(&work.path("out")).is_empty());
    }
    let work = Temp::new();
    work.write("locked.uha", archive(3, "pwph_m2.uha"));
    work.fails(&["x", "-y", "-d0", "-pwwrong", "-tout", "locked.uha"]);
    assert!(files(&work.path("out")).is_empty());
    let work = Temp::new();
    work.write("locked.uha", archive(3, "pwph_mx.uha"));
    work.fails(&["x", "-y", "-d0", "-pwwrong", "-tout", "locked.uha"]);
    assert!(files(&work.path("out")).is_empty());
    let mut corrupt = archive(3, "single_one_mx.uha");
    let data = Header::parse(&corrupt).unwrap().data;
    corrupt[data.start + 1..data.end].fill(0);
    work.write("corrupt.uha", corrupt);
    work.fails(&["x", "-y", "-d0", "-tout", "corrupt.uha"]);
    assert!(files(&work.path("out")).is_empty());
}

#[test]
fn early_decoders_reset_after_errors_and_keep_output_canaries() {
    let mut decoder = legacy03::LegacyDecoder::default();
    for name in [
        "single_text_mz.uha",
        "single_random_mw.uha",
        "single_text_m2.uha",
        "single_text_mx.uha",
        "single_random_mx.uha",
        "single_zeros_mx.uha",
    ] {
        let raw = archive(3, name);
        let h = Header::parse(&raw).unwrap();
        let mut validated = reader(&raw).unwrap();
        let expected = validated.decode(&mut NoProgress).unwrap();
        let ends = [h.unpacked_size];
        for _ in 0..2 {
            let mut out = vec![0xaa; expected.len() + 2];
            assert!(
                decoder
                    .decode(
                        &raw[h.data.start..h.data.start + 1],
                        &mut out[1..=expected.len()],
                        h.order,
                        &ends
                    )
                    .is_err()
            );
            decoder
                .decode(
                    &raw[h.data.clone()],
                    &mut out[1..=expected.len()],
                    h.order,
                    &ends,
                )
                .unwrap();
            assert_eq!(&out[1..=expected.len()], expected);
            assert_eq!((out[0], out[out.len() - 1]), (0xaa, 0xaa));
        }
        assert!(
            decoder
                .decode(&raw[h.data], &mut [0; 4], h.order, &[4, 3])
                .is_err()
        );
    }
    assert_eq!(
        decoder.decode(&[], &mut [], 81, &[]),
        Err(CodecError::UnsupportedOrder(81))
    );
    let raw = archive(3, "single_one_mx.uha");
    let h = Header::parse(&raw).unwrap();
    let mut validated = reader(&raw).unwrap();
    let expected = validated.decode(&mut NoProgress).unwrap();
    // Derived one-byte witness checks all supported dictionary sizes. These are
    // not additional independently generated original-method fixtures.
    for order in 22..=35 {
        let mut out = [0xaa; 3];
        decoder
            .decode(&raw[h.data.clone()], &mut out[1..2], order, &[1])
            .unwrap();
        assert_eq!(&out[1..2], expected);
        assert_eq!((out[0], out[2]), (0xaa, 0xaa));
    }
    for cut in 0..h.data.len() {
        let mut out = [0xaa; 3];
        let result = decoder.decode(
            &raw[h.data.start..h.data.start + cut],
            &mut out[1..2],
            h.order,
            &[1],
        );
        if cut < 5 {
            assert!(result.is_err());
        }
        if result.is_ok() {
            assert_eq!(&out[1..2], expected);
        }
        // Arithmetic coders may leave trailer bytes unread; a successful short
        // prefix must still yield the independently validated byte.
        assert_eq!((out[0], out[2]), (0xaa, 0xaa));
    }
    // Deterministic malformed streams: safe bounded slices in every implemented family.
    let mut seed = 0x1b39d723u32;
    for _ in 0..48 {
        let input: [u8; 48] = std::array::from_fn(|_| {
            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
            (seed >> 24) as u8
        });
        for version in [2, 3] {
            let orders: &[u8] = if version == 2 {
                &[0, 1, 2, 8, 20, 32]
            } else {
                &[0, 1, 2, 8, 22, 28, 35, 36, 50, 64, 78, 79, 80]
            };
            for &order in orders {
                let mut out = [0xaa; 66];
                let _ = if version == 2 {
                    legacy02::decode(&input, &mut out[1..65], order)
                } else {
                    decoder.decode(&input, &mut out[1..65], order, &[64])
                };
                assert_eq!((out[0], out[65]), (0xaa, 0xaa));
            }
        }
    }
}

#[test]
fn independent_early_archive_jobs_do_not_share_model_or_password_state() {
    std::thread::scope(|scope| {
        let jobs: Vec<_> = [
            (2, "R02EXE2.UHA"),
            (2, "R02MED3.UHA"),
            (3, "lzp_small_md1.uha"),
            (3, "pwph_m2.uha"),
            (3, "pwph_mx.uha"),
            (3, "single_sound_mx.uha"),
        ]
        .into_iter()
        .map(|(version, name)| {
            scope.spawn(move || {
                let raw = archive(version, name);
                let options = ReadOptions {
                    password: Some(b"secret".to_vec()),
                    ..Default::default()
                };
                let mut decoded = ArchiveReader::new(Cursor::new(&raw), options).unwrap();
                let first = sha256(decoded.decode(&mut NoProgress).unwrap());
                assert_eq!(sha256(decoded.decode(&mut NoProgress).unwrap()), first);
            })
        })
        .collect();
        for job in jobs {
            job.join().unwrap();
        }
    });
}
