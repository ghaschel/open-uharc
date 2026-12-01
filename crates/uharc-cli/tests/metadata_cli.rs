//! Cargo equivalents of all portable metadata CLI regressions.
mod support;
use std::{
    fs,
    time::{Duration, UNIX_EPOCH},
};
use support::*;
#[cfg(unix)]
#[path = "../../uharc-engine/tests/support/posix.rs"]
mod native_fixture;
fn fixture(work: &Temp) -> std::path::PathBuf {
    fs::create_dir_all(work.path("Demo.app/Contents/Empty")).unwrap();
    let path = work.path("Demo.app/Contents/Demo");
    fs::write(&path, b"#!/bin/sh\nexit 0\n").unwrap();
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        fs::set_permissions(&path, fs::Permissions::from_mode(0o751)).unwrap();
    }
    fs::File::open(&path)
        .unwrap()
        .set_times(
            fs::FileTimes::new()
                .set_accessed(UNIX_EPOCH + Duration::new(1_600_000_000, 123456789))
                .set_modified(UNIX_EPOCH + Duration::new(1_600_000_000, 987654321)),
        )
        .unwrap();
    path
}
#[test]
fn files_modes_times_and_empty_directories() {
    let work = Temp::new();
    let source = fixture(&work);
    let before = fs::metadata(&source).unwrap();
    work.ok(&["a", "-m0", "-r+", "test.uha", "Demo.app"]);
    work.ok(&["t", "test.uha"]);
    work.ok(&["x", "-tout", "test.uha"]);
    let target = work.path("out/Demo.app/Contents/Demo");
    assert_eq!(fs::read(source).unwrap(), fs::read(&target).unwrap());
    let after = fs::metadata(target).unwrap();
    assert_eq!(after.modified().unwrap(), before.modified().unwrap());
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        assert_eq!(after.permissions().mode() & 0o7777, 0o751);
    }
    assert!(work.path("out/Demo.app/Contents/Empty").is_dir());
}
#[test]
fn metadata_only_and_trailer_damage_before_writes() {
    let work = Temp::new();
    fs::create_dir_all(work.path("empty/nested")).unwrap();
    work.ok(&["a", "-m0", "-r+", "empty.uha", "empty"]);
    work.ok(&["t", "empty.uha"]);
    work.ok(&["x", "-tout", "empty.uha"]);
    assert!(work.path("out/empty/nested").is_dir());
    fixture(&work);
    work.ok(&["a", "-m0", "-r+", "test.uha", "Demo.app"]);
    let raw = fs::read(work.path("test.uha")).unwrap();
    let mut corrupt = raw.clone();
    *corrupt.last_mut().unwrap() ^= 1;
    for (name, body) in [
        ("short", raw[..raw.len() - 1].to_vec()),
        ("damage", corrupt),
    ] {
        work.write(format!("{name}.uha"), body);
        work.fails(&["x", &format!("-t{name}"), &format!("{name}.uha")]);
        assert!(!work.path(name).exists());
    }
}
#[test]
fn password_with_plain_legacy_header() {
    let work = Temp::new();
    fixture(&work);
    work.ok(&[
        "a",
        "-m0",
        "-r+",
        "-pwsecret",
        "-ph-",
        "test.uha",
        "Demo.app",
    ]);
    work.fails(&["t", "-pwwrong", "test.uha"]);
    work.ok(&["x", "-pwsecret", "-tout", "test.uha"]);
    assert!(work.path("out/Demo.app/Contents/Empty").is_dir());
}
#[test]
fn move_rejects_output_as_source_and_legacy_has_no_extension() {
    let work = Temp::new();
    work.write("backup.uha", b"previous archive");
    work.write("document", b"keep source");
    work.fails(&["m", "-m0", "-y", "backup.uha", "document", "backup.uha"]);
    assert_eq!(
        fs::read(work.path("backup.uha")).unwrap(),
        b"previous archive"
    );
    assert_eq!(fs::read(work.path("document")).unwrap(), b"keep source");
    work.write("file", b"legacy payload");
    work.ok(&["a", "-m0", "--metadata=off", "test.uha", "file"]);
    assert!(
        !fs::read(work.path("test.uha"))
            .unwrap()
            .windows(8)
            .any(|w| w == b"UHAMETA\0")
    );
    work.ok(&["x", "-tout", "test.uha"]);
    assert_eq!(fs::read(work.path("out/file")).unwrap(), b"legacy payload");
}
#[test]
fn metadata_with_every_codec() {
    let work = Temp::new();
    let data = b"codec metadata test\0".repeat(100);
    work.write("file", &data);
    for mode in ["m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3"] {
        let archive = format!("{mode}.uha");
        work.ok(&["a", &format!("-{mode}"), &archive, "file"]);
        work.ok(&["t", &archive]);
        work.ok(&["x", &format!("-t{mode}"), &archive]);
        assert_eq!(fs::read(work.path(format!("{mode}/file"))).unwrap(), data);
    }
}
#[cfg(unix)]
#[test]
fn binary_empty_and_resource_fork_attributes_survive_cli() {
    use uharc_engine::platform::fs::{MetadataReport, capture};
    let work = Temp::new();
    work.write("file", b"file data");
    let mut attributes = vec![
        (
            b"user.uharc.binary".as_slice(),
            b"\0\xff\x01extended data".as_slice(),
        ),
        (b"user.uharc.empty".as_slice(), b"".as_slice()),
    ];
    if cfg!(target_os = "macos") {
        attributes.push((b"com.apple.ResourceFork", b"resource fork\0\xff"));
    }
    for (name, data) in &attributes {
        native_fixture::attr(&work.path("file"), name, data, false);
    }
    work.ok(&["a", "-m0", "test.uha", "file"]);
    work.ok(&["x", "-tout", "test.uha"]);
    let record = capture(
        &work.path("out/file"),
        b"file".to_vec(),
        None,
        &mut MetadataReport::default(),
    )
    .unwrap();
    for (name, data) in attributes {
        assert_eq!(
            record
                .attributes
                .iter()
                .find(|a| a.name == name)
                .unwrap()
                .data,
            data
        );
    }
}
#[cfg(unix)]
mod posix {
    use super::*;
    use std::os::unix::fs::{MetadataExt, symlink};
    #[test]
    fn links_are_not_followed_and_flat_creation_rejects_links() {
        let work = Temp::new();
        let program = fixture(&work);
        fs::hard_link(program, work.path("Demo.app/hardlink")).unwrap();
        for (name, value) in [
            ("launcher", "Contents/Demo"),
            ("dangling", "missing"),
            ("cycle", "."),
        ] {
            symlink(value, work.path(format!("Demo.app/{name}"))).unwrap();
        }
        work.ok(&["a", "-m0", "-r+", "test.uha", "Demo.app"]);
        work.ok(&["x", "-tout", "test.uha"]);
        for (name, value) in [
            ("launcher", "Contents/Demo"),
            ("dangling", "missing"),
            ("cycle", "."),
        ] {
            let link = work.path(format!("out/Demo.app/{name}"));
            assert!(fs::symlink_metadata(&link).unwrap().is_symlink());
            assert_eq!(fs::read_link(link).unwrap(), std::path::Path::new(value));
        }
        assert_eq!(
            fs::metadata(work.path("out/Demo.app/hardlink"))
                .unwrap()
                .ino(),
            fs::metadata(work.path("out/Demo.app/Contents/Demo"))
                .unwrap()
                .ino()
        );
        work.write("input/target", b"bytes");
        symlink("input/target", work.path("link")).unwrap();
        work.fails(&["a", "-m0", "-p-", "flat.uha", "link", "input/target"]);
        assert!(!work.path("flat.uha").exists());
    }
    #[test]
    fn symlink_parent_and_external_hardlink_are_protected() {
        let work = Temp::new();
        fixture(&work);
        work.ok(&["a", "-m0", "-r+", "test.uha", "Demo.app"]);
        fs::create_dir(work.path("outside")).unwrap();
        fs::create_dir(work.path("out")).unwrap();
        symlink("../outside", work.path("out/Demo.app")).unwrap();
        work.fails(&["x", "-o+", "-tout", "test.uha"]);
        assert!(fs::read_dir(work.path("outside")).unwrap().next().is_none());
        fs::remove_file(work.path("out/Demo.app")).unwrap();
        work.write("external", b"keep me");
        fs::create_dir_all(work.path("out/Demo.app/Contents")).unwrap();
        fs::hard_link(
            work.path("external"),
            work.path("out/Demo.app/Contents/Demo"),
        )
        .unwrap();
        work.ok(&["x", "-o+", "-tout", "test.uha"]);
        assert_eq!(fs::read(work.path("external")).unwrap(), b"keep me");
    }
    #[test]
    fn filtered_or_skipped_hardlink_targets_are_never_reused() {
        let work = Temp::new();
        work.write("input/original", b"archived bytes");
        fs::hard_link(work.path("input/original"), work.path("input/alias")).unwrap();
        work.ok(&["a", "-m0", "-r+", "filtered.uha", "input"]);
        work.ok(&["x", "-tout", "filtered.uha", "alias"]);
        assert_eq!(
            fs::read(work.path("out/input/alias")).unwrap(),
            b"archived bytes"
        );
        assert!(!work.path("out/input/original").exists());
        work.write("other/one", b"archive");
        fs::hard_link(work.path("other/one"), work.path("other/two")).unwrap();
        work.ok(&["a", "-m0", "-pr", "skipped.uha", "other/one", "other/two"]);
        work.write("skip/other/one", b"unrelated");
        work.ok(&["x", "-o-", "-tskip", "skipped.uha"]);
        assert_eq!(fs::read(work.path("skip/other/one")).unwrap(), b"unrelated");
        assert_eq!(fs::read(work.path("skip/other/two")).unwrap(), b"archive");
        assert_ne!(
            fs::metadata(work.path("skip/other/one")).unwrap().ino(),
            fs::metadata(work.path("skip/other/two")).unwrap().ino()
        );
    }
}

