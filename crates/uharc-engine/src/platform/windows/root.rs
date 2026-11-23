//! Root and parent handles deny replacement while an operation is in progress.
#![warn(clippy::all)]
#![forbid(unsafe_code)]
use super::native;
use crate::{
    metadata::format::{MAX_RECORDS, RecordKind},
    platform::{fs::PlatformError, windows_rules},
};
use std::{
    cmp::Ordering,
    ffi::{OsStr, OsString},
    fs::{self, File},
    io::{self, Read, Write},
    path::{Component, Path, PathBuf},
};
type Result<T> = std::result::Result<T, PlatformError>;
pub struct ExtractionRoot {
    path: PathBuf,
    _anchors: Vec<File>,
    names: Vec<OsString>,
    sequence: u64,
}
pub(super) struct Resolved {
    pub path: PathBuf,
    _guards: Vec<File>,
}
struct Temporary {
    path: PathBuf,
    file: Option<File>,
    published: bool,
}
impl Drop for Temporary {
    fn drop(&mut self) {
        if !self.published {
            if let Some(file) = &self.file {
                native::discard(file);
            } else {
                let _ = fs::remove_file(&self.path).or_else(|_| fs::remove_dir(&self.path));
            }
        }
    }
}
impl Temporary {
    fn publish(mut self, destination: &Path, replace: bool) -> Result<()> {
        native::rename(self.file.as_ref().unwrap(), destination, replace)?;
        self.published = true;
        native::finish(self.file.take().unwrap())?;
        Ok(())
    }
}
fn guard(path: &Path, create: bool) -> Result<File> {
    let file = match native::open(path, native::READ_ATTRIBUTES, 1) {
        Ok(file) => file,
        Err(e) if create && e.kind() == io::ErrorKind::NotFound => {
            match fs::create_dir(path) {
                Ok(()) => (),
                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => (),
                Err(e) => return Err(e.into()),
            };
            native::open(path, native::READ_ATTRIBUTES, 1)?
        }
        Err(e) => return Err(e.into()),
    };
    if native::kind(&file)? != RecordKind::Directory {
        return Err(PlatformError::UnsafePath);
    }
    Ok(file)
}
impl ExtractionRoot {
    pub fn open(path: &Path) -> Result<Self> {
        let path = native::full_path(path)?;
        let mut anchors = Vec::new();
        let mut prefix = PathBuf::new();
        for component in path.components() {
            prefix.push(component.as_os_str());
            if matches!(component, Component::Normal(_)) {
                anchors.try_reserve(1)?;
                anchors.push(guard(&prefix, true)?);
            }
        }
        if anchors.is_empty() {
            anchors.push(guard(&path, false)?);
        }
        Ok(Self {
            path,
            _anchors: anchors,
            names: Vec::new(),
            sequence: 0,
        })
    }
    fn remember(&mut self, name: &OsStr) -> Result<()> {
        let mut low = 0;
        let mut high = self.names.len();
        while low < high {
            let middle = low + (high - low) / 2;
            match native::compare(name, &self.names[middle])? {
                Ordering::Equal => {
                    return if name == self.names[middle] {
                        Ok(())
                    } else {
                        Err(PlatformError::NameCollision)
                    };
                }
                Ordering::Less => high = middle,
                Ordering::Greater => low = middle + 1,
            }
        }
        if self.names.len() >= MAX_RECORDS * 64 {
            return Err(PlatformError::LimitExceeded);
        }
        self.names.try_reserve(1)?;
        self.names.insert(low, name.to_owned());
        Ok(())
    }
    pub(super) fn resolve(&mut self, relative: &OsStr, create: bool) -> Result<Resolved> {
        if relative == OsStr::new(".") {
            return Ok(Resolved {
                path: self.path.clone(),
                _guards: Vec::new(),
            });
        }
        let text = relative.to_str().ok_or(PlatformError::UnsafePath)?;
        if !windows_rules::relative(text) {
            return Err(PlatformError::UnsafePath);
        }
        let mut prefix = String::new();
        let mut path = self.path.clone();
        let mut guards = Vec::new();
        let mut parts = text.split('/').peekable();
        while let Some(part) = parts.next() {
            if !prefix.is_empty() {
                prefix.push('/');
            }
            prefix.push_str(part);
            self.remember(OsStr::new(&prefix))?;
            path.push(part);
            if parts.peek().is_some() {
                guards.try_reserve(1)?;
                guards.push(guard(&path, create)?);
                if !native::exact_leaf(&path)? {
                    return Err(PlatformError::NameCollision);
                }
            }
        }
        native::wide(path.as_os_str())?;
        Ok(Resolved {
            path,
            _guards: guards,
        })
    }
    fn check_leaf(path: &Path) -> Result<bool> {
        match native::open(path, native::READ_ATTRIBUTES, native::ALL_SHARE) {
            Ok(_file) => {
                if !native::exact_leaf(path)? {
                    return Err(PlatformError::NameCollision);
                }
                Ok(true)
            }
            Err(e) if e.kind() == io::ErrorKind::NotFound => Ok(false),
            Err(e) => Err(e.into()),
        }
    }
    pub fn exists(&mut self, path: &OsStr) -> Result<bool> {
        if path == OsStr::new(".") {
            return Ok(true);
        }
        let resolved = match self.resolve(path, false) {
            Ok(r) => r,
            Err(PlatformError::Io(e)) if e.kind() == io::ErrorKind::NotFound => return Ok(false),
            Err(e) => return Err(e),
        };
        Self::check_leaf(&resolved.path)
    }
    pub fn create_directory(&mut self, path: &OsStr, _legacy: bool) -> Result<()> {
        if path == OsStr::new(".") {
            return Ok(());
        }
        let resolved = self.resolve(path, true)?;
        Self::check_leaf(&resolved.path)?;
        guard(&resolved.path, true)?;
        Ok(())
    }
    fn temporary(&mut self, path: &Path) -> PathBuf {
        self.sequence = self.sequence.wrapping_add(1);
        path.with_file_name(format!(".uha-tmp-{}-{}", std::process::id(), self.sequence))
    }
    pub fn write(&mut self, path: &OsStr, bytes: &[u8], replace: bool) -> Result<()> {
        self.write_from(path, &mut &*bytes, replace)
    }
    pub fn write_from(
        &mut self,
        path: &OsStr,
        reader: &mut impl Read,
        replace: bool,
    ) -> Result<()> {
        let resolved = self.resolve(path, true)?;
        Self::check_leaf(&resolved.path)?;
        for _ in 0..128 {
            let path = self.temporary(&resolved.path);
            let file = match native::create(&path) {
                Ok(file) => file,
                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e.into()),
            };
            let mut temporary = Temporary {
                path,
                file: Some(file),
                published: false,
            };
            let file = temporary.file.as_mut().unwrap();
            io::copy(reader, file)?;
            file.flush()?;
            file.sync_all()?;
            return temporary.publish(&resolved.path, replace);
        }
        Err(io::ErrorKind::AlreadyExists.into()).map_err(PlatformError::Io)
    }
    pub fn symlink(
        &mut self,
        path: &OsStr,
        target: &OsStr,
        directory: bool,
        replace: bool,
    ) -> Result<()> {
        let relative = path.to_str().ok_or(PlatformError::UnsafePath)?;
        let text = target.to_str().ok_or(PlatformError::UnsafePath)?;
        if !windows_rules::relative(relative) || !windows_rules::link_target(relative, text) {
            return Err(PlatformError::UnsafePath);
        }
        let target = text.replace('/', "\\");
        let resolved = self.resolve(path, true)?;
        Self::check_leaf(&resolved.path)?;
        for _ in 0..128 {
            let path = self.temporary(&resolved.path);
            match native::symlink(&path, OsStr::new(&target), directory) {
                Ok(()) => (),
                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e.into()),
            };
            let mut temporary = Temporary {
                path,
                file: None,
                published: false,
            };
            temporary.file = Some(native::open(
                &temporary.path,
                native::DELETE | native::READ_ATTRIBUTES,
                1,
            )?);
            let file = temporary.file.as_ref().unwrap();
            if native::kind(file)? != RecordKind::Symlink
                || native::link_target(file)? != target.as_bytes()
            {
                return Err(PlatformError::SourceChanged);
            }
            return temporary.publish(&resolved.path, replace);
        }
        Err(io::ErrorKind::AlreadyExists.into()).map_err(PlatformError::Io)
    }
    pub fn hardlink(&mut self, path: &OsStr, target: &OsStr, replace: bool) -> Result<()> {
        let resolved = self.resolve(path, true)?;
        let source = self.resolve(target, false)?;
        if native::compare(resolved.path.as_os_str(), source.path.as_os_str())? == Ordering::Equal {
            return Err(PlatformError::NameCollision);
        }
        Self::check_leaf(&resolved.path)?;
        let handle = native::open(&source.path, native::READ_ATTRIBUTES, 1)?;
        if native::kind(&handle)? != RecordKind::File {
            return Err(PlatformError::UnsupportedObject);
        }
        let id = native::identity(&handle)?;
        for _ in 0..128 {
            let path = self.temporary(&resolved.path);
            match fs::hard_link(&source.path, &path) {
                Ok(()) => (),
                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e.into()),
            };
            let mut temporary = Temporary {
                path,
                file: None,
                published: false,
            };
            drop(handle);
            temporary.file = Some(native::open(
                &temporary.path,
                native::DELETE | native::READ_ATTRIBUTES,
                5,
            )?);
            let file = temporary.file.as_ref().unwrap();
            let actual = native::identity(file)?;
            if native::kind(file)? != RecordKind::File
                || (actual.device, actual.inode, actual.inode_high)
                    != (id.device, id.inode, id.inode_high)
            {
                return Err(PlatformError::SourceChanged);
            }
            return temporary.publish(&resolved.path, replace);
        }
        Err(io::ErrorKind::AlreadyExists.into()).map_err(PlatformError::Io)
    }
}
pub fn enumerate(path: &Path) -> io::Result<Vec<OsString>> {
    let path = native::full_path(path)?;
    let guard = native::open(&path, native::READ_ATTRIBUTES, 1)?;
    if native::kind(&guard)? != RecordKind::Directory {
        return Err(io::ErrorKind::InvalidInput.into());
    }
    fs::read_dir(&path)?
        .map(|entry| entry.map(|entry| entry.file_name()))
        .collect()
}
