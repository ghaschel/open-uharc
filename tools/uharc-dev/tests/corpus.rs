use serde_json::json;
use std::fs;
use uharc_dev::{corpus, paths::Scratch, sha256};
fn zip(entries: &[(&str, &[u8], u32)]) -> Vec<u8> {
    let mut out = Vec::new();
    let mut directory = Vec::new();
    for (name, data, attributes) in entries {
        let offset = out.len() as u32;
        let crc = uharc_core::shared::crc32::ieee(data);
        let length = data.len() as u32;
        let n = name.len() as u16;
        out.extend_from_slice(b"PK\x03\x04");
        out.extend_from_slice(&20u16.to_le_bytes());
        out.extend_from_slice(&[0; 8]);
        out.extend_from_slice(&crc.to_le_bytes());
        out.extend_from_slice(&length.to_le_bytes());
        out.extend_from_slice(&length.to_le_bytes());
        out.extend_from_slice(&n.to_le_bytes());
        out.extend_from_slice(&[0; 2]);
        out.extend_from_slice(name.as_bytes());
        out.extend_from_slice(data);
        directory.extend_from_slice(b"PK\x01\x02");
        directory.extend_from_slice(&20u16.to_le_bytes());
        directory.extend_from_slice(&20u16.to_le_bytes());
        directory.extend_from_slice(&[0; 8]);
        directory.extend_from_slice(&crc.to_le_bytes());
        directory.extend_from_slice(&length.to_le_bytes());
        directory.extend_from_slice(&length.to_le_bytes());
        directory.extend_from_slice(&n.to_le_bytes());
        directory.extend_from_slice(&[0; 8]);
        directory.extend_from_slice(&attributes.to_le_bytes());
        directory.extend_from_slice(&offset.to_le_bytes());
        directory.extend_from_slice(name.as_bytes());
    }
    let offset = out.len() as u32;
    let size = directory.len() as u32;
    out.extend(directory);
    out.extend_from_slice(b"PK\x05\x06");
    out.extend_from_slice(&[0; 4]);
    out.extend_from_slice(&(entries.len() as u16).to_le_bytes());
    out.extend_from_slice(&(entries.len() as u16).to_le_bytes());
    out.extend_from_slice(&size.to_le_bytes());
    out.extend_from_slice(&offset.to_le_bytes());
    out.extend_from_slice(&[0; 2]);
    out
}
#[test]
fn corpus_pins_members_and_existing_files_before_writes() {
    let work = Scratch::new("uha-zip").unwrap();
    let raw = zip(&[("one", b"first", 0), ("two", b"second", 0)]);
    let lock = json!({"archive_bytes":raw.len(),"archive_sha256":sha256(&raw),"members":{"one":{"bytes":5,"sha256":sha256(b"first")},"two":{"bytes":6,"sha256":sha256(b"second")}}});
    assert_eq!(corpus::import(&lock, &raw, work.path()).unwrap(), 2);
    assert_eq!(fs::read(work.path().join("one")).unwrap(), b"first");
    corpus::import(&lock, &raw, work.path()).unwrap();
    fs::write(work.path().join("one"), b"changed").unwrap();
    assert!(corpus::import(&lock, &raw, work.path()).is_err());
    assert_eq!(fs::read(work.path().join("one")).unwrap(), b"changed");
    let mut changed = raw.clone();
    changed[35] ^= 1;
    assert!(corpus::import(&lock, &changed, work.path()).is_err());
}
#[test]
fn unsafe_duplicate_unexpected_and_truncated_zip_members_fail_without_output() {
    let work = Scratch::new("uha-zip-unsafe").unwrap();
    for (index, entries) in [
        vec![("../escape", b"a".as_slice(), 0)],
        vec![("link", b"a".as_slice(), 0xa0000000)],
        vec![("one", b"a".as_slice(), 0), ("one", b"a".as_slice(), 0)],
        vec![("unexpected", b"a".as_slice(), 0)],
    ]
    .into_iter()
    .enumerate()
    {
        let raw = zip(&entries);
        let name = if index == 3 { "expected" } else { entries[0].0 };
        let lock = json!({"archive_bytes":raw.len(),"archive_sha256":sha256(&raw),"members":{name:{"bytes":1,"sha256":sha256(b"a")}}});
        let dest = work.path().join(index.to_string());
        assert!(corpus::import(&lock, &raw, &dest).is_err());
        assert!(!dest.exists());
    }
}
