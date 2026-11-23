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
