//! Owned filesystem operations and metadata diagnostics.
#![warn(clippy::all)]
use std::{fmt, io};
#[derive(Debug)]
pub enum PlatformError {
    Io(io::Error),
    UnsafePath,
    NameCollision,
    SourceChanged,
    UnsupportedObject,
    LimitExceeded,
    AllocationFailed,
}
impl fmt::Display for PlatformError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Io(e) => e.fmt(f),
            Self::UnsafePath => f.write_str("unsafe output path"),
            Self::NameCollision => f.write_str("archive names alias the same filesystem entry"),
            Self::SourceChanged => f.write_str("source changed while being read"),
            Self::UnsupportedObject => f.write_str("unsupported filesystem object"),
            Self::LimitExceeded => f.write_str("filesystem metadata exceeds format limits"),
            Self::AllocationFailed => f.write_str("memory allocation failed"),
        }
    }
}
impl std::error::Error for PlatformError {
    fn source(&self) -> Option<&(dyn std::error::Error + 'static)> {
        match self {
            Self::Io(e) => Some(e),
            _ => None,
        }
    }
}
impl From<io::Error> for PlatformError {
    fn from(e: io::Error) -> Self {
        Self::Io(e)
    }
}
impl From<std::collections::TryReserveError> for PlatformError {
    fn from(_: std::collections::TryReserveError) -> Self {
        Self::AllocationFailed
    }
}
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum IssueKind {
    Failed,
    Unsupported,
    Different,
}
#[derive(Debug, Clone)]
pub struct MetadataIssue {
    pub path: Vec<u8>,
    pub field: Vec<u8>,
    pub detail: String,
    pub kind: IssueKind,
}
#[derive(Debug, Default)]
pub struct MetadataReport {
    pub restored: usize,
    pub failed: usize,
    pub unsupported: usize,
    pub different: usize,
    pub issues: Vec<MetadataIssue>,
}
impl MetadataReport {
    pub fn issue(&mut self, path: &[u8], field: &[u8], kind: IssueKind, detail: impl ToString) {
        match kind {
            IssueKind::Failed => self.failed += 1,
            IssueKind::Unsupported => self.unsupported += 1,
            IssueKind::Different => self.different += 1,
        }
        self.issues.push(MetadataIssue {
            path: path.to_vec(),
            field: field.to_vec(),
            detail: detail.to_string(),
            kind,
        });
    }
    pub fn is_exact(&self) -> bool {
        self.failed == 0 && self.unsupported == 0 && self.different == 0
    }
}
#[cfg(unix)]
pub use super::posix::directory::enumerate;
#[cfg(unix)]
pub use super::posix::metadata::{capture, read_source};
#[cfg(unix)]
pub use super::posix::root::ExtractionRoot;
/// Inspect the entry itself, never a symlink's target.
#[cfg(unix)]
pub fn kind(path: &std::path::Path) -> Result<crate::metadata::format::RecordKind, PlatformError> {
    use crate::metadata::format::RecordKind;
    let m = std::fs::symlink_metadata(path)?;
    if m.file_type().is_symlink() {
        Ok(RecordKind::Symlink)
    } else if m.is_file() {
        Ok(RecordKind::File)
    } else if m.is_dir() {
        Ok(RecordKind::Directory)
    } else {
        Err(PlatformError::UnsupportedObject)
    }
}
#[cfg(unix)]
pub fn absolute(path: &std::path::Path) -> std::io::Result<std::path::PathBuf> {
    if path.is_absolute() {
        Ok(path.into())
    } else {
        Ok(std::env::current_dir()?.join(path))
    }
}
#[cfg(unix)]
pub fn remove(path: &std::path::Path) -> std::io::Result<()> {
    if std::fs::symlink_metadata(path)?.is_dir() {
        std::fs::remove_dir(path)
    } else {
        std::fs::remove_file(path)
    }
}

#[cfg(windows)]
pub use super::windows::{
    metadata::{capture, read_source},
    root::{ExtractionRoot, enumerate},
};
#[cfg(windows)]
pub fn kind(path: &std::path::Path) -> Result<crate::metadata::format::RecordKind, PlatformError> {
    let path = super::windows::native::full_path(path)?;
    let file = super::windows::native::open(
        &path,
        super::windows::native::READ_ATTRIBUTES,
        super::windows::native::ALL_SHARE,
    )?;
    Ok(super::windows::native::kind(&file)?)
}
#[cfg(windows)]
pub fn absolute(path: &std::path::Path) -> std::io::Result<std::path::PathBuf> {
    super::windows::metadata::absolute(path)
}