#[cfg(unix)]
#[test]
fn metadata_off_keeps_legacy_bytes_and_rejects_output_hardlink() {
    fn normalized(mut raw: Vec<u8>) -> Vec<u8> {
        assert_eq!(&raw[..4], b"UHA\x06");
        let key = raw[37];
        for i in 0..31 {
            raw[4 + i] ^= key.wrapping_add((i * i) as u8);
        }
        assert_eq!(raw[8] & 8, 0, "metadata-off cannot add a trailer");
        raw[4..8].fill(0);
        raw[37..39].fill(0);
        raw
    }
    let work = Temp::new();
    work.write("file", b"legacy data\0\xff");
    work.ok(&["a", "-m0", "--metadata=off", "before.uha", "file"]);
    native_fixture::attr(
        &work.path("file"),
        b"user.uharc.optional",
        b"optional metadata",
        false,
    );
    work.ok(&["a", "-m0", "--metadata=off", "after.uha", "file"]);
    assert_eq!(
        normalized(fs::read(work.path("before.uha")).unwrap()),
        normalized(fs::read(work.path("after.uha")).unwrap())
    );
    work.ok(&["x", "-tout", "after.uha"]);
    assert_eq!(
        fs::read(work.path("out/file")).unwrap(),
        b"legacy data\0\xff"
    );
    work.write("backup.uha", b"preserve old destination");
    fs::hard_link(work.path("backup.uha"), work.path("alias")).unwrap();
    for setting in ["--metadata=off", "--metadata=on"] {
        work.fails(&[
            "a",
            "-y",
            "-m0",
            setting,
            "backup.uha",
            "file",
            "backup.uha",
        ]);
        work.fails(&["a", "-y", "-m0", setting, "backup.uha", "file", "alias"]);
        assert_eq!(
            fs::read(work.path("backup.uha")).unwrap(),
            b"preserve old destination"
        );
        assert_eq!(
            fs::read(work.path("alias")).unwrap(),
            b"preserve old destination"
        );
    }
}

