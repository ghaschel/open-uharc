//! Directory enumeration pinned to a no-follow descriptor, preserving OS order.
#![warn(clippy::all)]
use super::ffi;
use std::{
    ffi::{CStr, OsString, c_int},
    fs::OpenOptions,
    io,
    os::{
        fd::{FromRawFd, IntoRawFd},
        unix::{ffi::OsStringExt, fs::OpenOptionsExt},
    },
    path::Path,
    ptr::NonNull,
};
#[repr(C)]
struct Directory {
    _opaque: [u8; 0],
}
#[cfg(target_os = "macos")]
#[repr(C)]
struct Entry {
    inode: u64,
    seek: u64,
    length: u16,
    name_length: u16,
    kind: u8,
    name: [std::ffi::c_char; 1024],
}
#[cfg(target_os = "linux")]
type Entry = libc::dirent;
unsafe extern "C" {
    fn fdopendir(fd: c_int) -> *mut Directory;
    fn closedir(dir: *mut Directory) -> c_int;
    #[cfg_attr(
        all(target_os = "macos", target_arch = "x86_64"),
        link_name = "readdir$INODE64"
    )]
    fn readdir(dir: *mut Directory) -> *mut Entry;
}
struct Handle(NonNull<Directory>);
impl Drop for Handle {
    fn drop(&mut self) {
        unsafe {
            closedir(self.0.as_ptr());
        }
    }
}
pub fn enumerate(path: &Path) -> io::Result<Vec<OsString>> {
    let file = OpenOptions::new()
        .read(true)
        .custom_flags(ffi::NOFOLLOW | ffi::DIRECTORY | ffi::CLOEXEC)
        .open(path)?;
    let fd = file.into_raw_fd();
    let Some(dir) = NonNull::new(unsafe { fdopendir(fd) }) else {
        let e = io::Error::last_os_error();
        drop(unsafe { std::fs::File::from_raw_fd(fd) });
        return Err(e);
    };
    let handle = Handle(dir);
    let mut names = Vec::new();
    loop {
        ffi::set_errno(0);
        let entry = unsafe { readdir(handle.0.as_ptr()) };
        if entry.is_null() {
            let e = io::Error::last_os_error();
            return if e.raw_os_error() == Some(0) {
                Ok(names)
            } else {
                Err(e)
            };
        }
        // readdir owns this initialized, terminated name until the next call.
        #[cfg(target_os = "macos")]
        let name = unsafe { CStr::from_ptr((*entry).name.as_ptr()) }.to_bytes();
        #[cfg(target_os = "linux")]
        let name = unsafe { CStr::from_ptr((*entry).d_name.as_ptr()) }.to_bytes();
        if name != b"." && name != b".." {
            names
                .try_reserve(1)
                .map_err(|_| io::ErrorKind::OutOfMemory)?;
            names.push(OsString::from_vec(name.to_vec()));
        }
    }
}
