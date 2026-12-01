//! Capture, restore and verify portable records through owned filesystem handles.
#![warn(clippy::all)]
#![forbid(unsafe_code)]
use super::{
    attributes::Target,
    ffi,
    root::{ExtractionRoot, Opened},
};
use crate::{
    metadata::format::*,
    platform::fs::{IssueKind, MetadataReport, PlatformError},
};
use std::{
    ffi::{CString, OsStr},
    fs::{self, FileTimes, Metadata, OpenOptions, Permissions},
    io::{self, Read},
    os::unix::{
        ffi::OsStrExt,
        fs::{MetadataExt, OpenOptionsExt, PermissionsExt},
    },
    path::Path,
    time::{Duration, SystemTime, UNIX_EPOCH},
};
type Result<T> = std::result::Result<T, PlatformError>;
#[cfg(target_os = "macos")]
use std::os::macos::fs::MetadataExt as DarwinMetadata;
fn native() -> Platform {
    #[cfg(target_os = "macos")]
    {
        Platform::Macos
    }
    #[cfg(target_os = "linux")]
    {
        Platform::Linux
    }
}
fn kind(m: &Metadata) -> Result<RecordKind> {
    if m.is_file() {
        Ok(RecordKind::File)
    } else if m.is_dir() {
        Ok(RecordKind::Directory)
    } else if m.file_type().is_symlink() {
        Ok(RecordKind::Symlink)
    } else {
        Err(PlatformError::UnsupportedObject)
    }
}
fn identity(m: &Metadata) -> FileIdentity {
    FileIdentity {
        device: m.dev(),
        inode: m.ino(),
        inode_high: 0,
        links: m.nlink(),
        size: if m.is_file() { m.len() } else { 0 },
    }
}
fn same(a: &Metadata, b: &Metadata) -> bool {
    a.dev() == b.dev() && a.ino() == b.ino() && a.file_type() == b.file_type()
}
fn access(m: &Metadata) -> Timestamp {
    Timestamp {
        seconds: m.atime(),
        nanoseconds: m.atime_nsec() as u32,
    }
}
fn modified(m: &Metadata) -> Timestamp {
    Timestamp {
        seconds: m.mtime(),
        nanoseconds: m.mtime_nsec() as u32,
    }
}
fn system_time(t: Timestamp) -> io::Result<SystemTime> {
    if t.nanoseconds >= 1_000_000_000 {
        return Err(io::ErrorKind::InvalidInput.into());
    }
    let base = if t.seconds < 0 {
        UNIX_EPOCH.checked_sub(Duration::from_secs(t.seconds.unsigned_abs()))
    } else {
        UNIX_EPOCH.checked_add(Duration::from_secs(t.seconds as u64))
    };
    base.and_then(|b| b.checked_add(Duration::from_nanos(u64::from(t.nanoseconds))))
        .ok_or_else(|| io::ErrorKind::InvalidInput.into())
}
#[cfg(target_os = "linux")]
fn timestamp(t: SystemTime) -> Timestamp {
    match t.duration_since(UNIX_EPOCH) {
        Ok(d) => Timestamp {
            seconds: d.as_secs() as i64,
            nanoseconds: d.subsec_nanos(),
        },
        Err(e) => {
            let d = e.duration();
            if d.subsec_nanos() == 0 {
                Timestamp {
                    seconds: -(d.as_secs() as i64),
                    nanoseconds: 0,
                }
            } else {
                Timestamp {
                    seconds: -(d.as_secs() as i64) - 1,
                    nanoseconds: 1_000_000_000 - d.subsec_nanos(),
                }
            }
        }
    }
}
fn unsupported(error: &io::Error) -> bool {
    error.kind() == io::ErrorKind::Unsupported
        || error.raw_os_error() == Some(if cfg!(target_os = "macos") { 78 } else { 38 })
}
fn problem(report: &mut MetadataReport, path: &[u8], field: &[u8], error: io::Error) {
    report.issue(
        path,
        field,
        if unsupported(&error) {
            IssueKind::Unsupported
        } else {
            IssueKind::Failed
        },
        error,
    );
}
fn different(report: &mut MetadataReport, path: &[u8], field: &[u8]) {
    report.issue(
        path,
        field,
        IssueKind::Different,
        "restored metadata differs from the archive",
    );
}
fn capture_attributes(
    target: &Target<'_>,
    record: &mut Record,
    report: &mut MetadataReport,
) -> Result<()> {
    let names = match target.names() {
        Ok(n) => n,
        Err(e) => {
            problem(report, &record.path, b"extended attributes", e);
            return Ok(());
        }
    };
    for name in names {
        #[cfg(target_os = "macos")]
        if name == b"com.apple.decmpfs" {
            report.issue(
                &record.path,
                &name,
                IssueKind::Unsupported,
                "filesystem compression representation is not replayed",
            );
            continue;
        }
        let c_name = CString::new(name.as_slice()).map_err(|_| PlatformError::UnsafePath)?;
        match target.read(&c_name) {
            Ok(data) => {
                if record.attributes.len() == MAX_RECORDS {
                    return Err(PlatformError::LimitExceeded);
                }
                record.attributes.try_reserve(1)?;
                record.attributes.push(Attribute {
                    platform: native(),
                    kind: AttributeKind::Xattr,
                    name,
                    data,
                });
            }
            Err(e) => problem(report, &record.path, &name, e),
        }
    }
    Ok(())
}
pub fn capture(
    source: &Path,
    archive_path: Vec<u8>,
    member_index: Option<u32>,
    report: &mut MetadataReport,
) -> Result<Record> {
    capture_for_create(source, archive_path, member_index, true, report)
}
/// Optional preserved metadata is separate from mandatory source validation.
pub(crate) fn capture_for_create(
    source: &Path,
    archive_path: Vec<u8>,
    member_index: Option<u32>,
    preserve_metadata: bool,
    report: &mut MetadataReport,
) -> Result<Record> {
    let before = fs::symlink_metadata(source)?;
    let kind = kind(&before)?;
    let mut record = Record::new(archive_path, kind, native());
    record.member_index = member_index;
    record.mode = before.mode() & 0o7777;
    record.uid = before.uid();
    record.gid = before.gid();
    record.identity = Some(identity(&before));
    record.present = MODE | OWNER | ATIME | MTIME;
    record.atime = access(&before);
    record.mtime = modified(&before);
    #[cfg(target_os = "macos")]
    {
        record.btime = Timestamp {
            seconds: before.st_birthtime(),
            nanoseconds: before.st_birthtime_nsec() as u32,
        };
        record.native_flags = u64::from(before.st_flags());
        record.present |= BTIME | FLAGS;
    }
    if kind == RecordKind::Symlink {
        record.link_target = fs::read_link(source)?.as_os_str().as_bytes().to_vec();
        if record.link_target.len() > MAX_PATH {
            return Err(PlatformError::LimitExceeded);
        }
        if fs::metadata(source).is_ok_and(|m| m.is_dir()) {
            record.present |= LINK_DIRECTORY;
        }
    }
    let flags = if kind == RecordKind::Symlink {
        ffi::INSPECT
    } else {
        ffi::NOFOLLOW
            | ffi::NONBLOCK
            | if kind == RecordKind::Directory {
                ffi::DIRECTORY
            } else {
                0
            }
    };
    let file = OpenOptions::new()
        .read(true)
        .custom_flags(flags | ffi::CLOEXEC)
        .open(source)?;
    if !same(&before, &file.metadata()?) {
        return Err(PlatformError::SourceChanged);
    }
    if preserve_metadata {
        #[cfg(target_os = "linux")]
        let link_path = if kind == RecordKind::Symlink {
            Some(
                CString::new(source.as_os_str().as_bytes())
                    .map_err(|_| PlatformError::UnsafePath)?,
            )
        } else {
            None
        };
        let target = Target {
            file: &file,
            #[cfg(target_os = "linux")]
            link: link_path.as_deref(),
        };
        capture_attributes(&target, &mut record, report)?;
        #[cfg(target_os = "macos")]
        if kind != RecordKind::Symlink {
            match super::darwin::acl_text(&file) {
                Ok(data) => record.attributes.push(Attribute {
                    platform: Platform::Macos,
                    kind: AttributeKind::Acl,
                    name: b"darwin.acl.text".to_vec(),
                    data,
                }),
                Err(e) => problem(report, &record.path, b"ACL", e),
            }
        }
        #[cfg(target_os = "linux")]
        {
            if kind != RecordKind::Symlink {
                match ffi::get_flags(&file) {
                    Ok(flags) => {
                        record.native_flags = u64::from(flags);
                        record.present |= FLAGS;
                    }
                    Err(e) if unsupported(&e) || e.raw_os_error() == Some(22) => (),
                    Err(e) => problem(report, &record.path, b"flags", e),
                }
            }
            if let Ok(t) = file.metadata()?.created() {
                record.btime = timestamp(t);
                record.present |= BTIME;
            }
        }
    }
    let after = fs::symlink_metadata(source)?;
    if !same(&before, &after) || before.len() != after.len() || before.mode() != after.mode() {
        return Err(PlatformError::SourceChanged);
    }
    Ok(record)
}
pub fn read_source(source: &Path, record: &Record) -> Result<Vec<u8>> {
    if record.kind != RecordKind::File {
        return Err(PlatformError::UnsupportedObject);
    }
    let expected = record.identity.ok_or(PlatformError::SourceChanged)?;
    if expected.size > u64::from(u32::MAX) {
        return Err(PlatformError::LimitExceeded);
    }
    let mut file = OpenOptions::new()
        .read(true)
        .custom_flags(ffi::NOFOLLOW | ffi::NONBLOCK | ffi::CLOEXEC)
        .open(source)?;
    let before = file.metadata()?;
    let valid = |m: &Metadata| {
        m.is_file()
            && m.dev() == expected.device
            && m.ino() == expected.inode
            && m.len() == expected.size
            && (record.present & MTIME == 0 || modified(m) == record.mtime)
    };
    if !valid(&before) {
        return Err(PlatformError::SourceChanged);
    }
    let mut data = Vec::new();
    data.try_reserve_exact(expected.size as usize)?;
    data.resize(expected.size as usize, 0);
    file.read_exact(&mut data)?;
    let mut extra = [0u8; 1];
    if file.read(&mut extra)? != 0 || !valid(&file.metadata()?) {
        return Err(PlatformError::SourceChanged);
    }
    Ok(data)
}
#[cfg(target_os = "linux")]
fn link_path(node: &Opened) -> Option<CString> {
    use std::os::fd::AsRawFd;
    if !node.metadata.file_type().is_symlink() {
        return None;
    }
    let parent = node.parent.as_ref()?;
    let mut path = format!("/proc/self/fd/{}/", parent.directory.as_raw_fd()).into_bytes();
    path.extend_from_slice(parent.leaf.to_bytes());
    CString::new(path).ok()
}
fn set_times(node: &Opened, atime: Option<Timestamp>, mtime: Option<Timestamp>) -> io::Result<()> {
    if atime.is_some_and(|t| t.nanoseconds >= 1_000_000_000)
        || mtime.is_some_and(|t| t.nanoseconds >= 1_000_000_000)
    {
        return Err(io::ErrorKind::InvalidInput.into());
    }
    #[cfg(target_os = "linux")]
    if node.metadata.file_type().is_symlink() {
        let p = node.parent.as_ref().ok_or(io::ErrorKind::InvalidInput)?;
        return ffi::link_times(&p.directory, &p.leaf, atime, mtime);
    }
    let mut times = FileTimes::new();
    if let Some(t) = atime {
        times = times.set_accessed(system_time(t)?);
    }
    if let Some(t) = mtime {
        times = times.set_modified(system_time(t)?);
    }
    node.file.set_times(times)
}
fn acl_attribute(a: &Attribute) -> bool {
    a.kind == AttributeKind::Acl
        || a.platform == Platform::Linux
            && a.kind == AttributeKind::Xattr
            && matches!(
                a.name.as_slice(),
                b"system.posix_acl_access" | b"system.posix_acl_default"
            )
}
fn apply_attributes(
    _node: &Opened,
    target: &Target<'_>,
    path: &[u8],
    record: &Record,
    report: &mut MetadataReport,
    acl_phase: bool,
) {
    for a in &record.attributes {
        if acl_attribute(a) != acl_phase {
            continue;
        }
        if a.platform != native() && a.platform != Platform::Posix {
            report.issue(
                path,
                &a.name,
                IssueKind::Unsupported,
                "attribute belongs to another operating system",
            );
            continue;
        }
        #[cfg(target_os = "macos")]
        if a.kind == AttributeKind::Acl && a.name == b"darwin.acl.text" {
            if record.kind == RecordKind::Symlink {
                report.issue(
                    path,
                    b"ACL",
                    IssueKind::Unsupported,
                    "symlink ACLs are unsupported",
                );
            } else if let Err(e) = super::darwin::apply_acl(&_node.file, &a.data) {
                problem(report, path, b"ACL", e);
            }
            continue;
        }
        if a.kind != AttributeKind::Xattr {
            report.issue(
                path,
                &a.name,
                IssueKind::Unsupported,
                "attribute type is unsupported by this backend",
            );
            continue;
        }
        #[cfg(target_os = "macos")]
        if a.name == b"com.apple.decmpfs" {
            report.issue(
                path,
                &a.name,
                IssueKind::Unsupported,
                "filesystem compression representation is not replayed",
            );
            continue;
        }
        let name = match CString::new(a.name.as_slice()) {
            Ok(n) => n,
            Err(_) => {
                problem(report, path, &a.name, io::ErrorKind::InvalidInput.into());
                continue;
            }
        };
        if a.name.is_empty() || a.name.len() > MAX_PATH || a.data.len() > MAX_BYTES {
            problem(report, path, &a.name, io::ErrorKind::InvalidInput.into());
            continue;
        }
        if let Err(e) = target.write(&name, &a.data) {
            problem(report, path, &a.name, e);
            continue;
        }
        match target.read(&name) {
            Ok(data) if data != a.data => report.issue(
                path,
                &a.name,
                IssueKind::Different,
                "operating system changed the restored attribute",
            ),
            Err(e) => problem(report, path, &a.name, e),
            _ => (),
        }
    }
}
#[cfg(target_os = "macos")]
const FLAG_MASK: u32 = 0x1 | 0x2 | 0x4 | 0x8000 | 0x10000 | 0x20000 | 0x40000;
#[cfg(target_os = "linux")]
const FLAG_MASK: u32 = 0x8 | 0x10 | 0x20 | 0x40 | 0x80 | 0x10000;
fn apply_flags(node: &Opened, path: &[u8], record: &Record, report: &mut MetadataReport) {
    if record.present & FLAGS == 0 {
        return;
    }
    if record.platform != native() {
        if record.native_flags != 0 {
            report.issue(
                path,
                b"flags",
                IssueKind::Unsupported,
                "flags belong to another operating system",
            );
        }
        return;
    }
    #[cfg(target_os = "macos")]
    {
        if record.native_flags & !u64::from(FLAG_MASK) != 0 {
            report.issue(
                path,
                b"flags",
                IssueKind::Unsupported,
                "filesystem representation or protected flags cannot be replayed",
            );
        }
        match node.file.metadata() {
            Ok(m) => {
                let current = m.st_flags();
                let desired = (current & !FLAG_MASK) | (record.native_flags as u32 & FLAG_MASK);
                if desired != current
                    && let Err(e) = super::darwin::flags(&node.file, desired)
                {
                    problem(report, path, b"flags", e);
                }
            }
            Err(e) => problem(report, path, b"flags", e),
        }
    }
    #[cfg(target_os = "linux")]
    {
        if record.native_flags as u32 & 0x380ff & !FLAG_MASK != 0 {
            report.issue(
                path,
                b"flags",
                IssueKind::Unsupported,
                "filesystem policy flags cannot be replayed after data creation",
            );
        }
        if node.metadata.file_type().is_symlink() {
            if record.native_flags != 0 {
                report.issue(
                    path,
                    b"flags",
                    IssueKind::Unsupported,
                    "symlink flags are unsupported",
                );
            }
            return;
        }
        match ffi::get_flags(&node.file) {
            Ok(current) => {
                let desired = (current & !FLAG_MASK) | (record.native_flags as u32 & FLAG_MASK);
                if desired != current
                    && let Err(e) = ffi::set_flags(&node.file, desired)
                {
                    problem(report, path, b"flags", e);
                }
            }
            Err(e) => problem(report, path, b"flags", e),
        }
    }
}
impl ExtractionRoot {
    pub fn apply(
        &mut self,
        path: &OsStr,
        record: &Record,
        report: &mut MetadataReport,
    ) -> Result<()> {
        let node = self.open_existing(path)?;
        let expected = if record.kind == RecordKind::Hardlink {
            RecordKind::File
        } else {
            record.kind
        };
        if kind(&node.metadata)? != expected {
            return Err(PlatformError::UnsupportedObject);
        }
        let path = path.as_bytes();
        #[cfg(target_os = "linux")]
        let link = link_path(&node);
        let target = Target {
            file: &node.file,
            #[cfg(target_os = "linux")]
            link: link.as_deref(),
        };
        if record.present & OWNER != 0
            && (node.metadata.uid() != record.uid || node.metadata.gid() != record.gid)
        {
            #[cfg(target_os = "macos")]
            let changed = ffi::owner(&node.file, record.uid, record.gid);
            #[cfg(target_os = "linux")]
            let changed = if expected == RecordKind::Symlink {
                let p = node.parent.as_ref().ok_or(PlatformError::UnsafePath)?;
                ffi::link_owner(&p.directory, &p.leaf, record.uid, record.gid)
            } else {
                ffi::owner(&node.file, record.uid, record.gid)
            };
            if let Err(e) = changed {
                problem(report, path, b"ownership", e);
            }
        }
        apply_attributes(&node, &target, path, record, report, false);
        #[cfg(target_os = "linux")]
        if expected != RecordKind::Symlink
            && matches!(record.platform, Platform::Linux | Platform::Posix)
        {
            for name in [c"system.posix_acl_access", c"system.posix_acl_default"]
                .iter()
                .take(if expected == RecordKind::Directory {
                    2
                } else {
                    1
                })
            {
                if let Err(e) = target.remove(name)
                    && e.raw_os_error() != Some(61)
                    && !unsupported(&e)
                {
                    problem(report, path, name.to_bytes(), e);
                }
            }
        }
        if record.present & MODE != 0 {
            #[cfg(target_os = "linux")]
            let can_set = expected != RecordKind::Symlink;
            #[cfg(target_os = "macos")]
            let can_set = true;
            if can_set {
                if let Err(e) = node
                    .file
                    .set_permissions(Permissions::from_mode(record.mode & 0o7777))
                {
                    problem(report, path, b"mode", e);
                }
            } else if node.metadata.mode() & 0o7777 != record.mode & 0o7777 {
                report.issue(
                    path,
                    b"mode",
                    IssueKind::Unsupported,
                    "symlink modes are not settable on this platform",
                );
            }
        }
        apply_attributes(&node, &target, path, record, report, true);
        if record.present & (ATIME | MTIME) != 0
            && let Err(e) = set_times(
                &node,
                (record.present & ATIME != 0).then_some(record.atime),
                (record.present & MTIME != 0).then_some(record.mtime),
            )
        {
            problem(report, path, b"timestamps", e);
        }
        if record.present & BTIME != 0 {
            #[cfg(target_os = "macos")]
            if let Err(e) = super::darwin::birthtime(&node.file, record.btime) {
                problem(report, path, b"birthtime", e);
            }
            #[cfg(target_os = "linux")]
            report.issue(
                path,
                b"birthtime",
                IssueKind::Unsupported,
                "creation time cannot be restored by this platform",
            );
        }
        if record.present & WINATTR != 0 {
            report.issue(
                path,
                b"Windows attributes",
                IssueKind::Unsupported,
                "Windows attributes have no exact POSIX representation",
            );
        }
        apply_flags(&node, path, record, report);
        report.restored += 1;
        Ok(())
    }
    pub fn verify(
        &mut self,
        path: &OsStr,
        record: &Record,
        report: &mut MetadataReport,
    ) -> Result<()> {
        let node = match self.open_existing(path) {
            Ok(node) => node,
            Err(e) => {
                report.issue(
                    path.as_bytes(),
                    b"metadata verification",
                    IssueKind::Failed,
                    &e,
                );
                return Err(e);
            }
        };
        let expected = if record.kind == RecordKind::Hardlink {
            RecordKind::File
        } else {
            record.kind
        };
        let path = path.as_bytes();
        if kind(&node.metadata)? != expected {
            different(report, path, b"object type");
            return Ok(());
        }
        let m = &node.metadata;
        if record.present & MODE != 0 && m.mode() & 0o7777 != record.mode {
            different(report, path, b"mode");
        }
        if record.present & OWNER != 0 && (m.uid() != record.uid || m.gid() != record.gid) {
            different(report, path, b"ownership");
        }
        if record.present & ATIME != 0 && access(m) != record.atime {
            different(report, path, b"access time");
        }
        if record.present & MTIME != 0 && modified(m) != record.mtime {
            different(report, path, b"modification time");
        }
        #[cfg(target_os = "macos")]
        {
            if record.present & BTIME != 0
                && (m.st_birthtime() != record.btime.seconds
                    || m.st_birthtime_nsec() as u32 != record.btime.nanoseconds)
            {
                different(report, path, b"birthtime");
            }
            if record.present & FLAGS != 0
                && record.platform == Platform::Macos
                && m.st_flags() & FLAG_MASK != record.native_flags as u32 & FLAG_MASK
            {
                different(report, path, b"flags");
            }
        }
        #[cfg(target_os = "linux")]
        if record.present & FLAGS != 0
            && record.platform == Platform::Linux
            && expected != RecordKind::Symlink
        {
            match ffi::get_flags(&node.file) {
                Ok(flags) if flags & FLAG_MASK != record.native_flags as u32 & FLAG_MASK => {
                    different(report, path, b"flags")
                }
                Err(e) => problem(report, path, b"flags verification", e),
                _ => (),
            }
        }
        if expected == RecordKind::Symlink {
            let p = node.parent.as_ref().ok_or(PlatformError::UnsafePath)?;
            let mut target = vec![0; MAX_PATH];
            match ffi::readlink(&p.directory, &p.leaf, &mut target) {
                Ok(n) if target[..n] != record.link_target => {
                    different(report, path, b"symlink target")
                }
                Err(e) => problem(report, path, b"symlink target", e),
                _ => (),
            }
        }
        #[cfg(target_os = "linux")]
        let link = link_path(&node);
        let target = Target {
            file: &node.file,
            #[cfg(target_os = "linux")]
            link: link.as_deref(),
        };
        let mut current = Record::new(path.to_vec(), expected, native());
        capture_attributes(&target, &mut current, report)?;
        for a in &record.attributes {
            if a.platform != native() && a.platform != Platform::Posix {
                continue;
            }
            #[cfg(target_os = "macos")]
            {
                if a.kind == AttributeKind::Acl && a.name == b"darwin.acl.text" {
                    if expected != RecordKind::Symlink {
                        match super::darwin::equal_acl(&node.file, &a.data) {
                            Ok(false) => different(report, path, b"ACL"),
                            Err(e) => problem(report, path, b"ACL", e),
                            _ => (),
                        }
                    }
                    continue;
                }
                if a.name == b"com.apple.decmpfs" {
                    continue;
                }
            }
            if a.kind == AttributeKind::Xattr
                && current
                    .attributes
                    .iter()
                    .find(|b| b.name == a.name)
                    .is_none_or(|b| b.data != a.data)
            {
                different(report, path, &a.name);
            }
        }
        if record.platform == native() || record.platform == Platform::Posix {
            for a in &current.attributes {
                if !record
                    .attributes
                    .iter()
                    .any(|b| b.kind == AttributeKind::Xattr && b.name == a.name)
                {
                    report.issue(
                        path,
                        &a.name,
                        IssueKind::Different,
                        "restored object has an attribute absent from the archive",
                    );
                }
            }
        }
        // Readlink/resource-fork inspection may update atime. Undo only drift
        // caused by verification after an initially correct snapshot.
        if record.present & ATIME != 0 && access(m) == record.atime {
            match node.file.metadata() {
                Ok(after) if !same(m, &after) => report.issue(
                    path,
                    b"access time verification",
                    IssueKind::Failed,
                    "object changed",
                ),
                Ok(after) if access(&after) != record.atime => {
                    if let Err(e) = set_times(&node, Some(record.atime), None) {
                        problem(
                            report,
                            path,
                            b"access time restoration after verification",
                            e,
                        );
                    } else {
                        match node.file.metadata() {
                            Ok(after) if !same(m, &after) || access(&after) != record.atime => {
                                different(report, path, b"access time after verification")
                            }
                            Err(e) => problem(report, path, b"access time readback", e),
                            _ => (),
                        }
                    }
                }
                Err(e) => problem(report, path, b"access time verification", e),
                _ => (),
            }
        }
        Ok(())
    }
}
impl ExtractionRoot {
    pub(crate) fn restore_legacy(
        &mut self,
        path: &OsStr,
        time: crate::archive::DosTimestamp,
        attributes: u8,
    ) {
        let Ok(node) = self.open_existing(path) else {
            return;
        };
        if let Some(seconds) = crate::platform::time::from_dos(time) {
            let time = Timestamp {
                seconds,
                nanoseconds: 0,
            };
            let _ = set_times(&node, Some(time), Some(time));
        }
        if attributes & 1 != 0 {
            let _ = node
                .file
                .set_permissions(Permissions::from_mode(node.metadata.mode() & !0o222));
        }
    }
}
