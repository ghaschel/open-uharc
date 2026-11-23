//! Native port of the POSIX metadata assertions, using only OS bindings for setup.
#![cfg(unix)]
#[path = "support/posix.rs"]
mod support;
use std::{
    ffi::OsStr,
    fs,
    os::unix::fs::{MetadataExt, PermissionsExt, symlink},
};
use support::*;
use uharc_engine::{metadata::format::*, platform::fs::*};
#[cfg(target_os = "macos")]
const ATTRIBUTE: &[u8] = b"com.example.uharc.test";
#[cfg(target_os = "linux")]
const ATTRIBUTE: &[u8] = b"user.uharc.test";
#[cfg(target_os = "macos")]
const EMPTY: &[u8] = b"com.example.uharc.empty";
#[cfg(target_os = "linux")]
const EMPTY: &[u8] = b"user.uharc.empty";
fn compare(a: &Record, b: &Record) {
    assert_eq!(a.kind, b.kind);
    assert_eq!(a.mode, b.mode);
    assert_eq!((a.uid, a.gid), (b.uid, b.gid));
    assert_eq!(a.atime, b.atime);
    assert_eq!(a.mtime, b.mtime);
    assert_eq!(a.link_target, b.link_target);
    #[cfg(target_os = "macos")]
    {
        assert_eq!(a.btime, b.btime);
        assert_eq!(a.native_flags, b.native_flags);
    }
    for attr in &a.attributes {
        assert_eq!(
            b.attributes
                .iter()
                .find(|v| v.kind == attr.kind && v.name == attr.name),
            Some(attr)
        );
    }
}
#[test]
fn capture_restore_links_binary_xattrs_acl_modes_times_and_readback() {
    let temp = Temp::new();
    let source = temp.0.join("source");
    let hard = temp.0.join("source-hard");
    let dir = temp.0.join("source-dir");
    let link = temp.0.join("source-link");
    let contents = b"exec\0\x01\xff\n";
    fs::write(&source, contents).unwrap();
    fs::set_permissions(&source, fs::Permissions::from_mode(0o751)).unwrap();
    fs::hard_link(&source, &hard).unwrap();
    fs::create_dir(&dir).unwrap();
    symlink("../missing/target", &link).unwrap();
    attr(&source, ATTRIBUTE, &[0, 255, 1, 0, 42], false);
    attr(&source, EMPTY, &[], false);
    attr(&dir, ATTRIBUTE, &[0, 255, 1, 0, 42], false);
    #[cfg(target_os = "macos")]
    {
        mac_setup(&source, &link);
        attr(&source, b"com.apple.ResourceFork", b"resource fork", false);
        attr(
            &source,
            b"com.apple.quarantine",
            b"0081;00000000;UHARC;00000000-0000-0000-0000-000000000001",
            false,
        );
        attr(&link, ATTRIBUTE, &[0, 255, 1, 0, 42], true);
    }
    #[cfg(target_os = "linux")]
    {
        let mut acl = vec![
            2, 0, 0, 0, 1, 0, 7, 0, 255, 255, 255, 255, 2, 0, 4, 0, 0, 0, 0, 0, 4, 0, 5, 0, 255,
            255, 255, 255, 16, 0, 5, 0, 255, 255, 255, 255, 32, 0, 1, 0, 255, 255, 255, 255,
        ];
        let uid = fs::metadata(&source).unwrap().uid() + 1;
        acl[16..20].copy_from_slice(&uid.to_le_bytes());
        attr(&source, b"system.posix_acl_access", &acl, false);
        attr(&dir, b"system.posix_acl_default", &acl, false);
    }
    fs::set_permissions(&dir, fs::Permissions::from_mode(0o500)).unwrap();
    for (p, l) in [(&source, false), (&dir, false), (&link, true)] {
        times(p, l, 1700000001, 1700000002);
    }
    let mut report = MetadataReport::default();
    let file = capture(&source, b"nested/run".to_vec(), Some(0), &mut report).unwrap();
    let hard_record = capture(&hard, b"hard".to_vec(), Some(1), &mut report).unwrap();
    let directory = capture(&dir, b"empty".to_vec(), None, &mut report).unwrap();
    let symlink_record = capture(&link, b"alias".to_vec(), None, &mut report).unwrap();
    assert_eq!(
        file.identity.unwrap().inode,
        hard_record.identity.unwrap().inode
    );
    assert_eq!(file.identity.unwrap().links, 2);
    assert!(
        file.attributes
            .iter()
            .any(|a| a.name == EMPTY && a.data.is_empty())
    );
    assert_eq!(directory.mode, 0o500);
    let data = read_source(&source, &file).unwrap();
    assert_eq!(data, contents);
    let output = temp.0.join("output");
    let mut root = ExtractionRoot::open(&output).unwrap();
    root.write(OsStr::new("nested/run"), &data, false).unwrap();
    root.hardlink(OsStr::new("hard"), OsStr::new("nested/run"), false)
        .unwrap();
    root.create_directory(OsStr::new("empty"), false).unwrap();
    root.symlink(
        OsStr::new("alias"),
        OsStr::new("../missing/target"),
        false,
        false,
    )
    .unwrap();
    for (path, r) in [
        ("nested/run", &file),
        ("alias", &symlink_record),
        ("empty", &directory),
    ] {
        root.apply(OsStr::new(path), r, &mut report).unwrap();
    }
    for (path, r) in [
        ("nested/run", &file),
        ("hard", &hard_record),
        ("alias", &symlink_record),
        ("empty", &directory),
    ] {
        root.verify(OsStr::new(path), r, &mut report).unwrap();
    }
    assert_eq!(report.failed, 0, "{:?}", report.issues);
    assert_eq!(report.different, 0, "{:?}", report.issues);
    #[cfg(target_os = "macos")]
    assert_eq!(report.unsupported, 0, "{:?}", report.issues);
    for (path, r) in [
        ("nested/run", &file),
        ("alias", &symlink_record),
        ("empty", &directory),
    ] {
        let m = fs::symlink_metadata(output.join(path)).unwrap();
        assert_eq!(
            (m.atime(), m.atime_nsec()),
            (r.atime.seconds, i64::from(r.atime.nanoseconds))
        );
        let restored = capture(
            &output.join(path),
            b"restored".to_vec(),
            r.member_index,
            &mut report,
        )
        .unwrap();
        compare(r, &restored);
    }
    assert_eq!(
        fs::metadata(output.join("hard")).unwrap().ino(),
        fs::metadata(output.join("nested/run")).unwrap().ino()
    );
    assert_eq!(fs::read(output.join("nested/run")).unwrap(), contents);
    // Initial drift is reported and retained, not silently repaired by verification.
    times(&output.join("alias"), true, 1699999991, 1700000002);
    let mut drift = MetadataReport::default();
    root.verify(OsStr::new("alias"), &symlink_record, &mut drift)
        .unwrap();
    assert!(drift.different > 0);
    assert_ne!(
        fs::symlink_metadata(output.join("alias")).unwrap().atime(),
        symlink_record.atime.seconds
    );
    root.apply(OsStr::new("alias"), &symlink_record, &mut report)
        .unwrap();
    fs::set_permissions(output.join("nested/run"), fs::Permissions::from_mode(0o700)).unwrap();
    times(&output.join("nested/run"), false, 1700000001, 1700000003);
    let mut late = ATTRIBUTE.to_vec();
    late.extend_from_slice(b".late");
    attr(&output.join("nested/run"), &late, b"late", false);
    let mut drift = MetadataReport::default();
    root.verify(OsStr::new("nested/run"), &file, &mut drift)
        .unwrap();
    assert_eq!(drift.failed, 0);
    assert!(drift.different >= 3, "{:?}", drift.issues);
}
#[test]
fn readonly_attributes_replaced_sources_special_files_and_partial_failure() {
    let temp = Temp::new();
    let source = temp.0.join("source");
    fs::write(&source, b"contents").unwrap();
    attr(&source, ATTRIBUTE, b"attribute", false);
    fs::set_permissions(&source, fs::Permissions::from_mode(0o444)).unwrap();
    let mut report = MetadataReport::default();
    let record = capture(&source, b"readonly".to_vec(), Some(0), &mut report).unwrap();
    let mut root = ExtractionRoot::open(&temp.0.join("output")).unwrap();
    root.write(OsStr::new("readonly"), b"contents", false)
        .unwrap();
    root.apply(OsStr::new("readonly"), &record, &mut report)
        .unwrap();
    root.verify(OsStr::new("readonly"), &record, &mut report)
        .unwrap();
    assert_eq!(
        (report.failed, report.different),
        (0, 0),
        "{:?}",
        report.issues
    );
    fs::remove_file(&source).unwrap();
    symlink(temp.0.join("output/readonly"), &source).unwrap();
    assert!(read_source(&source, &record).is_err());
    let special = temp.0.join("fifo");
    fifo(&special);
    assert!(matches!(
        capture(&special, b"fifo".to_vec(), None, &mut report),
        Err(PlatformError::UnsupportedObject)
    ));
    let mut foreign = Record::new(b"partial".to_vec(), RecordKind::File, Platform::Windows);
    foreign.attributes.push(Attribute {
        platform: Platform::Windows,
        kind: AttributeKind::Stream,
        name: b"extra".to_vec(),
        data: b"stream".to_vec(),
    });
    foreign.present = WINATTR;
    foreign.windows_attributes = 32;
    root.write(OsStr::new("partial"), b"data", false).unwrap();
    let mut partial = MetadataReport::default();
    root.apply(OsStr::new("partial"), &foreign, &mut partial)
        .unwrap();
    assert_eq!(partial.restored, 1);
    assert_eq!(partial.unsupported, 2);
    assert_eq!(fs::read(temp.0.join("output/partial")).unwrap(), b"data");
}
#[test]
#[cfg(target_os = "macos")]
fn protected_attribute_readback_reports_os_rewrites() {
    let temp = Temp::new();
    let mut root = ExtractionRoot::open(&temp.0).unwrap();
    root.write(OsStr::new("protected"), b"contents", false)
        .unwrap();
    let mut record = Record::new(b"protected".to_vec(), RecordKind::File, Platform::Macos);
    record.attributes.push(Attribute {
        platform: Platform::Macos,
        kind: AttributeKind::Xattr,
        name: b"com.apple.provenance".to_vec(),
        data: vec![1, 2, 0, b'a', b'b', b'c', b'd', b'e', b'f', b'g', b'h'],
    });
    let mut report = MetadataReport::default();
    root.apply(OsStr::new("protected"), &record, &mut report)
        .unwrap();
    let got = capture(
        &temp.0.join("protected"),
        b"protected".to_vec(),
        Some(0),
        &mut MetadataReport::default(),
    )
    .unwrap();
    if got
        .attributes
        .iter()
        .find(|a| a.name == b"com.apple.provenance")
        .is_none_or(|a| a.data != record.attributes[0].data)
    {
        assert!(
            report.failed + report.unsupported + report.different > 0,
            "{:?}",
            report.issues
        );
    }
}
