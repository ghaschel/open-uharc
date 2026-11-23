//! Rooted extraction with no-follow component traversal and fresh-inode writes.
#![warn(clippy::all)]
#![forbid(unsafe_code)]
use super::ffi;
use crate::{metadata::format::MAX_PATH, platform::fs::PlatformError};
use std::{
    collections::HashMap,
    ffi::{CStr, CString, OsStr},
    fs::{self, File, Metadata, OpenOptions, Permissions},
    io::{self, Read, Write},
    os::unix::{
        ffi::OsStrExt,
        fs::{MetadataExt, OpenOptionsExt, PermissionsExt},
    },
    path::Path,
};
type Result<T> = std::result::Result<T, PlatformError>;
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
struct Identity {
    device: u64,
    inode: u64,
}
impl Identity {
    fn of(m: &Metadata) -> Self {
        Self {
            device: m.dev(),
            inode: m.ino(),
        }
    }
}
pub struct ExtractionRoot {
    pub(super) directory: File,
    serial: u64,
    paths: HashMap<Vec<u8>, Identity>,
    identities: HashMap<Identity, usize>,
}
pub(super) struct Parent {
    pub(super) directory: File,
    pub(super) leaf: CString,
}
pub(super) struct Opened {
    pub file: File,
    pub parent: Option<Parent>,
    pub metadata: Metadata,
}
struct Temporary<'a> {
    parent: &'a File,
    name: CString,
    published: bool,
}
impl Drop for Temporary<'_> {
    fn drop(&mut self) {
        if !self.published {
            let _ = ffi::unlink(self.parent, &self.name);
        }
    }
}
impl Temporary<'_> {
    fn publish(mut self, leaf: &CStr, replace: bool) -> Result<()> {
        if replace {
            ffi::rename(self.parent, &self.name, leaf)?;
        } else {
            ffi::link(self.parent, &self.name, self.parent, leaf)?;
            ffi::unlink(self.parent, &self.name)?;
        }
        self.published = true;
        Ok(())
    }
}
fn cstring(bytes: &[u8]) -> Result<CString> {
    CString::new(bytes).map_err(|_| PlatformError::UnsafePath)
}
fn strict_path(path: &OsStr) -> Result<&[u8]> {
    let bytes = path.as_bytes();
    if bytes.is_empty()
        || bytes.len() > MAX_PATH
        || bytes.contains(&0)
        || bytes
            .split(|b| *b == b'/')
            .any(|p| p.is_empty() || p == b"." || p == b"..")
    {
        return Err(PlatformError::UnsafePath);
    }
    Ok(bytes)
}
impl ExtractionRoot {
    pub(super) fn open_existing(&mut self, path: &OsStr) -> Result<Opened> {
        if path == OsStr::new(".") {
            let file = self.directory.try_clone()?;
            let metadata = file.metadata()?;
            return Ok(Opened {
                file,
                parent: None,
                metadata,
            });
        }
        let parent = self.parent(path, None)?;
        let before = Self::inspect(&parent)?;
        self.collision(path.as_bytes(), &before)?;
        let flags = if before.file_type().is_symlink() {
            ffi::INSPECT
        } else {
            ffi::NOFOLLOW | ffi::NONBLOCK | if before.is_dir() { ffi::DIRECTORY } else { 0 }
        };
        let file = ffi::open(&parent.directory, &parent.leaf, flags, 0)?;
        let after = file.metadata()?;
        if Identity::of(&before) != Identity::of(&after) || before.file_type() != after.file_type()
        {
            return Err(PlatformError::SourceChanged);
        }
        Ok(Opened {
            file,
            parent: Some(parent),
            metadata: after,
        })
    }
    pub fn open(path: &Path) -> Result<Self> {
        let bytes = path.as_os_str().as_bytes();
        if bytes.is_empty() || bytes.contains(&0) {
            return Err(PlatformError::UnsafePath);
        }
        let mut end = bytes.len();
        while end > 1 && bytes[end - 1] == b'/' {
            end -= 1;
        }
        let path = Path::new(OsStr::from_bytes(&bytes[..end]));
        let open = || {
            OpenOptions::new()
                .read(true)
                .custom_flags(ffi::DIRECTORY | ffi::NOFOLLOW | ffi::CLOEXEC)
                .open(path)
        };
        let directory = match open() {
            Ok(f) => f,
            Err(e) if e.kind() == io::ErrorKind::NotFound => {
                use std::os::unix::fs::DirBuilderExt;
                let created = match fs::DirBuilder::new().mode(0o700).create(path) {
                    Ok(()) => true,
                    Err(e) if e.kind() == io::ErrorKind::AlreadyExists => false,
                    Err(e) => return Err(e.into()),
                };
                let f = open()?;
                if created {
                    f.set_permissions(Permissions::from_mode(0o700))?;
                }
                f
            }
            Err(e) => return Err(e.into()),
        };
        Ok(Self {
            directory,
            serial: 0,
            paths: HashMap::new(),
            identities: HashMap::new(),
        })
    }
    fn collision(&self, path: &[u8], m: &Metadata) -> Result<()> {
        if !self.paths.contains_key(path) && self.identities.contains_key(&Identity::of(m)) {
            return Err(PlatformError::NameCollision);
        }
        Ok(())
    }
    fn remember(&mut self, path: &[u8], m: &Metadata, alias: bool) -> Result<()> {
        if !alias {
            self.collision(path, m)?;
        }
        let id = Identity::of(m);
        self.paths.try_reserve(1)?;
        self.identities.try_reserve(1)?;
        let mut name = Vec::new();
        name.try_reserve_exact(path.len())?;
        name.extend_from_slice(path);
        if let Some(previous) = self.paths.insert(name, id)
            && let Some(count) = self.identities.get_mut(&previous)
        {
            *count -= 1;
            if *count == 0 {
                self.identities.remove(&previous);
            }
        }
        *self.identities.entry(id).or_default() += 1;
        Ok(())
    }
    pub(super) fn parent(&mut self, path: &OsStr, create: Option<u32>) -> Result<Parent> {
        let bytes = strict_path(path)?;
        let mut directory = self.directory.try_clone()?;
        let mut start = 0;
        for (i, &b) in bytes.iter().enumerate() {
            if b == b'/' {
                let component = cstring(&bytes[start..i])?;
                let next =
                    match ffi::open(&directory, &component, ffi::DIRECTORY | ffi::NOFOLLOW, 0) {
                        Ok(f) => f,
                        Err(e) if e.kind() == io::ErrorKind::NotFound && create.is_some() => {
                            let mode = create.unwrap();
                            let made = match ffi::mkdir(&directory, &component, mode) {
                                Ok(()) => true,
                                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => false,
                                Err(e) => return Err(e.into()),
                            };
                            let file = ffi::open(
                                &directory,
                                &component,
                                ffi::DIRECTORY | ffi::NOFOLLOW,
                                0,
                            )?;
                            if made && mode == 0o700 {
                                file.set_permissions(Permissions::from_mode(mode))?;
                            }
                            file
                        }
                        Err(e) => return Err(e.into()),
                    };
                self.remember(&bytes[..i], &next.metadata()?, false)?;
                directory = next;
                start = i + 1;
            }
        }
        Ok(Parent {
            directory,
            leaf: cstring(&bytes[start..])?,
        })
    }
    fn inspect(parent: &Parent) -> io::Result<Metadata> {
        ffi::open(
            &parent.directory,
            &parent.leaf,
            ffi::INSPECT | ffi::NONBLOCK,
            0,
        )?
        .metadata()
    }
    fn check_destination(&self, path: &OsStr, parent: &Parent) -> Result<()> {
        match Self::inspect(parent) {
            Ok(m) => self.collision(path.as_bytes(), &m),
            Err(e) if e.kind() == io::ErrorKind::NotFound => Ok(()),
            Err(e) => Err(e.into()),
        }
    }
    fn remember_destination(&mut self, path: &OsStr, parent: &Parent, alias: bool) -> Result<()> {
        self.remember(path.as_bytes(), &Self::inspect(parent)?, alias)
    }
    fn temporary(&mut self) -> CString {
        self.serial = self.serial.wrapping_add(1);
        CString::new(format!(".uha-{}-{}", std::process::id(), self.serial)).unwrap()
    }
    pub fn exists(&mut self, path: &OsStr) -> Result<bool> {
        if path == OsStr::new(".") {
            return Ok(true);
        }
        let parent = match self.parent(path, None) {
            Ok(p) => p,
            Err(PlatformError::Io(e)) if e.kind() == io::ErrorKind::NotFound => return Ok(false),
            Err(e) => return Err(e),
        };
        match Self::inspect(&parent) {
            Ok(m) => {
                self.collision(path.as_bytes(), &m)?;
                Ok(true)
            }
            Err(e) if e.kind() == io::ErrorKind::NotFound => Ok(false),
            Err(e) => Err(e.into()),
        }
    }
    pub fn create_directory(&mut self, path: &OsStr, legacy: bool) -> Result<()> {
        if path == OsStr::new(".") {
            return Ok(());
        }
        let mode = if legacy { 0o755 } else { 0o700 };
        let parent = self.parent(path, Some(mode))?;
        self.check_destination(path, &parent)?;
        let made = match ffi::mkdir(&parent.directory, &parent.leaf, mode) {
            Ok(()) => true,
            Err(e) if e.kind() == io::ErrorKind::AlreadyExists => false,
            Err(e) => return Err(e.into()),
        };
        let file = ffi::open(
            &parent.directory,
            &parent.leaf,
            ffi::DIRECTORY | ffi::NOFOLLOW,
            0,
        )?;
        if made && !legacy {
            file.set_permissions(Permissions::from_mode(0o700))?;
        }
        self.remember(path.as_bytes(), &file.metadata()?, false)
    }
    pub fn write(&mut self, path: &OsStr, data: &[u8], replace: bool) -> Result<()> {
        self.write_from(path, &mut &*data, replace)
    }
    /// A failed/interrupted source never replaces the destination, and the
    /// temporary inode is removed on every error and unwind path.
    pub fn write_from(
        &mut self,
        path: &OsStr,
        source: &mut impl Read,
        replace: bool,
    ) -> Result<()> {
        self.write_with_modes(path, source, replace, 0o600, 0o700)
    }
    pub(crate) fn write_legacy(&mut self, path: &OsStr, bytes: &[u8], replace: bool) -> Result<()> {
        self.write_with_modes(path, &mut &*bytes, replace, 0o666, 0o755)
    }
    fn write_with_modes(
        &mut self,
        path: &OsStr,
        source: &mut impl Read,
        replace: bool,
        file_mode: u32,
        directory_mode: u32,
    ) -> Result<()> {
        let parent = self.parent(path, Some(directory_mode))?;
        self.check_destination(path, &parent)?;
        for _ in 0..128 {
            let name = self.temporary();
            let mut file = match ffi::open(
                &parent.directory,
                &name,
                1 | ffi::CREATE | ffi::EXCLUSIVE | ffi::NOFOLLOW,
                file_mode,
            ) {
                Ok(f) => f,
                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e.into()),
            };
            let temporary = Temporary {
                parent: &parent.directory,
                name,
                published: false,
            };
            io::copy(source, &mut file)?;
            file.flush()?;
            ffi::finish(file)?;
            temporary.publish(&parent.leaf, replace)?;
            return self.remember_destination(path, &parent, false);
        }
        Err(io::Error::from(io::ErrorKind::AlreadyExists).into())
    }
    pub fn symlink(
        &mut self,
        path: &OsStr,
        target: &OsStr,
        _directory: bool,
        replace: bool,
    ) -> Result<()> {
        if target.is_empty() || target.as_bytes().len() > MAX_PATH {
            return Err(PlatformError::UnsafePath);
        }
        let target = cstring(target.as_bytes())?;
        let parent = self.parent(path, Some(0o700))?;
        self.check_destination(path, &parent)?;
        for _ in 0..128 {
            let name = self.temporary();
            match ffi::symlink(&target, &parent.directory, &name) {
                Ok(()) => (),
                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e.into()),
            }
            Temporary {
                parent: &parent.directory,
                name,
                published: false,
            }
            .publish(&parent.leaf, replace)?;
            return self.remember_destination(path, &parent, false);
        }
        Err(io::Error::from(io::ErrorKind::AlreadyExists).into())
    }
    pub fn hardlink(&mut self, path: &OsStr, target: &OsStr, replace: bool) -> Result<()> {
        let source = self.parent(target, None)?;
        let before = Self::inspect(&source)?;
        if !before.is_file() {
            return Err(PlatformError::UnsupportedObject);
        }
        let parent = self.parent(path, Some(0o700))?;
        self.check_destination(path, &parent)?;
        for _ in 0..128 {
            let name = self.temporary();
            match ffi::link(&source.directory, &source.leaf, &parent.directory, &name) {
                Ok(()) => (),
                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e.into()),
            }
            let temporary = Temporary {
                parent: &parent.directory,
                name,
                published: false,
            };
            let after = ffi::open(
                &parent.directory,
                &temporary.name,
                ffi::INSPECT | ffi::NONBLOCK,
                0,
            )?
            .metadata()?;
            if !after.is_file() || Identity::of(&after) != Identity::of(&before) {
                return Err(PlatformError::SourceChanged);
            }
            temporary.publish(&parent.leaf, replace)?;
            return self.remember_destination(path, &parent, true);
        }
        Err(io::Error::from(io::ErrorKind::AlreadyExists).into())
    }
}
