//! Native Windows CLI coverage. Compiled on other targets only via cross checks.
#![cfg(windows)]
mod support;
use std::{
    ffi::{OsStr, c_void},
    fs,
    os::windows::{
        ffi::OsStrExt,
        fs::{MetadataExt, symlink_dir, symlink_file},
    },
    path::Path,
    time::{Duration, UNIX_EPOCH},
};
use support::*;
use uharc_engine::{
    metadata::format::AttributeKind,
    platform::fs::{MetadataReport, capture},
};
fn wide(path: &Path) -> Vec<u16> {
    path.as_os_str().encode_wide().chain(Some(0)).collect()
}
#[link(name = "kernel32")]
unsafe extern "system" {
    fn SetFileAttributesW(path: *const u16, attributes: u32) -> i32;
    fn LocalFree(value: *mut c_void) -> *mut c_void;
}
#[link(name = "advapi32")]
unsafe extern "system" {
    fn GetNamedSecurityInfoW(
        path: *const u16,
        kind: u32,
        information: u32,
        owner: *mut *mut c_void,
        group: *mut *mut c_void,
        dacl: *mut *mut c_void,
        sacl: *mut *mut c_void,
        descriptor: *mut *mut c_void,
    ) -> u32;
    fn SetNamedSecurityInfoW(
        path: *mut u16,
        kind: u32,
        information: u32,
        owner: *mut c_void,
        group: *mut c_void,
        dacl: *mut c_void,
        sacl: *mut c_void,
    ) -> u32;
}
fn attributes(path: &Path, value: u32) {
    assert_ne!(
        unsafe { SetFileAttributesW(wide(path).as_ptr(), value) },
        0,
        "{}",
        std::io::Error::last_os_error()
    );
}
fn protect_dacl(path: &Path) {
    let mut name = wide(path);
    let mut dacl = std::ptr::null_mut();
    let mut descriptor = std::ptr::null_mut();
    // GetNamedSecurityInfo owns descriptor; the borrowed DACL stays live through Set.
    assert_eq!(
        unsafe {
            GetNamedSecurityInfoW(
                name.as_ptr(),
                1,
                4,
                std::ptr::null_mut(),
                std::ptr::null_mut(),
                &mut dacl,
                std::ptr::null_mut(),
                &mut descriptor,
            )
        },
        0
    );
    let status = unsafe {
        SetNamedSecurityInfoW(
            name.as_mut_ptr(),
            1,
            0x80000004,
            std::ptr::null_mut(),
            std::ptr::null_mut(),
            dacl,
            std::ptr::null_mut(),
        )
    };
    unsafe { LocalFree(descriptor) };
    assert_eq!(status, 0);
}
struct Fixture(Temp);
impl Fixture {
    fn new() -> Self {
        let work = Temp::new();
        work.write("source/file", b"main payload\0\xff");
        Self(work)
    }
    fn archive(&self) {
        self.0.ok(&["a", "-m0", "-r+", "test.uha", "source"]);
    }
}
impl Drop for Fixture {
    fn drop(&mut self) {
        fn clear(path: &Path) {
            let Ok(meta) = fs::symlink_metadata(path) else {
                return;
            };
            if meta.is_symlink() {
                return;
            }
            if meta.is_dir() {
                for e in fs::read_dir(path).unwrap() {
                    clear(&e.unwrap().path());
                }
            }
            unsafe { SetFileAttributesW(wide(path).as_ptr(), 0x80) };
        }
        clear(&self.0.0);
    }
}
fn stream(path: &Path, name: &str) -> std::ffi::OsString {
    let mut p = path.as_os_str().to_owned();
    p.push(":");
    p.push(name);
    p
}
#[test]
fn unicode_attributes_times_protected_security_and_file_directory_streams() {
    let fixture = Fixture::new();
    let work = &fixture.0;
    let source = work.path("source/ação-東京-😀");
    fs::rename(work.path("source/file"), &source).unwrap();
    for (name, data) in [
        ("binary", (0..=255).collect::<Vec<_>>()),
        ("empty", vec![]),
        (
            "Zone.Identifier",
            b"[ZoneTransfer]\r\nZoneId=3\r\n".to_vec(),
        ),
    ] {
        fs::write(stream(&source, name), data).unwrap();
    }
    fs::create_dir(work.path("source/empty-directory")).unwrap();
    fs::write(
        stream(&work.path("source/empty-directory"), "directory-data"),
        b"directory stream",
    )
    .unwrap();
    protect_dacl(&source);
    fs::File::options()
        .write(true)
        .open(&source)
        .unwrap()
        .set_times(
            fs::FileTimes::new()
                .set_accessed(UNIX_EPOCH + Duration::from_nanos(1600000000123456700))
                .set_modified(UNIX_EPOCH + Duration::from_nanos(1600000000987654300)),
        )
        .unwrap();
    attributes(&source, 0x2007);
    let before = fs::metadata(&source).unwrap();
    let original = capture(&source, vec![], None, &mut MetadataReport::default()).unwrap();
    fixture.archive();
    work.ok(&["x", "-tout", "test.uha"]);
    let destination = work.path("out/source/ação-東京-😀");
    let after = fs::metadata(&destination).unwrap();
    assert_eq!(after.last_write_time(), before.last_write_time());
    assert_eq!(after.last_access_time(), before.last_access_time());
    assert_eq!(after.creation_time(), before.creation_time());
    assert_eq!(after.file_attributes() & 0x2027, 0x2007);
    let restored = capture(&destination, vec![], None, &mut MetadataReport::default()).unwrap();
    for kind in [AttributeKind::Security, AttributeKind::Stream] {
        assert_eq!(
            original
                .attributes
                .iter()
                .filter(|a| a.kind == kind)
                .collect::<Vec<_>>(),
            restored
                .attributes
                .iter()
                .filter(|a| a.kind == kind)
                .collect::<Vec<_>>()
        );
    }
    assert_eq!(fs::read(destination).unwrap(), b"main payload\0\xff");
    assert_eq!(
        fs::read(stream(
            &work.path("out/source/empty-directory"),
            "directory-data"
        ))
        .unwrap(),
        b"directory stream"
    );
}
#[test]
fn hardlinks_do_not_truncate_external_inodes_and_failed_replacements_keep_old_file() {
    let fixture = Fixture::new();
    let work = &fixture.0;
    fs::hard_link(work.path("source/file"), work.path("source/same-file")).unwrap();
    fixture.archive();
    work.write("external", b"unchanged external inode");
    fs::create_dir_all(work.path("out/source")).unwrap();
    fs::hard_link(work.path("external"), work.path("out/source/file")).unwrap();
    work.ok(&["x", "-o+", "-tout", "test.uha"]);
    assert_eq!(
        fs::read(work.path("external")).unwrap(),
        b"unchanged external inode"
    );
    let identity = |p: &str| {
        let id = capture(&work.path(p), vec![], None, &mut MetadataReport::default())
            .unwrap()
            .identity
            .unwrap();
        (id.device, id.inode, id.inode_high)
    };
    assert_eq!(
        identity("out/source/file"),
        identity("out/source/same-file")
    );
    assert_ne!(identity("external"), identity("out/source/file"));
    work.write("readonly/source/file", b"previous destination must survive");
    attributes(&work.path("readonly/source/file"), 1);
    work.fails(&["x", "-o+", "-treadonly", "test.uha"]);
    assert_eq!(
        fs::read(work.path("readonly/source/file")).unwrap(),
        b"previous destination must survive"
    );
    assert!(
        !fs::read_dir(work.path("readonly/source"))
            .unwrap()
            .any(|e| e
                .unwrap()
                .file_name()
                .to_string_lossy()
                .starts_with(".uha-tmp-"))
    );
}
fn can_link(result: std::io::Result<()>) -> bool {
    match result {
        Ok(()) => true,
        Err(e) if matches!(e.raw_os_error(), Some(5 | 1314)) => {
            eprintln!("symlink privilege unavailable: {e}");
            false
        }
        Err(e) => panic!("{e}"),
    }
}
#[test]
fn symlinks_preserve_targets_do_not_recurse_and_failed_link_replacement_is_atomic() {
    let fixture = Fixture::new();
    let work = &fixture.0;
    if !can_link(symlink_file("file", work.path("source/link"))) {
        return;
    }
    symlink_file("missing", work.path("source/dangling")).unwrap();
    symlink_dir(".", work.path("source/cycle")).unwrap();
    fixture.archive();
    work.ok(&["x", "-tout", "test.uha"]);
    for (name, target) in [("link", "file"), ("dangling", "missing"), ("cycle", ".")] {
        let path = work.path(format!("out/source/{name}"));
        assert!(fs::symlink_metadata(&path).unwrap().is_symlink());
        assert_eq!(fs::read_link(path).unwrap(), Path::new(target));
    }
    fs::remove_file(work.path("source/link")).unwrap();
    symlink_file("../../outside", work.path("source/link")).unwrap();
    work.ok(&["a", "-m0", "-r+", "-y", "test.uha", "source"]);
    work.write(
        "blocked/source/link",
        b"previous link destination must survive",
    );
    work.fails(&["x", "-o+", "-tblocked", "test.uha"]);
    assert_eq!(
        fs::read(work.path("blocked/source/link")).unwrap(),
        b"previous link destination must survive"
    );
    assert!(
        !fs::read_dir(work.path("blocked/source")).unwrap().any(|e| e
            .unwrap()
            .file_name()
            .to_string_lossy()
            .starts_with(".uha-tmp-"))
    );
}
#[test]
fn source_and_destination_junctions_never_traverse_outside() {
    let fixture = Fixture::new();
    let work = &fixture.0;
    fixture.archive();
    fs::create_dir(work.path("outside")).unwrap();
    fs::create_dir(work.path("out")).unwrap();
    for (junction, target) in [("out/source", "outside"), ("source/junction", "outside")] {
        let status = std::process::Command::new("cmd")
            .args([
                OsStr::new("/c"),
                OsStr::new("mklink"),
                OsStr::new("/J"),
                work.path(junction).as_os_str(),
                work.path(target).as_os_str(),
            ])
            .output()
            .unwrap();
        assert!(status.status.success(), "{status:?}");
        if junction == "out/source" {
            work.fails(&["x", "-o+", "-tout", "test.uha"]);
            assert!(fs::read_dir(work.path("outside")).unwrap().next().is_none());
        } else {
            work.write("outside/secret", b"not selected");
            work.fails(&["a", "-m0", "-r+", "blocked.uha", "source"]);
            assert!(!work.path("blocked.uha").exists());
        }
        fs::remove_dir(work.path(junction)).unwrap();
    }
}
