//! Bounded extended-attribute access through an open object or anchored link.
#![warn(clippy::all)]
use crate::metadata::format::MAX_BYTES;
use std::{
    ffi::{CStr, c_char, c_int, c_void},
    fs::File,
    io,
    os::fd::AsRawFd,
};
pub(super) struct Target<'a> {
    pub file: &'a File,
    #[cfg(target_os = "linux")]
    pub link: Option<&'a CStr>,
}
#[cfg(target_os = "macos")]
unsafe extern "C" {
    fn flistxattr(fd: c_int, names: *mut c_char, size: usize, options: c_int) -> isize;
    fn fgetxattr(
        fd: c_int,
        name: *const c_char,
        data: *mut c_void,
        size: usize,
        position: u32,
        options: c_int,
    ) -> isize;
    fn fsetxattr(
        fd: c_int,
        name: *const c_char,
        data: *const c_void,
        size: usize,
        position: u32,
        options: c_int,
    ) -> c_int;
}
#[cfg(target_os = "linux")]
unsafe extern "C" {
    fn flistxattr(fd: c_int, names: *mut c_char, size: usize) -> isize;
    fn llistxattr(path: *const c_char, names: *mut c_char, size: usize) -> isize;
    fn fgetxattr(fd: c_int, name: *const c_char, data: *mut c_void, size: usize) -> isize;
    fn lgetxattr(path: *const c_char, name: *const c_char, data: *mut c_void, size: usize)
    -> isize;
    fn fsetxattr(
        fd: c_int,
        name: *const c_char,
        data: *const c_void,
        size: usize,
        flags: c_int,
    ) -> c_int;
    fn lsetxattr(
        path: *const c_char,
        name: *const c_char,
        data: *const c_void,
        size: usize,
        flags: c_int,
    ) -> c_int;
    fn fremovexattr(fd: c_int, name: *const c_char) -> c_int;
}
fn count(n: isize) -> io::Result<usize> {
    if n < 0 {
        Err(io::Error::last_os_error())
    } else {
        Ok(n as usize)
    }
}
fn bounded_read(mut read: impl FnMut(*mut u8, usize) -> io::Result<usize>) -> io::Result<Vec<u8>> {
    for _ in 0..4 {
        let n = read(std::ptr::null_mut(), 0)?;
        if n > MAX_BYTES {
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                "attribute exceeds metadata limit",
            ));
        }
        let mut bytes = Vec::new();
        bytes
            .try_reserve_exact(n)
            .map_err(|_| io::ErrorKind::OutOfMemory)?;
        bytes.resize(n, 0);
        match read(bytes.as_mut_ptr(), n) {
            Ok(got) if got <= n => {
                bytes.truncate(got);
                return Ok(bytes);
            }
            Ok(_) => continue,
            Err(e) if e.raw_os_error() == Some(34) => continue,
            Err(e) => return Err(e),
        }
    }
    Err(io::Error::new(
        io::ErrorKind::WouldBlock,
        "attribute changed during capture",
    ))
}
impl Target<'_> {
    pub fn names(&self) -> io::Result<Vec<Vec<u8>>> {
        let bytes = bounded_read(|out, size| unsafe {
            #[cfg(target_os = "macos")]
            let n = flistxattr(self.file.as_raw_fd(), out.cast(), size, 0);
            #[cfg(target_os = "linux")]
            let n = match self.link {
                Some(path) => llistxattr(path.as_ptr(), out.cast(), size),
                None => flistxattr(self.file.as_raw_fd(), out.cast(), size),
            };
            count(n)
        })?;
        if bytes.is_empty() {
            return Ok(Vec::new());
        }
        if bytes.last() != Some(&0) {
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                "unterminated attribute name",
            ));
        }
        let mut names = Vec::new();
        for name in bytes[..bytes.len() - 1].split(|b| *b == 0) {
            if name.is_empty() {
                return Err(io::ErrorKind::InvalidData.into());
            }
            names
                .try_reserve(1)
                .map_err(|_| io::ErrorKind::OutOfMemory)?;
            names.push(name.to_vec());
        }
        Ok(names)
    }
    pub fn read(&self, name: &CStr) -> io::Result<Vec<u8>> {
        bounded_read(|out, size| unsafe {
            #[cfg(target_os = "macos")]
            let n = fgetxattr(self.file.as_raw_fd(), name.as_ptr(), out.cast(), size, 0, 0);
            #[cfg(target_os = "linux")]
            let n = match self.link {
                Some(path) => lgetxattr(path.as_ptr(), name.as_ptr(), out.cast(), size),
                None => fgetxattr(self.file.as_raw_fd(), name.as_ptr(), out.cast(), size),
            };
            count(n)
        })
    }
    pub fn write(&self, name: &CStr, data: &[u8]) -> io::Result<()> {
        let status = unsafe {
            #[cfg(target_os = "macos")]
            let rc = fsetxattr(
                self.file.as_raw_fd(),
                name.as_ptr(),
                data.as_ptr().cast(),
                data.len(),
                0,
                0,
            );
            #[cfg(target_os = "linux")]
            let rc = match self.link {
                Some(path) => lsetxattr(
                    path.as_ptr(),
                    name.as_ptr(),
                    data.as_ptr().cast(),
                    data.len(),
                    0,
                ),
                None => fsetxattr(
                    self.file.as_raw_fd(),
                    name.as_ptr(),
                    data.as_ptr().cast(),
                    data.len(),
                    0,
                ),
            };
            rc
        };
        if status == 0 {
            Ok(())
        } else {
            Err(io::Error::last_os_error())
        }
    }
    #[cfg(target_os = "linux")]
    pub fn remove(&self, name: &CStr) -> io::Result<()> {
        if self.link.is_some() {
            return Err(io::ErrorKind::Unsupported.into());
        }
        if unsafe { fremovexattr(self.file.as_raw_fd(), name.as_ptr()) } == 0 {
            Ok(())
        } else {
            Err(io::Error::last_os_error())
        }
    }
}
