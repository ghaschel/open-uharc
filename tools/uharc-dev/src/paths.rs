//! Paths in manifests must stay under the selected root, including through links.
use crate::Result;
use std::{
    fs,
    path::{Path, PathBuf},
    sync::atomic::{AtomicU64, Ordering},
};
pub fn relative(name: &str) -> Result<()> {
    if name.is_empty()
        || name
            .split('/')
            .any(|c| c.is_empty() || c == "." || c == "..")
        || name.contains(['\\', ':', '\0', '\r', '\n'])
    {
        return Err(format!("unsafe relative path: {name:?}").into());
    }
    Ok(())
}
pub fn checked(root: &Path, name: &str) -> Result<PathBuf> {
    relative(name)?;
    let root = root.canonicalize()?;
    let path = root.join(name);
    let mut parent = path.as_path();
    while !parent.exists() {
        parent = parent.parent().ok_or("missing path root")?;
    }
    if !parent.canonicalize()?.starts_with(&root) {
        return Err(format!("path escapes root: {name}").into());
    }
    Ok(path)
}
pub fn member(name: &str) -> Result<()> {
    relative(name)?;
    if name.contains(['*', '?', '[', ']'])
        || name.split('/').any(|p| p.starts_with(['-', '@', '!']))
    {
        return Err(format!("nonliteral member: {name:?}").into());
    }
    Ok(())
}
static NEXT: AtomicU64 = AtomicU64::new(0);
pub struct Scratch(PathBuf);
impl Scratch {
    pub fn new(prefix: &str) -> Result<Self> {
        for _ in 0..100 {
            let path = std::env::temp_dir().join(format!(
                "{prefix}-{}-{}",
                std::process::id(),
                NEXT.fetch_add(1, Ordering::Relaxed)
            ));
            match fs::create_dir(&path) {
                Ok(()) => return Ok(Self(path)),
                Err(e) if e.kind() == std::io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e.into()),
            }
        }
        Err("cannot create unique scratch directory".into())
    }
    pub fn path(&self) -> &Path {
        &self.0
    }
}
impl Drop for Scratch {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}
