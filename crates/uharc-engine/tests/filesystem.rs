#![cfg(unix)]
use std::{
    ffi::{OsStr, OsString},
    fs,
    io::{self, Read},
    os::unix::{
        ffi::OsStringExt,
        fs::{MetadataExt, symlink},
    },
    path::PathBuf,
    sync::{
        Arc,
        atomic::{AtomicBool, AtomicU64, Ordering},
    },
};
use uharc_engine::platform::fs::{ExtractionRoot, PlatformError};
static SERIAL: AtomicU64 = AtomicU64::new(0);
struct Temp(PathBuf);
impl Temp {
    fn new() -> Self {
        let path = std::env::temp_dir().join(format!(
            "uha-owned-fs-{}-{}",
            std::process::id(),
            SERIAL.fetch_add(1, Ordering::Relaxed)
        ));
        fs::create_dir(&path).unwrap();
        Self(path)
    }
}
impl Drop for Temp {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}
#[test]
fn rooted_writes_links_and_fresh_inode_replacement() {
    let temp = Temp::new();
    let output = temp.0.join("output");
    let outside = temp.0.join("outside");
    fs::write(&outside, b"SENTINEL").unwrap();
    let mut root = ExtractionRoot::open(&output).unwrap();
    root.write(OsStr::new("nested/run"), b"contents", false)
        .unwrap();
    assert!(root.write(OsStr::new("nested/run"), b"BAD", false).is_err());
    root.hardlink(OsStr::new("hard"), OsStr::new("nested/run"), false)
        .unwrap();
    assert_eq!(
        fs::metadata(output.join("hard")).unwrap().ino(),
        fs::metadata(output.join("nested/run")).unwrap().ino()
    );
    root.symlink(OsStr::new("alias"), OsStr::new("../outside"), false, false)
        .unwrap();
    assert_eq!(
        fs::read_link(output.join("alias")).unwrap(),
        PathBuf::from("../outside")
    );
    assert!(
        root.hardlink(OsStr::new("bad-hard"), OsStr::new("alias"), false)
            .is_err()
    );
    fs::hard_link(&outside, output.join("old-hard")).unwrap();
    symlink(&outside, output.join("old-link")).unwrap();
    root.write(OsStr::new("old-hard"), b"new", true).unwrap();
    root.write(OsStr::new("old-link"), b"new", true).unwrap();
    assert_eq!(fs::read(&outside).unwrap(), b"SENTINEL");
    assert!(
        fs::symlink_metadata(output.join("old-link"))
            .unwrap()
            .is_file()
    );
    root.create_directory(OsStr::new("empty"), false).unwrap();
    assert!(root.exists(OsStr::new("empty")).unwrap());
    assert!(!root.exists(OsStr::new("missing/child")).unwrap());
}
#[test]
fn rejects_link_parents_root_links_and_traversal_without_touching_outside() {
    let temp = Temp::new();
    let output = temp.0.join("output");
    let outside = temp.0.join("outside");
    fs::create_dir(&outside).unwrap();
    let mut root = ExtractionRoot::open(&output).unwrap();
    symlink(&outside, output.join("escape")).unwrap();
    for path in [
        "../escaped",
        "/escaped",
        "nested/../escaped",
        "nested/./escaped",
        "nested//escaped",
        "escape/escaped",
        "",
    ] {
        assert!(
            root.write(OsStr::new(path), b"BAD", true).is_err(),
            "{path}"
        );
    }
    assert!(
        root.create_directory(OsStr::new("escape/dir"), false)
            .is_err()
    );
    assert!(root.exists(OsStr::new("escape/file")).is_err());
    root.write(OsStr::new("valid"), b"okay", false).unwrap();
    assert!(
        root.hardlink(OsStr::new("escape/hard"), OsStr::new("valid"), false)
            .is_err()
    );
    assert!(
        root.hardlink(OsStr::new("bad"), OsStr::new("escape/target"), false)
            .is_err()
    );
    let link = temp.0.join("root-link");
    symlink(&output, &link).unwrap();
    assert!(ExtractionRoot::open(&link).is_err());
    assert!(ExtractionRoot::open(&link.join("")).is_err());
    assert_eq!(fs::read_dir(outside).unwrap().count(), 0);
}
#[test]
fn non_utf8_and_filesystem_detected_aliases_preserve_distinct_names() {
    let temp = Temp::new();
    let mut root = ExtractionRoot::open(&temp.0).unwrap();
    let name = OsString::from_vec(b"nested/\xff-file".to_vec());
    let probe = OsString::from_vec(b"\xff-probe".to_vec());
    match fs::write(temp.0.join(&probe), b"probe") {
        Ok(()) => {
            root.write(&name, b"bytes", false).unwrap();
            assert_eq!(fs::read(temp.0.join(&name)).unwrap(), b"bytes");
        }
        Err(host) => {
            // Some macOS volumes reject these names themselves. Preserve bytes
            // and the host error; never silently replace them with U+FFFD.
            assert!(
                matches!(root.write(&name,b"bytes",false),Err(PlatformError::Io(e)) if e.kind()==host.kind())
            );
            assert!(!temp.0.join("nested/�-file").exists());
        }
    }
    for (first, second) in [("CaseName", "casename"), ("Café", "Cafe\u{301}")] {
        root.write(OsStr::new(first), b"original", false).unwrap();
        if fs::symlink_metadata(temp.0.join(second)).is_ok() {
            assert!(matches!(
                root.write(OsStr::new(second), b"BAD", true),
                Err(PlatformError::NameCollision)
            ));
        } else {
            root.write(OsStr::new(second), b"distinct", false).unwrap();
        }
        assert_eq!(fs::read(temp.0.join(first)).unwrap(), b"original");
    }
    root.write(OsStr::new("DirCase/one"), b"one", false)
        .unwrap();
    if temp.0.join("dircase").exists() {
        assert!(matches!(
            root.write(OsStr::new("dircase/two"), b"BAD", false),
            Err(PlatformError::NameCollision)
        ));
    }
    // Reusing a populated shared parent must still reject a filesystem alias.
    root.write(OsStr::new("DirCase/shared"), b"stable", false)
        .unwrap();
    if temp.0.join("dircase").exists() {
        assert!(matches!(
            root.write(OsStr::new("dircase/shared"), b"BAD", true),
            Err(PlatformError::NameCollision)
        ));
    }
    assert_eq!(fs::read(temp.0.join("DirCase/shared")).unwrap(), b"stable");
    root.hardlink(OsStr::new("explicit"), OsStr::new("CaseName"), false)
        .unwrap();
    assert!(root.exists(OsStr::new("explicit")).unwrap());
}
#[test]
fn failed_source_cleans_temporary_and_keeps_previous_destination() {
    struct Broken {
        done: bool,
    }
    impl Read for Broken {
        fn read(&mut self, b: &mut [u8]) -> io::Result<usize> {
            if self.done {
                return Err(io::ErrorKind::Other.into());
            }
            self.done = true;
            b[..3].copy_from_slice(b"new");
            Ok(3)
        }
    }
    let temp = Temp::new();
    let mut root = ExtractionRoot::open(&temp.0).unwrap();
    root.write(OsStr::new("file"), b"original", false).unwrap();
    assert!(
        root.write_from(OsStr::new("file"), &mut Broken { done: false }, true)
            .is_err()
    );
    assert_eq!(fs::read(temp.0.join("file")).unwrap(), b"original");
    root.write(OsStr::new("shared/nested/file"), b"nested original", false)
        .unwrap();
    let old = fs::metadata(temp.0.join("shared/nested/file")).unwrap();
    assert!(
        root.write_from(
            OsStr::new("shared/nested/file"),
            &mut Broken { done: false },
            true
        )
        .is_err()
    );
    let after = fs::metadata(temp.0.join("shared/nested/file")).unwrap();
    assert_eq!(
        (old.ino(), old.mtime(), old.mode()),
        (after.ino(), after.mtime(), after.mode())
    );
    assert_eq!(
        fs::read(temp.0.join("shared/nested/file")).unwrap(),
        b"nested original"
    );
    assert!(
        !fs::read_dir(temp.0.join("shared/nested"))
            .unwrap()
            .any(|p| p
                .unwrap()
                .file_name()
                .to_string_lossy()
                .starts_with(".uha-"))
    );
    assert!(!fs::read_dir(&temp.0).unwrap().any(|p| {
        p.unwrap()
            .file_name()
            .to_string_lossy()
            .starts_with(".uha-")
    }));
}
#[test]
fn parent_symlink_race_and_replaced_root_do_not_redirect_operations() {
    let temp = Temp::new();
    let output = temp.0.join("root");
    let outside = temp.0.join("outside");
    fs::create_dir(&outside).unwrap();
    let mut root = ExtractionRoot::open(&output).unwrap();
    root.create_directory(OsStr::new("parent"), false).unwrap();
    let running = Arc::new(AtomicBool::new(true));
    let flag = running.clone();
    let a = output.clone();
    let b = outside.clone();
    let attacker = std::thread::spawn(move || {
        while flag.load(Ordering::Relaxed) {
            if fs::rename(a.join("parent"), a.join("parked")).is_ok() {
                let _ = symlink(&b, a.join("parent"));
                if fs::symlink_metadata(a.join("parent")).is_ok_and(|m| m.file_type().is_symlink())
                {
                    let _ = fs::remove_file(a.join("parent"));
                }
                let _ = fs::rename(a.join("parked"), a.join("parent"));
            }
        }
    });
    for _ in 0..300 {
        let _ = root.write(OsStr::new("parent/file"), b"data", true);
    }
    running.store(false, Ordering::Relaxed);
    attacker.join().unwrap();
    assert_eq!(fs::read_dir(&outside).unwrap().count(), 0);
    // A replaced parent after earlier successful writes cannot redirect later ones.
    if !output.join("parent").exists() {
        fs::create_dir(output.join("parent")).unwrap();
    }
    fs::rename(output.join("parent"), output.join("old-parent")).unwrap();
    symlink(&outside, output.join("parent")).unwrap();
    assert!(
        root.write(OsStr::new("parent/later"), b"BAD", true)
            .is_err()
    );
    assert_eq!(fs::read_dir(&outside).unwrap().count(), 0);
    let anchored = temp.0.join("anchored");
    fs::rename(&output, &anchored).unwrap();
    symlink(&outside, &output).unwrap();
    root.write(OsStr::new("after"), b"anchored", false).unwrap();
    assert_eq!(fs::read(anchored.join("after")).unwrap(), b"anchored");
    assert_eq!(fs::read_dir(outside).unwrap().count(), 0);
}