#[cfg(windows)]
pub fn remove(path: &std::path::Path) -> std::io::Result<()> {
    use std::os::windows::fs::MetadataExt;
    let path = super::windows::native::full_path(path)?;
    if std::fs::symlink_metadata(&path)?.file_attributes() & 16 != 0 {
        std::fs::remove_dir(path)
    } else {
        std::fs::remove_file(path)
    }
}
/// DOS bits used by legacy member selection and the portable archive table.
pub(crate) fn dos_attributes(path: &std::path::Path) -> u8 {
    #[cfg(windows)]
    {
        super::windows::metadata::dos_attributes(path).unwrap_or(0)
    }
    #[cfg(unix)]
    {
        use std::os::unix::{ffi::OsStrExt, fs::MetadataExt};
        let Ok(m) = std::fs::metadata(path) else {
            return 0x20;
        };
        let mut bits = 0x20;
        if m.is_dir() {
            bits |= 0x10;
        }
        if m.mode() & 0o200 == 0 {
            bits |= 1;
        }
        let name = path
            .as_os_str()
            .as_bytes()
            .rsplit(|&b| b == b'/')
            .next()
            .unwrap_or_default();
        if name.len() > 1 && name[0] == b'.' {
            bits |= 2;
        }
        bits
    }
}
pub(crate) fn clear_archive_attribute(path: &std::path::Path) -> std::io::Result<()> {
    #[cfg(windows)]
    {
        super::windows::metadata::clear_archive(path)
    }
    #[cfg(unix)]
    {
        let _ = path;
        Ok(())
    }
}
pub(crate) fn create_legacy_directory(path: &std::path::Path) -> std::io::Result<()> {
    let builder = std::fs::DirBuilder::new();
    #[cfg(unix)]
    let builder = {
        use std::os::unix::fs::DirBuilderExt;
        let mut builder = builder;
        builder.mode(0o755);
        builder
    };
    match builder.create(path) {
        Ok(()) => Ok(()),
        Err(e) if e.kind() == std::io::ErrorKind::AlreadyExists => {
            if std::fs::symlink_metadata(path)?.is_dir() {
                Ok(())
            } else {
                Err(e)
            }
        }
        Err(e) => Err(e),
    }
}

/// Capture the source checks needed by creation, optionally preserving metadata.
pub(crate) fn capture_for_create(
    source: &std::path::Path,
    archive_path: Vec<u8>,
    member_index: Option<u32>,
    preserve_metadata: bool,
    report: &mut MetadataReport,
) -> Result<crate::metadata::format::Record, PlatformError> {
    #[cfg(unix)]
    {
        super::posix::metadata::capture_for_create(
            source,
            archive_path,
            member_index,
            preserve_metadata,
            report,
        )
    }
    #[cfg(windows)]
    {
        // Keep the Windows capture path unchanged in this POSIX optimization.
        let _ = preserve_metadata;
        capture(source, archive_path, member_index, report)
    }
}

#[cfg(all(test, unix))]
#[path = "../../tests/support/posix.rs"]
mod source_test_support;
#[cfg(all(test, unix))]
mod source_capture_tests {
    use super::*;
    use crate::metadata::format::{MTIME, RecordKind};
    use std::{
        fs,
        os::unix::fs::{MetadataExt, symlink},
        time::{Duration, UNIX_EPOCH},
    };

    #[test]
    fn metadata_off_retains_source_checks_without_optional_attributes() {
        let temp = source_test_support::Temp::new();
        let path = temp.0.join("source");
        fs::write(&path, b"original").unwrap();
        source_test_support::attr(&path, b"user.uharc.capture", b"\0\xffattribute", false);
        source_test_support::times(&path, false, 1700000001, 1700000002);
        let mut report = MetadataReport::default();
        let full =
            capture_for_create(&path, b"member".to_vec(), Some(0), true, &mut report).unwrap();
        assert!(
            full.attributes
                .iter()
                .any(|a| a.name == b"user.uharc.capture" && a.data == b"\0\xffattribute")
        );
        let lean =
            capture_for_create(&path, b"member".to_vec(), Some(0), false, &mut report).unwrap();
        assert!(
            lean.attributes.is_empty(),
            "metadata-off must not collect optional attributes"
        );
        assert_eq!(lean.kind, RecordKind::File);
        assert_eq!(lean.identity, full.identity);
        assert_eq!(
            lean.identity.unwrap().inode,
            fs::metadata(&path).unwrap().ino()
        );
        assert_eq!(lean.mtime, full.mtime);
        assert_ne!(lean.present & MTIME, 0);
        assert_eq!(read_source(&path, &lean).unwrap(), b"original");
        assert!(report.is_exact());
        // Same inode and size, changed contents/time: identity alone is insufficient.
        fs::write(&path, b"modified").unwrap();
        fs::File::open(&path)
            .unwrap()
            .set_times(
                fs::FileTimes::new().set_modified(UNIX_EPOCH + Duration::from_secs(1700000010)),
            )
            .unwrap();
        assert!(matches!(
            read_source(&path, &lean),
            Err(PlatformError::SourceChanged)
        ));
        // A replacement with identical size and original mtime must still fail.
        fs::rename(&path, temp.0.join("held-inode")).unwrap();
        fs::write(&path, b"original").unwrap();
        source_test_support::times(&path, false, 1700000001, 1700000002);
        assert!(matches!(
            read_source(&path, &lean),
            Err(PlatformError::SourceChanged)
        ));
        fs::remove_file(&path).unwrap();
        symlink(temp.0.join("held-inode"), &path).unwrap();
        assert!(read_source(&path, &lean).is_err());
        let fifo = temp.0.join("fifo");
        source_test_support::fifo(&fifo);
        assert!(matches!(
            capture_for_create(&fifo, vec![], None, false, &mut report),
            Err(PlatformError::UnsupportedObject)
        ));
    }
}
