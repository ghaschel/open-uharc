//! Darwin ACL resources and birth-time/flags bindings with owned lifetimes.
#![warn(clippy::all)]
use crate::metadata::format::{MAX_BYTES, Timestamp};
use std::{
    ffi::{CString, c_char, c_int, c_void},
    fs::File,
    io,
    os::fd::AsRawFd,
    ptr::NonNull,
};
#[repr(C)]
struct _acl {
    _opaque: [u8; 0],
}
#[repr(transparent)]
struct AclType(u32);
impl AclType {
    const ACL_TYPE_EXTENDED: Self = Self(256);
}
unsafe extern "C" {
    fn acl_free(object: *mut c_void) -> c_int;
    fn acl_init(count: c_int) -> *mut _acl;
    fn acl_valid(acl: *mut _acl) -> c_int;
    fn acl_get_fd_np(fd: c_int, kind: AclType) -> *mut _acl;
    fn acl_set_fd_np(fd: c_int, acl: *mut _acl, kind: AclType) -> c_int;
    fn acl_from_text(text: *const c_char) -> *mut _acl;
    fn acl_to_text(acl: *mut _acl, length: *mut isize) -> *mut c_char;
    fn acl_size(acl: *mut _acl) -> isize;
    fn acl_copy_ext(out: *mut c_void, acl: *mut _acl, size: isize) -> isize;
    fn fchflags(fd: c_int, flags: u32) -> c_int;
    fn fsetattrlist(
        fd: c_int,
        attrs: *mut c_void,
        buffer: *mut c_void,
        length: usize,
        options: u32,
    ) -> c_int;
}
struct Acl(NonNull<_acl>);
impl Drop for Acl {
    fn drop(&mut self) {
        unsafe {
            acl_free(self.0.as_ptr().cast());
        }
    }
}
struct AclText(NonNull<c_char>);
impl Drop for AclText {
    fn drop(&mut self) {
        unsafe {
            acl_free(self.0.as_ptr().cast());
        }
    }
}
impl Acl {
    fn read(file: &File) -> io::Result<Self> {
        let mut acl = unsafe { acl_get_fd_np(file.as_raw_fd(), AclType::ACL_TYPE_EXTENDED) };
        if acl.is_null() && io::Error::last_os_error().kind() == io::ErrorKind::NotFound {
            acl = unsafe { acl_init(0) };
        }
        NonNull::new(acl)
            .map(Self)
            .ok_or_else(io::Error::last_os_error)
    }
    fn parse(bytes: &[u8]) -> io::Result<Self> {
        if bytes.len() > MAX_BYTES {
            return Err(io::ErrorKind::InvalidData.into());
        }
        let text = CString::new(bytes).map_err(|_| io::ErrorKind::InvalidData)?;
        NonNull::new(unsafe { acl_from_text(text.as_ptr()) })
            .map(Self)
            .ok_or_else(io::Error::last_os_error)
    }
    fn external(&self) -> io::Result<Vec<u8>> {
        let size = unsafe { acl_size(self.0.as_ptr()) };
        if size < 0 {
            return Err(io::Error::last_os_error());
        }
        if size as usize > MAX_BYTES {
            return Err(io::ErrorKind::InvalidData.into());
        }
        let mut bytes = Vec::new();
        bytes
            .try_reserve_exact(size as usize)
            .map_err(|_| io::ErrorKind::OutOfMemory)?;
        bytes.resize(size as usize, 0);
        if unsafe { acl_copy_ext(bytes.as_mut_ptr().cast(), self.0.as_ptr(), size) } != size {
            return Err(io::Error::last_os_error());
        }
        Ok(bytes)
    }
}
pub(super) fn acl_text(file: &File) -> io::Result<Vec<u8>> {
    let acl = Acl::read(file)?;
    let mut length = 0;
    let text = AclText(
        NonNull::new(unsafe { acl_to_text(acl.0.as_ptr(), &mut length) })
            .ok_or_else(io::Error::last_os_error)?,
    );
    if length < 0 || length as usize > MAX_BYTES {
        return Err(io::ErrorKind::InvalidData.into());
    }
    let mut bytes = Vec::new();
    bytes
        .try_reserve_exact(length as usize)
        .map_err(|_| io::ErrorKind::OutOfMemory)?;
    // SAFETY: acl_to_text returns this initialized byte count, held until copied.
    bytes.extend_from_slice(unsafe {
        std::slice::from_raw_parts(text.0.as_ptr().cast(), length as usize)
    });
    Ok(bytes)
}
pub(super) fn apply_acl(file: &File, text: &[u8]) -> io::Result<()> {
    let acl = Acl::parse(text)?;
    if unsafe { acl_valid(acl.0.as_ptr()) } != 0
        || unsafe { acl_set_fd_np(file.as_raw_fd(), acl.0.as_ptr(), AclType::ACL_TYPE_EXTENDED) }
            != 0
    {
        return Err(io::Error::last_os_error());
    }
    Ok(())
}
pub(super) fn equal_acl(file: &File, text: &[u8]) -> io::Result<bool> {
    Ok(Acl::parse(text)?.external()? == Acl::read(file)?.external()?)
}
pub(super) fn flags(file: &File, value: u32) -> io::Result<()> {
    if unsafe { fchflags(file.as_raw_fd(), value) } == 0 {
        Ok(())
    } else {
        Err(io::Error::last_os_error())
    }
}
pub(super) fn birthtime(file: &File, time: Timestamp) -> io::Result<()> {
    #[repr(C)]
    struct AttrList {
        count: u16,
        reserved: u16,
        common: u32,
        volume: u32,
        directory: u32,
        file: u32,
        fork: u32,
    }
    #[repr(C)]
    struct Time {
        seconds: i64,
        nanoseconds: i64,
    }
    if time.nanoseconds >= 1_000_000_000 {
        return Err(io::ErrorKind::InvalidInput.into());
    }
    let mut attrs = AttrList {
        count: 5,
        reserved: 0,
        common: 0x200,
        volume: 0,
        directory: 0,
        file: 0,
        fork: 0,
    };
    let mut time = Time {
        seconds: time.seconds,
        nanoseconds: i64::from(time.nanoseconds),
    };
    if unsafe {
        fsetattrlist(
            file.as_raw_fd(),
            (&mut attrs as *mut AttrList).cast(),
            (&mut time as *mut Time).cast(),
            std::mem::size_of::<Time>(),
            0,
        )
    } == 0
    {
        Ok(())
    } else {
        Err(io::Error::last_os_error())
    }
}
