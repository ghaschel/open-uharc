use std::{
    io::{self, Cursor, Read, Seek, SeekFrom},
    path::Path,
};
use uharc_core::{progress::NoProgress, shared::crc32};
use uharc_engine::archive::{ArchiveError, ArchiveReader, Header, ReadLimits, ReadOptions};
fn fixture(name: &str) -> Vec<u8> {
    std::fs::read(
        Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../tests/fixtures/rust-native/archive")
            .join(name),
    )
    .unwrap()
}
#[test]
fn independent_headers_password_sections_sfx_and_bounded_members() {
    for i in 0..4 {
        let raw = fixture(&format!("core-{i}.uha"));
        let h = Header::parse(&raw).unwrap();
        assert_eq!(
            (h.version, h.order, h.file_count, h.unpacked_size),
            (6, 0, 2, 8)
        );
        assert_eq!(h.offset, if i == 3 { 64 } else { 0 });
        assert_eq!(h.core_end(), raw.len());
        let mut reader = ArchiveReader::new(
            Cursor::new(raw.clone()),
            ReadOptions {
                password: (i != 0).then(|| b"secret".to_vec()),
                ..Default::default()
            },
        )
        .unwrap();
        assert!(!reader.metadata().present);
        assert_eq!(reader.members()[0].name, b"app/run");
        assert_eq!(reader.members()[1].name, b"app/run-copy");
        assert_eq!(reader.member(0, &mut NoProgress).unwrap(), [0, 1, 2, 255]);
        assert_eq!(reader.member(1, &mut NoProgress).unwrap(), [0, 1, 2, 255]);
        assert!(matches!(
            reader.member(2, &mut NoProgress),
            Err(ArchiveError::MemberIndex { index: 2 })
        ));
        if i != 0 {
            assert!(matches!(
                ArchiveReader::new(Cursor::new(raw.clone()), ReadOptions::default()),
                Err(ArchiveError::PasswordRequired)
            ));
            let wrong = ArchiveReader::new(
                Cursor::new(raw),
                ReadOptions {
                    password: Some(b"wrong".to_vec()),
                    ..Default::default()
                },
            );
            assert!(wrong.is_err() || wrong.unwrap().decode(&mut NoProgress).is_err());
        }
    }
}
#[test]
fn all_pinned_legacy_branches_verify_member_crcs() {
    for name in [
        "single_zeros_mr",
        "single_text_mz",
        "single_image_mx",
        "alz_mm_small_wav",
        "pwph_mx",
    ] {
        let raw = fixture(&format!("legacy-{name}.uha"));
        let password = if name == "pwph_mx" {
            b"secret".to_vec()
        } else {
            b"secret42".to_vec()
        };
        let mut reader = ArchiveReader::new(
            Cursor::new(raw),
            ReadOptions {
                password: Some(password),
                ..Default::default()
            },
        )
        .unwrap_or_else(|e| panic!("{name}: {e}"));
        assert_eq!(reader.header().version, 4);
        reader
            .decode(&mut NoProgress)
            .unwrap_or_else(|e| panic!("{name}: {e}"));
    }
}
fn remask(raw: &mut [u8], change: impl FnOnce(&mut [u8])) {
    let mut header = raw[..39].to_vec();
    for i in 0..31 {
        header[4 + i] ^= raw[37].wrapping_add((i * i) as u8);
    }
    change(&mut header);
    let crc = crc32::ieee(&header[4..35]) as u16;
    for i in 0..31 {
        header[4 + i] ^= (crc as u8).wrapping_add((i * i) as u8);
    }
    header[37..39].copy_from_slice(&crc.to_le_bytes());
    raw[..39].copy_from_slice(&header);
}
#[test]
fn truncated_tables_masking_size_limits_and_invalid_member_totals() {
    let raw = fixture("core-0.uha");
    for end in 0..raw.len() {
        assert!(
            ArchiveReader::new(Cursor::new(&raw[..end]), ReadOptions::default()).is_err(),
            "truncation {end}"
        );
    }
    for pos in 0..39 {
        let mut corrupt = raw.clone();
        corrupt[pos] ^= 1;
        assert!(
            ArchiveReader::new(Cursor::new(corrupt), ReadOptions::default()).is_err(),
            "header {pos}"
        );
    }
    for size in [0u32, 7, 9, u32::MAX] {
        let mut invalid = raw.clone();
        remask(&mut invalid, |h| {
            h[13..17].copy_from_slice(&size.to_le_bytes())
        });
        assert!(ArchiveReader::new(Cursor::new(invalid), ReadOptions::default()).is_err());
    }
    for limits in [
        ReadLimits {
            archive_bytes: raw.len() as u64 - 1,
            ..Default::default()
        },
        ReadLimits {
            decoded_bytes: 7,
            ..Default::default()
        },
        ReadLimits {
            members: 1,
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
    let mut invalid = raw.clone();
    invalid[39] ^= 1;
    let mut reader = ArchiveReader::new(Cursor::new(invalid), ReadOptions::default()).unwrap();
    assert!(matches!(
        reader.decode(&mut NoProgress),
        Err(ArchiveError::MemberChecksum { index: 0 })
    ));
    assert!(reader.decode(&mut NoProgress).is_err());
}
#[test]
fn source_io_failures_propagate_without_partial_reader() {
    struct Broken;
    impl Read for Broken {
        fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
            Err(io::ErrorKind::Interrupted.into())
        }
    }
    impl Seek for Broken {
        fn seek(&mut self, _: SeekFrom) -> io::Result<u64> {
            Err(io::ErrorKind::PermissionDenied.into())
        }
    }
    assert!(
        matches!(ArchiveReader::new(Broken, ReadOptions::default()), Err(ArchiveError::Io(e)) if e.kind() == io::ErrorKind::PermissionDenied)
    );
}

#[test]
fn store_validates_every_member_before_exposing_any_member() {
    let mut raw = fixture("core-0.uha");
    let header = Header::parse(&raw).unwrap();
    raw[header.data.start + 4] ^= 1;
    let mut reader = ArchiveReader::new(Cursor::new(raw), ReadOptions::default()).unwrap();
    for _ in 0..2 {
        assert!(matches!(
            reader.member(0, &mut NoProgress),
            Err(ArchiveError::MemberChecksum { index: 1 })
        ));
        assert!(matches!(
            reader.decoded_parts(&mut NoProgress),
            Err(ArchiveError::MemberChecksum { index: 1 })
        ));
    }
}

#[test]
fn store_bounds_decoded_bytes_without_consuming_trailing_packed_bytes() {
    let raw = fixture("core-0.uha");
    let header = Header::parse(&raw).unwrap();
    let mut short = raw.clone();
    short.remove(header.data.end - 1);
    remask(&mut short, |h| {
        h[17..21].copy_from_slice(&(header.packed_size - 1).to_le_bytes());
    });
    let mut reader = ArchiveReader::new(Cursor::new(short), ReadOptions::default()).unwrap();
    for _ in 0..2 {
        assert!(matches!(
            reader.decode(&mut NoProgress),
            Err(ArchiveError::Truncated)
        ));
    }
    let mut extra = raw;
    extra.splice(header.data.end..header.data.end, [0xba, 0xad, 0xf0, 0x0d]);
    remask(&mut extra, |h| {
        h[17..21].copy_from_slice(&(header.packed_size + 4).to_le_bytes());
    });
    let mut reader = ArchiveReader::new(Cursor::new(extra), ReadOptions::default()).unwrap();
    assert_eq!(
        reader.decode(&mut NoProgress).unwrap(),
        [0, 1, 2, 255, 0, 1, 2, 255]
    );
}