#[cfg(unix)]
#[test]
fn legacy_extraction_restores_times_readonly_and_replaces_aliases_in_shared_parents() {
    use std::os::unix::fs::{MetadataExt, PermissionsExt, symlink};
    let work = Temp::new();
    work.write("source/shared/readonly", b"new read-only contents");
    work.write("source/shared/regular", b"new regular contents");
    let expected_time = 1700000002;
    for name in ["readonly", "regular"] {
        native_fixture::times(
            &work.path(format!("source/shared/{name}")),
            false,
            expected_time,
            expected_time,
        );
    }
    fs::set_permissions(
        work.path("source/shared/readonly"),
        fs::Permissions::from_mode(0o444),
    )
    .unwrap();
    work.ok(&[
        "a",
        "-m0",
        "-r+",
        "-pr",
        "--metadata=off",
        "legacy.uha",
        "source",
    ]);
    work.write("outside", b"SENTINEL");
    fs::create_dir_all(work.path("out/source/shared")).unwrap();
    fs::hard_link(
        work.path("outside"),
        work.path("out/source/shared/readonly"),
    )
    .unwrap();
    symlink(work.path("outside"), work.path("out/source/shared/regular")).unwrap();
    for _ in 0..2 {
        work.ok(&["x", "-y", "-tout", "legacy.uha"]);
        for (name, bytes, readonly) in [
            ("readonly", b"new read-only contents".as_slice(), true),
            ("regular", b"new regular contents".as_slice(), false),
        ] {
            let target = work.path(format!("out/source/shared/{name}"));
            let metadata = fs::symlink_metadata(&target).unwrap();
            assert!(metadata.is_file());
            assert_eq!(metadata.mtime(), i64::try_from(expected_time).unwrap());
            assert_eq!(metadata.atime(), i64::try_from(expected_time).unwrap());
            assert_eq!(metadata.mode() & 0o222 == 0, readonly);
            assert_ne!(
                metadata.ino(),
                fs::metadata(work.path("outside")).unwrap().ino()
            );
            assert_eq!(fs::read(target).unwrap(), bytes);
        }
        assert_eq!(fs::read(work.path("outside")).unwrap(), b"SENTINEL");
        assert!(
            !fs::read_dir(work.path("out/source/shared"))
                .unwrap()
                .any(|p| p
                    .unwrap()
                    .file_name()
                    .to_string_lossy()
                    .starts_with(".uha-"))
        );
    }
}
