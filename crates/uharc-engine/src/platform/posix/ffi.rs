//! Descriptor-relative OS bindings. Portable wire/codec modules never use these.
#![warn(clippy::all)]
use std::{
    ffi::{CStr, c_char, c_int},
    fs::File,
    io,
    os::fd::{AsRawFd, FromRawFd, IntoRawFd},
};
#[cfg(target_os = "macos")]
pub(super) const DIRECTORY: c_int = 0x100000;
#[cfg(target_os = "macos")]
pub(super) const NOFOLLOW: c_int = 0x100;
#[cfg(target_os = "macos")]
pub(super) const CLOEXEC: c_int = 0x1000000;
#[cfg(target_os = "macos")]
pub(super) const CREATE: c_int = 0x200;
#[cfg(target_os = "macos")]
pub(super) const EXCLUSIVE: c_int = 0x800;
#[cfg(target_os = "macos")]
pub(super) const NONBLOCK: c_int = 4;
#[cfg(target_os = "macos")]
pub(super) const INSPECT: c_int = 0x200000; // O_SYMLINK opens the link itself.
#[cfg(target_os = "linux")]
pub(super) use libc::{
    O_CLOEXEC as CLOEXEC, O_CREAT as CREATE, O_DIRECTORY as DIRECTORY, O_EXCL as EXCLUSIVE,
    O_NOFOLLOW as NOFOLLOW, O_NONBLOCK as NONBLOCK,
};
#[cfg(target_os = "linux")]
pub(super) const INSPECT: c_int = libc::O_PATH | libc::O_NOFOLLOW;
#[cfg(target_os = "macos")]
type Mode = u16;
#[cfg(target_os = "linux")]
type Mode = u32;
unsafe extern "C" {
    fn openat(fd: c_int, path: *const c_char, flags: c_int, ...) -> c_int;
    fn mkdirat(fd: c_int, path: *const c_char, mode: Mode) -> c_int;
    fn unlinkat(fd: c_int, path: *const c_char, flags: c_int) -> c_int;
    fn renameat(from: c_int, name: *const c_char, to: c_int, new: *const c_char) -> c_int;
    fn linkat(
        from: c_int,
        name: *const c_char,
        to: c_int,
        new: *const c_char,
        flags: c_int,
    ) -> c_int;
    fn symlinkat(target: *const c_char, fd: c_int, name: *const c_char) -> c_int;
    fn readlinkat(fd: c_int, name: *const c_char, out: *mut c_char, size: usize) -> isize;
    fn close(fd: c_int) -> c_int;
    fn fchown(fd: c_int, user: u32, group: u32) -> c_int;
    #[cfg(target_os = "linux")]
    fn fchownat(fd: c_int, name: *const c_char, user: u32, group: u32, flags: c_int) -> c_int;
}
fn status(value: c_int) -> io::Result<()> {
    if value == 0 {
        Ok(())
    } else {
        Err(io::Error::last_os_error())
    }
}
pub(super) fn open(parent: &File, name: &CStr, flags: c_int, mode: u32) -> io::Result<File> {
    // SAFETY: CStr is terminated; the descriptor remains borrowed for the call.
    let fd = unsafe { openat(parent.as_raw_fd(), name.as_ptr(), flags | CLOEXEC, mode) };
    if fd < 0 {
        Err(io::Error::last_os_error())
    } else {
        Ok(unsafe { File::from_raw_fd(fd) })
    }
}
pub(super) fn mkdir(parent: &File, name: &CStr, mode: u32) -> io::Result<()> {
    unsafe { status(mkdirat(parent.as_raw_fd(), name.as_ptr(), mode as Mode)) }
}
pub(super) fn unlink(parent: &File, name: &CStr) -> io::Result<()> {
    unsafe { status(unlinkat(parent.as_raw_fd(), name.as_ptr(), 0)) }
}
pub(super) fn rename(parent: &File, name: &CStr, new: &CStr) -> io::Result<()> {
    unsafe {
        status(renameat(
            parent.as_raw_fd(),
            name.as_ptr(),
            parent.as_raw_fd(),
            new.as_ptr(),
        ))
    }
}
pub(super) fn link(source: &File, name: &CStr, parent: &File, new: &CStr) -> io::Result<()> {
    unsafe {
        status(linkat(
            source.as_raw_fd(),
            name.as_ptr(),
            parent.as_raw_fd(),
            new.as_ptr(),
            0,
        ))
    }
}
pub(super) fn symlink(target: &CStr, parent: &File, name: &CStr) -> io::Result<()> {
    unsafe {
        status(symlinkat(
            target.as_ptr(),
            parent.as_raw_fd(),
            name.as_ptr(),
        ))
    }
}
pub(super) fn readlink(parent: &File, name: &CStr, buffer: &mut [u8]) -> io::Result<usize> {
    let n = unsafe {
        readlinkat(
            parent.as_raw_fd(),
            name.as_ptr(),
            buffer.as_mut_ptr().cast(),
            buffer.len(),
        )
    };
    if n < 0 {
        Err(io::Error::last_os_error())
    } else {
        Ok(n as usize)
    }
}
pub(super) fn finish(file: File) -> io::Result<()> {
    // Transfer the descriptor once. Never retry close after EINTR: descriptor
    // reuse could make a retry close another thread's newly opened file.
    unsafe { status(close(file.into_raw_fd())) }
}
pub(super) fn owner(file: &File, user: u32, group: u32) -> io::Result<()> {
    unsafe { status(fchown(file.as_raw_fd(), user, group)) }
}
#[cfg(target_os = "linux")]
pub(super) fn link_owner(parent: &File, name: &CStr, user: u32, group: u32) -> io::Result<()> {
    unsafe {
        status(fchownat(
            parent.as_raw_fd(),
            name.as_ptr(),
            user,
            group,
            libc::AT_SYMLINK_NOFOLLOW,
        ))
    }
}
#[cfg(target_os = "linux")]
pub(super) fn link_times(
    parent: &File,
    name: &CStr,
    access: Option<crate::metadata::format::Timestamp>,
    modified: Option<crate::metadata::format::Timestamp>,
) -> io::Result<()> {
    let value = |t: Option<crate::metadata::format::Timestamp>| match t {
        Some(t) => libc::timespec {
            tv_sec: t.seconds,
            tv_nsec: i64::from(t.nanoseconds),
        },
        None => libc::timespec {
            tv_sec: 0,
            tv_nsec: libc::UTIME_OMIT,
        },
    };
    let times = [value(access), value(modified)];
    unsafe {
        status(libc::utimensat(
            parent.as_raw_fd(),
            name.as_ptr(),
            times.as_ptr(),
            libc::AT_SYMLINK_NOFOLLOW,
        ))
    }
}
#[cfg(target_os = "linux")]
pub(super) fn get_flags(file: &File) -> io::Result<u32> {
    let mut value = 0i32;
    unsafe {
        status(libc::ioctl(
            file.as_raw_fd(),
            libc::FS_IOC_GETFLAGS,
            &mut value,
        ))?;
    }
    Ok(value as u32)
}
#[cfg(target_os = "linux")]
pub(super) fn set_flags(file: &File, value: u32) -> io::Result<()> {
    let value = value as i32;
    unsafe { status(libc::ioctl(file.as_raw_fd(), libc::FS_IOC_SETFLAGS, &value)) }
}
unsafe extern "C" {
    #[cfg(target_os = "macos")]
    fn __error() -> *mut c_int;
    #[cfg(target_os = "linux")]
    fn __errno_location() -> *mut c_int;
}
pub(crate) fn set_errno(value: c_int) {
    unsafe {
        #[cfg(target_os = "macos")]
        {
            *__error() = value;
        }
        #[cfg(target_os = "linux")]
        {
            *__errno_location() = value;
        }
    }
}
