//! Owned Windows metadata capture, restoration and verification.
#![warn(clippy::all)]
#![forbid(unsafe_code)]
use super::{native, root::ExtractionRoot};
use crate::{
    metadata::format::*,
    platform::{
        fs::{IssueKind, MetadataReport, PlatformError},
        windows_rules::{self, Security},
    },
};
use std::{
    ffi::OsStr,
    fs::{File, OpenOptions},
    io::{self, Read, Write},
    os::windows::fs::OpenOptionsExt,
    path::{Path, PathBuf},
};
type Result<T> = std::result::Result<T, PlatformError>;
const ATTRIBUTE_MASK: u32 = 1 | 2 | 4 | 32 | 0x2000;
const SECURITY_NAME: &[u8] = b"win32.owner-group-dacl.v1";
fn problem(
    report: &mut MetadataReport,
    path: &[u8],
    field: &[u8],
    error: impl ToString,
    unsupported: bool,
) {
    report.issue(
        path,
        field,
        if unsupported {
            IssueKind::Unsupported
        } else {
            IssueKind::Failed
        },
        error,
    );
}
fn os_problem(report: &mut MetadataReport, path: &[u8], field: &[u8], error: io::Error) {
    let unsupported = matches!(error.raw_os_error(), Some(1 | 50));
    problem(report, path, field, error, unsupported);
}
fn same(a: FileIdentity, b: FileIdentity) -> bool {
    (a.device, a.inode, a.inode_high) == (b.device, b.inode, b.inode_high)
}
fn read_file(file: &mut File, size: u64, limit: usize) -> Result<Vec<u8>> {
    if size > limit as u64 {
        return Err(PlatformError::LimitExceeded);
    }
    if file.metadata()?.len() != size {
        return Err(PlatformError::SourceChanged);
    }
    let mut data = Vec::new();
    data.try_reserve_exact(size as usize)?;
    data.resize(size as usize, 0);
    file.read_exact(&mut data)?;
    if file.metadata()?.len() != size {
        return Err(PlatformError::SourceChanged);
    }
    Ok(data)
}
fn stream_path(path: &Path, name: &str) -> Result<PathBuf> {
    if !windows_rules::stream_name(name) {
        return Err(PlatformError::UnsafePath);
    }
    let mut value = path.as_os_str().to_owned();
    value.push(":");
    value.push(name);
    value.push(":$DATA");
    native::wide(&value)?;
    Ok(value.into())
}
fn streams(
    path: &Path,
    record: &mut Record,
    report: &mut MetadataReport,
    preserve_access: bool,
) -> Result<()> {
    let streams = match native::stream_list(path) {
        Ok(s) => s,
        Err(e) => {
            os_problem(report, &record.path, b"streams", e);
            return Ok(());
        }
    };
    let mut total = 0usize;
    for (name, size) in streams {
        let name = name.to_str().ok_or(PlatformError::UnsafePath)?;
        if name == "::$DATA" {
            continue;
        }
        let Some(name) = name
            .strip_prefix(':')
            .and_then(|n| n.strip_suffix(":$DATA"))
        else {
            problem(
                report,
                &record.path,
                b"stream",
                "unsupported stream type",
                true,
            );
            continue;
        };
        if size > (MAX_BYTES - total) as u64 {
            return Err(PlatformError::LimitExceeded);
        }
        let path = stream_path(path, name)?;
        let mut file = match native::open(
            &path,
            native::READ
                | if preserve_access {
                    native::WRITE_ATTRIBUTES
                } else {
                    0
                },
            1,
        ) {
            Ok(f) => f,
            Err(e) => {
                os_problem(report, &record.path, b"stream", e);
                continue;
            }
        };
        if preserve_access && let Err(e) = native::set_times(&file, None, Some(u64::MAX), None) {
            os_problem(report, &record.path, b"stream verification access time", e);
            continue;
        }
        match read_file(&mut file, size, MAX_BYTES - total) {
            Ok(data) => {
                total += data.len();
                record.attributes.try_reserve(1)?;
                record.attributes.push(Attribute {
                    platform: Platform::Windows,
                    kind: AttributeKind::Stream,
                    name: name.as_bytes().to_vec(),
                    data,
                });
            }
            Err(e) => problem(report, &record.path, b"stream", e, false),
        }
    }
    Ok(())
}
fn capture_native(
    source: &Path,
    path: Vec<u8>,
    member_index: Option<u32>,
    report: &mut MetadataReport,
    preserve_access: bool,
) -> Result<Record> {
    let source = native::full_path(source)?;
    let file = native::open(&source, native::READ_ATTRIBUTES, 1)?;
    let kind = match native::kind(&file) {
        Ok(k) => k,
        Err(e) => {
            problem(
                report,
                &path,
                b"entry type",
                "unsupported reparse point or non-disk object (junctions are not traversed)",
                true,
            );
            return Err(e.into());
        }
    };
    let before = native::basic(&file)?;
    let mut identity = native::identity(&file)?;
    let mut record = Record::new(path, kind, Platform::Windows);
    record.member_index = member_index;
    record.windows_attributes = before.attributes;
    record.present = WINATTR | ATIME | MTIME | BTIME;
    record.atime = windows_rules::timestamp(before.access as u64);
    record.mtime = windows_rules::timestamp(before.modified as u64);
    record.btime = windows_rules::timestamp(before.creation as u64);
    if kind == RecordKind::Symlink {
        record.link_target = native::link_target(&file)?;
        if before.attributes & 16 != 0 {
            record.present |= LINK_DIRECTORY;
        }
        identity.size = 0;
    }
    record.identity = Some(identity);
    match native::open(&source, native::READ_CONTROL, native::ALL_SHARE)
        .and_then(|f| native::security(&f))
    {
        Ok(data) => record.attributes.push(Attribute {
            platform: Platform::Windows,
            kind: AttributeKind::Security,
            name: SECURITY_NAME.to_vec(),
            data,
        }),
        Err(e) => os_problem(report, &record.path, b"owner/group/DACL", e),
    }
    if kind != RecordKind::Symlink {
        streams(&source, &mut record, report, preserve_access)?;
    }
    let after = native::basic(&file)?;
    if !same(identity, native::identity(&file)?) || before.modified != after.modified {
        return Err(PlatformError::SourceChanged);
    }
    Ok(record)
}
pub fn capture(
    source: &Path,
    path: Vec<u8>,
    member_index: Option<u32>,
    report: &mut MetadataReport,
) -> Result<Record> {
    capture_native(source, path, member_index, report, false)
}
pub fn read_source(source: &Path, record: &Record) -> Result<Vec<u8>> {
    if record.kind != RecordKind::File {
        return Err(PlatformError::UnsupportedObject);
    }
    let expected = record.identity.ok_or(PlatformError::SourceChanged)?;
    let source = native::full_path(source)?;
    let mut file = native::open(&source, native::READ, 1)?;
    let before = native::basic(&file)?;
    let id = native::identity(&file)?;
    if native::kind(&file)? != RecordKind::File
        || !same(expected, id)
        || id.size != expected.size
        || record.present & MTIME != 0
            && record.mtime != windows_rules::timestamp(before.modified as u64)
    {
        return Err(PlatformError::SourceChanged);
    }
    let data = read_file(&mut file, id.size, u32::MAX as usize)?;
    if native::basic(&file)?.modified != before.modified {
        return Err(PlatformError::SourceChanged);
    }
    Ok(data)
}
fn restore_stream(path: &Path, attribute: &Attribute) -> Result<()> {
    let name = std::str::from_utf8(&attribute.name).map_err(|_| PlatformError::UnsafePath)?;
    let path = stream_path(path, name)?;
    let mut file = OpenOptions::new()
        .write(true)
        .create(true)
        .truncate(true)
        .share_mode(native::ALL_SHARE)
        .custom_flags(0x2200000)
        .open(path)?;
    file.write_all(&attribute.data)?;
    file.sync_all()?;
    native::finish(file)?;
    Ok(())
}
impl ExtractionRoot {
    pub fn apply(
        &mut self,
        path: &OsStr,
        record: &Record,
        report: &mut MetadataReport,
    ) -> Result<()> {
        let resolved = self.resolve(path, false)?;
        let file = native::open(&resolved.path, native::MAXIMUM_ALLOWED, 3)?;
        let kind = native::kind(&file)?;
        if kind != record.kind && !(record.kind == RecordKind::Hardlink && kind == RecordKind::File)
        {
            return Err(PlatformError::SourceChanged);
        }
        let path = path.to_str().ok_or(PlatformError::UnsafePath)?.as_bytes();
        if record.present & (MODE | OWNER | FLAGS) != 0 {
            problem(
                report,
                path,
                b"POSIX metadata",
                "POSIX mode, ownership and native flags are not representable by this backend",
                true,
            );
        }
        for attribute in &record.attributes {
            if attribute.platform != Platform::Windows
                || !matches!(
                    attribute.kind,
                    AttributeKind::Stream | AttributeKind::Security
                )
            {
                problem(
                    report,
                    path,
                    &attribute.name,
                    "unsupported native metadata namespace",
                    true,
                );
                continue;
            }
            if attribute.kind == AttributeKind::Stream {
                if kind == RecordKind::Symlink {
                    problem(
                        report,
                        path,
                        b"stream",
                        "streams on symlinks are not supported",
                        true,
                    );
                } else if let Err(e) = restore_stream(&resolved.path, attribute) {
                    problem(report, path, &attribute.name, e, false);
                }
            }
        }
        if record.present & WINATTR != 0 {
            if record.windows_attributes & !(ATTRIBUTE_MASK | 16 | 0x400 | 128) != 0 {
                problem(
                    report,
                    path,
                    b"Windows attributes",
                    "storage-specific attribute flags cannot be restored",
                    true,
                );
            }
            if let Err(e) = native::attributes(&file, record.windows_attributes & ATTRIBUTE_MASK) {
                os_problem(report, path, b"Windows attributes", e);
            }
        }
        for attribute in &record.attributes {
            if attribute.platform == Platform::Windows && attribute.kind == AttributeKind::Security
            {
                if attribute.name != SECURITY_NAME {
                    problem(
                        report,
                        path,
                        b"security",
                        "invalid or unsupported security descriptor",
                        false,
                    );
                } else if let Err(e) = native::restore_security(&file, &attribute.data) {
                    os_problem(report, path, b"owner/group/DACL", e);
                }
            }
        }
        let mut time = |value: Timestamp, bit: u32, field: &[u8]| {
            if record.present & bit == 0 {
                return None;
            }
            let ticks = windows_rules::ticks(value);
            if ticks.is_none() {
                problem(
                    report,
                    path,
                    field,
                    "timestamp cannot be represented by SetFileTime",
                    true,
                );
            } else if value.nanoseconds % 100 != 0 {
                report.issue(
                    path,
                    field,
                    IssueKind::Different,
                    "timestamp rounded to 100 ns",
                );
            }
            ticks
        };
        let access = time(record.atime, ATIME, b"atime");
        let modified = time(record.mtime, MTIME, b"mtime");
        let birth = time(record.btime, BTIME, b"btime");
        if (access.is_some() || modified.is_some() || birth.is_some())
            && let Err(e) = native::set_times(&file, birth, access, modified)
        {
            os_problem(report, path, b"timestamps", e);
        }
        report.restored += 1;
        Ok(())
    }
    pub fn verify(
        &mut self,
        path: &OsStr,
        record: &Record,
        report: &mut MetadataReport,
    ) -> Result<()> {
        let resolved = self.resolve(path, false)?;
        let path = path.to_str().ok_or(PlatformError::UnsafePath)?.as_bytes();
        let actual = capture_native(
            &resolved.path,
            path.to_vec(),
            record.member_index,
            report,
            true,
        )?;
        let mut different = |field: &[u8]| {
            report.issue(
                path,
                field,
                IssueKind::Different,
                "value differs after restoration",
            )
        };
        if actual.kind != record.kind
            && !(record.kind == RecordKind::Hardlink && actual.kind == RecordKind::File)
        {
            different(b"type");
        }
        if record.present & WINATTR != 0
            && (record.windows_attributes ^ actual.windows_attributes) & ATTRIBUTE_MASK != 0
        {
            different(b"Windows attributes");
        }
        for (bit, field, expected, actual) in [
            (ATIME, b"atime".as_slice(), record.atime, actual.atime),
            (MTIME, b"mtime", record.mtime, actual.mtime),
            (BTIME, b"btime", record.btime, actual.btime),
        ] {
            if record.present & bit != 0 && expected != actual {
                different(field);
            }
        }
        if record.kind == RecordKind::Symlink && actual.link_target != record.link_target {
            different(b"symlink target");
        }
        for expected in &record.attributes {
            if expected.platform != Platform::Windows {
                continue;
            }
            let found = actual.attributes.iter().find(|a| {
                a.platform == Platform::Windows
                    && a.kind == expected.kind
                    && a.name == expected.name
            });
            match expected.kind {
                AttributeKind::Stream => {
                    if found.is_none_or(|a| a.data != expected.data) {
                        different(&expected.name);
                    }
                }
                AttributeKind::Security => {
                    let equal = Security::parse(&expected.data)
                        .zip(found.and_then(|a| Security::parse(&a.data)))
                        .is_some_and(|(a, b)| a.equivalent(&b));
                    if !equal {
                        different(b"owner/group/DACL");
                    }
                }
                _ => (),
            }
        }
        for attribute in &actual.attributes {
            if attribute.kind == AttributeKind::Stream
                && !record.attributes.iter().any(|a| {
                    a.platform == Platform::Windows
                        && a.kind == AttributeKind::Stream
                        && a.name == attribute.name
                })
            {
                different(&attribute.name);
            }
        }
        Ok(())
    }
}
pub(in crate::platform) fn clear_archive(path: &Path) -> io::Result<()> {
    let path = native::full_path(path)?;
    let file = native::open(
        &path,
        native::READ_ATTRIBUTES | native::WRITE_ATTRIBUTES,
        native::ALL_SHARE,
    )?;
    native::attributes(&file, native::basic(&file)?.attributes & !32)
}
pub(in crate::platform) fn dos_attributes(path: &Path) -> io::Result<u8> {
    let path = native::full_path(path)?;
    let file = native::open(&path, native::READ_ATTRIBUTES, native::ALL_SHARE)?;
    Ok((native::basic(&file)?.attributes & 0x37) as u8)
}
pub(in crate::platform) fn absolute(path: &Path) -> io::Result<PathBuf> {
    let path = native::full_path(path)?;
    let text = path.to_str().ok_or(io::ErrorKind::InvalidData)?;
    let text = if let Some(unc) = text.strip_prefix("\\\\?\\UNC\\") {
        format!("\\\\{unc}")
    } else {
        text.strip_prefix("\\\\?\\").unwrap_or(text).to_owned()
    };
    Ok(PathBuf::from(text.replace('\\', "/")))
}
impl ExtractionRoot {
    pub(crate) fn write_legacy(&mut self, path: &OsStr, bytes: &[u8], replace: bool) -> Result<()> {
        self.write(path, bytes, replace)
    }
    pub(crate) fn restore_legacy(
        &mut self,
        path: &OsStr,
        time: crate::archive::DosTimestamp,
        attributes: u8,
    ) {
        let Ok(resolved) = self.resolve(path, false) else {
            return;
        };
        let Ok(file) = native::open(
            &resolved.path,
            native::READ_ATTRIBUTES | native::WRITE_ATTRIBUTES,
            native::ALL_SHARE,
        ) else {
            return;
        };
        if let Some(ticks) = crate::platform::time::from_dos(time).and_then(|seconds| {
            windows_rules::ticks(Timestamp {
                seconds,
                nanoseconds: 0,
            })
        }) {
            let _ = native::set_times(&file, None, Some(ticks), Some(ticks));
        }
        if attributes & 1 != 0
            && let Ok(basic) = native::basic(&file)
        {
            let _ = native::attributes(&file, basic.attributes | 1);
        }
    }
}
