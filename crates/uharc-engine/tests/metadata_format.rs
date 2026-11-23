//! Port of tests/test_metadata_format.c, backed by independent C fixtures.
use std::{io::Cursor, path::Path};
use uharc_core::{progress::NoProgress, shared::crc32};
use uharc_engine::{
    archive::{ArchiveError, ArchiveReader, Header, ReadOptions},
    metadata::format::*,
};
fn fixture(name: &str) -> Vec<u8> {
    std::fs::read(
        Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../tests/fixtures/rust-native/archive")
            .join(name),
    )
    .unwrap()
}
fn read(raw: &[u8], password: Option<&[u8]>) -> Result<Metadata, ArchiveError> {
    Metadata::read(raw, &Header::parse(raw)?, password)
}
fn plain_reader() -> ArchiveReader<Cursor<Vec<u8>>> {
    ArchiveReader::new(
        Cursor::new(fixture("metadata-0.uha")),
        ReadOptions::default(),
    )
    .unwrap()
}
#[test]
fn independent_metadata_signed_times_binary_attributes_encryption_and_sfx() {
    for i in 0..4 {
        let mut raw = fixture(&format!("metadata-{i}.uha"));
        let password = (i != 0).then_some(b"secret".as_slice());
        let mut reader = ArchiveReader::new(
            Cursor::new(raw.clone()),
            ReadOptions {
                password: password.map(Vec::from),
                ..Default::default()
            },
        )
        .unwrap();
        let m = reader.metadata();
        assert!(m.present);
        assert_eq!(m.records.len(), 5);
        for (r, path) in m.records.iter().zip([
            b"app".as_slice(),
            b"app/run",
            b"app/run-copy",
            b"app/current",
            b"app/empty",
        ]) {
            assert_eq!(r.path, path);
            assert_eq!(r.platform, Platform::Posix);
            assert_eq!(r.mode, 0o755);
            assert_eq!(r.mtime.seconds, -123456789);
            assert_eq!(r.mtime.nanoseconds, 987654321);
            assert_eq!(r.atime.seconds, i64::MIN);
        }
        assert_eq!(m.records[1].attributes.len(), 2);
        assert_eq!(m.records[1].attributes[0].name, b"user.binary");
        assert_eq!(
            m.records[1].attributes[0].data,
            [0, b'b', b'i', b'n', 0, 255, 254]
        );
        assert!(m.records[1].attributes[1].data.is_empty());
        assert_eq!(m.records[3].link_target, b"../outside/../app/run");
        assert_eq!(
            reader.decode(&mut NoProgress).unwrap(),
            [0, 1, 2, 255, 0, 1, 2, 255]
        );
        if i != 0 {
            assert!(matches!(
                read(&raw, None),
                Err(ArchiveError::PasswordRequired)
            ));
            assert!(read(&raw, Some(b"wrong password")).is_err());
        }
        if i == 3 {
            raw[20] ^= 1;
            assert!(read(&raw, password).is_ok());
        }
    }
}
#[test]
fn every_trailer_byte_truncation_corruption_and_overflow_fails_closed() {
    let raw = fixture("metadata-0.uha");
    let core = Header::parse(&raw).unwrap().core_end();
    assert!(!read(&fixture("core-0.uha"), None).unwrap().present);
    for pos in core..raw.len() {
        let mut changed = raw.clone();
        changed[pos] ^= 1;
        assert!(read(&changed, None).is_err(), "byte {pos}");
        assert!(read(&raw[..pos], None).is_err(), "length {pos}");
    }
    let mut changed = raw.clone();
    changed[39] ^= 1;
    assert!(read(&changed, None).is_err());
    let mut changed = raw.clone();
    changed.push(0);
    assert!(read(&changed, None).is_err());
    for i in 0..5 {
        let mut changed = raw.clone();
        let ext = &mut changed[core..];
        match i {
            0 => ext[24..32].copy_from_slice(&(MAX_BYTES as u64 + 1).to_le_bytes()),
            1 => ext[16..24].copy_from_slice(&u64::MAX.to_le_bytes()),
            2 => ext[32..36].copy_from_slice(&(MAX_RECORDS as u32 + 1).to_le_bytes()),
            3 => ext[8] = 2,
            _ => ext[12..16].copy_from_slice(&2u32.to_le_bytes()),
        }
        let crc = crc32::ieee(&ext[..48]);
        ext[48..52].copy_from_slice(&crc.to_le_bytes());
        assert!(
            read(&changed, None).is_err(),
            "validly checksummed overflow {i}"
        );
    }
}
#[test]
fn independently_repacked_hostile_records_reach_structural_checks() {
    let reader = plain_reader();
    for i in 0..10 {
        let raw = fixture(&format!("hostile-{i}.uha"));
        let result = read(&raw, None);
        if i == 5 {
            assert!(result.unwrap().validate(reader.members()).is_err());
        } else {
            assert!(result.is_err(), "hostile body {i}");
        }
    }
}
#[test]
fn coverage_duplicates_ancestors_hardlinks_and_normalized_paths() {
    let reader = plain_reader();
    let base = reader.metadata();
    let entries = reader.members();
    for case in 0..8 {
        let mut m = base.clone();
        let mut members = entries.to_vec();
        match case {
            0 => m.records[1].path = b"wrong".to_vec(),
            1 => m.records[1].member_index = Some(1),
            2 => m.records.truncate(1),
            3 => m.records[4].path = b"app/./run".to_vec(),
            4 => m.records[4].path = b"app/run/child".to_vec(),
            5 => m.records[2].link_target = b"app/current".to_vec(),
            6 => members[1].crc = Some(members[1].crc.unwrap() ^ 1),
            _ => members[1].size += 1,
        }
        assert!(m.validate(&members).is_err(), "validation {case}");
    }
    let mut m = base.clone();
    m.records[1].path = b"C:\\app\\run".to_vec();
    assert!(m.validate(entries).is_ok());
    let mut m = base.clone();
    let attr = m.records[1].attributes[0].clone();
    m.records[1].attributes.push(attr);
    assert!(m.validate(entries).is_err());
    // Duplicate the first serialized attribute over the second, preserving framing.
    let mut body = fixture("metadata-body.bin");
    let word = |b: &[u8], o| u32::from_le_bytes(b[o..o + 4].try_into().unwrap()) as usize;
    let second = word(&body, 0);
    let first = second + 92 + word(&body, second + 80) + word(&body, second + 84);
    let alen = 20
        + word(&body, first + 8)
        + u64::from_le_bytes(body[first + 12..first + 20].try_into().unwrap()) as usize;
    let next = first + alen;
    let blen = 20
        + word(&body, next + 8)
        + u64::from_le_bytes(body[next + 12..next + 20].try_into().unwrap()) as usize;
    let duplicate = body[first..next].to_vec();
    let size = word(&body, second) - blen + alen;
    body.splice(next..next + blen, duplicate);
    body[second..second + 4].copy_from_slice(&(size as u32).to_le_bytes());
    assert!(Metadata::parse_body(&body, 5).is_err());
}
#[test]
fn directories_only_paths_non_utf8_and_record_field_validation() {
    for i in 0..2 {
        let raw = fixture(&format!("empty-{i}.uha"));
        let mut reader = ArchiveReader::new(
            Cursor::new(raw),
            ReadOptions {
                password: (i != 0).then(|| b"directory password".to_vec()),
                ..Default::default()
            },
        )
        .unwrap();
        assert!(reader.members().is_empty());
        assert!(reader.decode(&mut NoProgress).unwrap().is_empty());
        assert_eq!(reader.metadata().records[0].kind, RecordKind::Directory);
    }
    assert_eq!(relative_path(b"C:\\a\\.\\b//c").unwrap(), b"a/b/c");
    assert_eq!(relative_path(b"/a//b/").unwrap(), b"a/b");
    for path in [
        b"".as_slice(),
        b".",
        b"/",
        b"..",
        b"a/../b",
        b"a\\..\\b",
        b"ab:b",
        b"C:\\..\\b",
        b"a\0b",
    ] {
        assert!(relative_path(path).is_err());
    }
    assert_eq!(relative_path(b"/a/\xff").unwrap(), b"a/\xff");
    let reader = plain_reader();
    for i in 0..5 {
        let mut m = reader.metadata().clone();
        let r = &mut m.records[1];
        match i {
            0 => r.present |= 256,
            1 => r.mode |= 0o10000,
            2 => r.btime.nanoseconds = 1_000_000_000,
            3 => r.link_target = b"unexpected".to_vec(),
            _ => r.present |= LINK_DIRECTORY,
        }
        assert!(m.validate(reader.members()).is_err());
    }
}
