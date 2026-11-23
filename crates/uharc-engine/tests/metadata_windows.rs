#![cfg(windows)]
use std::{
    ffi::OsStr,
    fs,
    io::{self, Read},
    os::windows::fs::{MetadataExt, symlink_file},
    path::PathBuf,
    sync::atomic::{AtomicU64, Ordering},
};
use uharc_engine::{
    metadata::format::{AttributeKind, RecordKind},
    platform::fs::{ExtractionRoot, MetadataReport, capture, read_source},
};
static SERIAL: AtomicU64 = AtomicU64::new(0);
struct Temp(PathBuf);
impl Temp {
    fn new() -> Self {
        let path = std::env::temp_dir().join(format!(
            "uha-native-win-{}-{}",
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
fn unicode_security_streams_and_hardlink_capture_restore() {
    let temp = Temp::new();
    let source = temp.0.join("日本語 ♥.txt");
    fs::write(&source, b"payload").unwrap();
    let mut stream = source.as_os_str().to_owned();
    stream.push(":binary:$DATA");
    fs::write(&stream, [0, 1, 255, 0, 42]).unwrap();
    let mut empty = source.as_os_str().to_owned();
    empty.push(":empty:$DATA");
    fs::write(&empty, []).unwrap();
    let mut report = MetadataReport::default();
    let record = capture(
        &source,
        "日本語 ♥.txt".as_bytes().to_vec(),
        Some(0),
        &mut report,
    )
    .unwrap();
    assert!(report.is_exact(), "{report:?}");
    assert_eq!(record.kind, RecordKind::File);
    assert!(
        record
            .attributes
            .iter()
            .any(|a| a.kind == AttributeKind::Security)
    );
    assert!(
        record
            .attributes
            .iter()
            .any(|a| a.kind == AttributeKind::Stream
                && a.name == b"binary"
                && a.data == [0, 1, 255, 0, 42])
    );
    let data = read_source(&source, &record).unwrap();
    let output = temp.0.join("out");
    let mut root = ExtractionRoot::open(&output).unwrap();
    root.write(OsStr::new("日本語 ♥.txt"), &data, false)
        .unwrap();
    root.hardlink(OsStr::new("copy"), OsStr::new("日本語 ♥.txt"), false)
        .unwrap();
    root.apply(OsStr::new("日本語 ♥.txt"), &record, &mut report)
        .unwrap();
    root.verify(OsStr::new("日本語 ♥.txt"), &record, &mut report)
        .unwrap();
    assert!(report.is_exact(), "{report:?}");
    let actual = capture(&output.join("copy"), b"copy".to_vec(), Some(0), &mut report).unwrap();
    assert_eq!(actual.identity.unwrap().links, 2);
    assert_eq!(fs::read(output.join("copy")).unwrap(), data);
    let mut added = output.join("日本語 ♥.txt").into_os_string();
    added.push(":extra:$DATA");
    fs::write(&added, b"extra").unwrap();
    root.verify(OsStr::new("日本語 ♥.txt"), &record, &mut report)
        .unwrap();
    assert!(report.different > 0);
}
#[test]
fn traversal_aliases_atomic_failures_and_links() {
    let temp = Temp::new();
    let mut root = ExtractionRoot::open(&temp.0.join("out")).unwrap();
    root.write(OsStr::new("Dir/data"), b"original", false)
        .unwrap();
    for path in [
        "../escape",
        "/escape",
        "Dir/../escape",
        "Dir//data",
        "CON",
        "com¹",
        "NUL.txt",
        "Dir/data:stream",
        "dir/other",
    ] {
        assert!(
            root.write(OsStr::new(path), b"bad", true).is_err(),
            "{path}"
        );
    }
    // A non-retriable source failure must retain the existing destination.
    struct Broken;
    impl Read for Broken {
        fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
            Err(io::ErrorKind::Other.into())
        }
    }
    assert!(
        root.write_from(OsStr::new("Dir/data"), &mut Broken, true)
            .is_err()
    );
    assert_eq!(fs::read(temp.0.join("out/Dir/data")).unwrap(), b"original");
    assert_eq!(fs::read_dir(temp.0.join("out/Dir")).unwrap().count(), 1);
    root.hardlink(OsStr::new("external"), OsStr::new("Dir/data"), false)
        .unwrap();
    root.write(OsStr::new("Dir/data"), b"replacement", true)
        .unwrap();
    assert_eq!(fs::read(temp.0.join("out/external")).unwrap(), b"original");
    let probe = temp.0.join("probe");
    match symlink_file("out/Dir/data", &probe) {
        Ok(()) => {
            root.symlink(OsStr::new("Dir/link"), OsStr::new("data"), false, false)
                .unwrap();
            assert!(
                root.write(OsStr::new("Dir/link/escape"), b"bad", false)
                    .is_err()
            );
            assert!(
                root.symlink(OsStr::new("bad"), OsStr::new("../escape"), false, false)
                    .is_err()
            );
        }
        Err(e) if e.raw_os_error() == Some(1314) => (),
        Err(e) => panic!("symlink fixture: {e}"),
    }
    assert!(
        fs::metadata(temp.0.join("out/Dir/data"))
            .unwrap()
            .file_attributes()
            & 16
            == 0
    );
}
