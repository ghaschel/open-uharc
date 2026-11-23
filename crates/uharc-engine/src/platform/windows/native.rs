//! Narrow Win32 bindings. Handles and OS allocations have owned Rust lifetimes.
#![warn(clippy::all)]
use crate::metadata::format::{FileIdentity, MAX_BYTES, RecordKind};
use std::os::windows::io::{AsRawHandle, IntoRawHandle};
use std::{
    cmp::Ordering,
    ffi::{OsStr, OsString, c_void},
    fs::{File, OpenOptions},
    io,
    mem::{MaybeUninit, size_of},
    os::windows::{
        ffi::{OsStrExt, OsStringExt},
        fs::OpenOptionsExt,
    },
    path::{Path, PathBuf},
};
type Handle = *mut c_void;
pub(in crate::platform) const READ_ATTRIBUTES: u32 = 0x80;
pub(in crate::platform) const WRITE_ATTRIBUTES: u32 = 0x100;
pub(in crate::platform) const READ_CONTROL: u32 = 0x20000;
pub(in crate::platform) const DELETE: u32 = 0x10000;
pub(in crate::platform) const MAXIMUM_ALLOWED: u32 = 0x2000000;
pub(in crate::platform) const READ: u32 = 0x80000000;
pub(in crate::platform) const WRITE: u32 = 0x40000000;
pub(in crate::platform) const ALL_SHARE: u32 = 7;
#[derive(Clone, Copy, Default)]
#[repr(C)]
pub(in crate::platform) struct Basic {
    pub creation: i64,
    pub access: i64,
    pub modified: i64,
    pub changed: i64,
    pub attributes: u32,
}
#[derive(Clone, Copy, Default)]
#[repr(C)]
struct FileTime {
    low: u32,
    high: u32,
}
#[derive(Clone, Copy, Default)]
#[repr(C)]
struct Information {
    attributes: u32,
    creation: FileTime,
    access: FileTime,
    modified: FileTime,
    volume: u32,
    size_high: u32,
    size_low: u32,
    links: u32,
    index_high: u32,
    index_low: u32,
}
#[repr(C)]
struct Id {
    volume: u64,
    bytes: [u8; 16],
}
#[repr(C)]
struct Tag {
    attributes: u32,
    tag: u32,
}
#[repr(C)]
struct FindData {
    attributes: u32,
    creation: FileTime,
    access: FileTime,
    modified: FileTime,
    size_high: u32,
    size_low: u32,
    reserved: [u32; 2],
    name: [u16; 260],
    alternate: [u16; 14],
}
#[repr(C)]
struct StreamData {
    size: i64,
    name: [u16; 296],
}
#[link(name = "kernel32")]
unsafe extern "system" {
    fn GetFullPathNameW(path: *const u16, length: u32, out: *mut u16, part: *mut *mut u16) -> u32;
    fn GetFileInformationByHandleEx(handle: Handle, kind: u32, out: *mut c_void, size: u32) -> i32;
    fn GetFileInformationByHandle(handle: Handle, out: *mut Information) -> i32;
    fn SetFileInformationByHandle(handle: Handle, kind: u32, data: *const c_void, size: u32)
    -> i32;
    fn GetFileType(handle: Handle) -> u32;
    fn DeviceIoControl(
        handle: Handle,
        code: u32,
        input: *const c_void,
        input_size: u32,
        out: *mut c_void,
        out_size: u32,
        got: *mut u32,
        overlapped: *mut c_void,
    ) -> i32;
    fn SetFileTime(
        handle: Handle,
        birth: *const FileTime,
        access: *const FileTime,
        modified: *const FileTime,
    ) -> i32;
    fn CompareStringOrdinal(
        a: *const u16,
        a_len: i32,
        b: *const u16,
        b_len: i32,
        ignore_case: i32,
    ) -> i32;
    fn FindFirstFileW(path: *const u16, data: *mut FindData) -> Handle;
    fn FindFirstStreamW(path: *const u16, kind: u32, data: *mut StreamData, flags: u32) -> Handle;
    fn FindNextStreamW(handle: Handle, data: *mut StreamData) -> i32;
    fn FindClose(handle: Handle) -> i32;
    fn CloseHandle(handle: Handle) -> i32;
    fn LocalFree(value: *mut c_void) -> *mut c_void;
    fn CreateSymbolicLinkW(path: *const u16, target: *const u16, flags: u32) -> u8;
}
#[link(name = "advapi32")]
unsafe extern "system" {
    fn GetSecurityInfo(
        handle: Handle,
        kind: u32,
        scope: u32,
        owner: *mut *mut c_void,
        group: *mut *mut c_void,
        dacl: *mut *mut c_void,
        sacl: *mut *mut c_void,
        descriptor: *mut *mut c_void,
    ) -> u32;
    fn GetSecurityDescriptorLength(descriptor: *const c_void) -> u32;
    fn IsValidSecurityDescriptor(descriptor: *const c_void) -> i32;
    fn SetSecurityInfo(
        handle: Handle,
        kind: u32,
        scope: u32,
        owner: *const c_void,
        group: *const c_void,
        dacl: *const c_void,
        sacl: *const c_void,
    ) -> u32;
}
fn status(value: i32) -> io::Result<()> {
    if value != 0 {
        Ok(())
    } else {
        Err(io::Error::last_os_error())
    }
}
pub(in crate::platform) fn wide(value: &OsStr) -> io::Result<Vec<u16>> {
    let mut value: Vec<_> = value.encode_wide().collect();
    if value.contains(&0) || value.len() >= 32767 {
        return Err(io::ErrorKind::InvalidInput.into());
    }
    value.push(0);
    Ok(value)
}
pub(in crate::platform) fn full_path(path: &Path) -> io::Result<PathBuf> {
    let mut raw: Vec<_> = path
        .as_os_str()
        .encode_wide()
        .map(|c| if c == 47 { 92 } else { c })
        .collect();
    let prefix = |s: &str| s.encode_utf16().collect::<Vec<_>>();
    if raw.starts_with(&prefix("\\\\.\\")) || raw.starts_with(&prefix("\\??\\")) {
        return Err(io::ErrorKind::InvalidInput.into());
    }
    if raw.starts_with(&prefix("\\\\?\\UNC\\")) {
        raw.splice(..8, [92, 92]);
    } else if raw.starts_with(&prefix("\\\\?\\")) {
        raw.drain(..4);
    }
    if raw.is_empty() || raw.contains(&0) {
        return Err(io::ErrorKind::InvalidInput.into());
    }
    raw.push(0);
    let needed =
        unsafe { GetFullPathNameW(raw.as_ptr(), 0, std::ptr::null_mut(), std::ptr::null_mut()) };
    if needed == 0 {
        return Err(io::Error::last_os_error());
    }
    if needed > 32760 {
        return Err(io::ErrorKind::InvalidInput.into());
    }
    let mut out = vec![0u16; needed as usize + 1];
    let n = unsafe {
        GetFullPathNameW(
            raw.as_ptr(),
            out.len() as u32,
            out.as_mut_ptr(),
            std::ptr::null_mut(),
        )
    };
    if n == 0 || n > needed {
        return Err(io::Error::last_os_error());
    }
    out.truncate(n as usize);
    let mut result = if out.starts_with(&[92, 92]) {
        out.drain(..2);
        prefix("\\\\?\\UNC\\")
    } else if out.len() >= 3 && out[1] == 58 && out[2] == 92 {
        prefix("\\\\?\\")
    } else {
        return Err(io::ErrorKind::InvalidInput.into());
    };
    result.extend(out);
    Ok(PathBuf::from(OsString::from_wide(&result)))
}
pub(in crate::platform) fn open(path: &Path, access: u32, share: u32) -> io::Result<File> {
    OpenOptions::new()
        .access_mode(access)
        .share_mode(share)
        .custom_flags(0x2200000)
        .open(path)
}
pub(in crate::platform) fn create(path: &Path) -> io::Result<File> {
    OpenOptions::new()
        .write(true)
        .access_mode(WRITE | DELETE)
        .share_mode(0)
        .create_new(true)
        .open(path)
}
fn info<T>(file: &File, kind: u32) -> io::Result<T> {
    let mut out = MaybeUninit::<T>::zeroed();
    unsafe {
        status(GetFileInformationByHandleEx(
            file.as_raw_handle(),
            kind,
            out.as_mut_ptr().cast(),
            size_of::<T>() as u32,
        ))?;
        Ok(out.assume_init())
    }
}
pub(in crate::platform) fn basic(file: &File) -> io::Result<Basic> {
    info(file, 0)
}
pub(in crate::platform) fn kind(file: &File) -> io::Result<RecordKind> {
    let tag: Tag = info(file, 9)?;
    if tag.attributes & 0x400 != 0 {
        if tag.tag == 0xa000000c {
            return Ok(RecordKind::Symlink);
        }
        return Err(io::Error::from_raw_os_error(50));
    }
    if unsafe { GetFileType(file.as_raw_handle()) } != 1 {
        return Err(io::Error::from_raw_os_error(50));
    }
    Ok(if tag.attributes & 16 != 0 {
        RecordKind::Directory
    } else {
        RecordKind::File
    })
}
pub(in crate::platform) fn identity(file: &File) -> io::Result<FileIdentity> {
    let mut value = Information::default();
    unsafe {
        status(GetFileInformationByHandle(file.as_raw_handle(), &mut value))?;
    }
    let mut result = FileIdentity {
        device: u64::from(value.volume),
        inode: u64::from(value.index_high) << 32 | u64::from(value.index_low),
        inode_high: 0,
        links: u64::from(value.links),
        size: u64::from(value.size_high) << 32 | u64::from(value.size_low),
    };
    if let Ok(id) = info::<Id>(file, 18) {
        result.device = id.volume;
        result.inode = u64::from_le_bytes(id.bytes[..8].try_into().unwrap());
        result.inode_high = u64::from_le_bytes(id.bytes[8..].try_into().unwrap());
    }
    Ok(result)
}
pub(in crate::platform) fn link_target(file: &File) -> io::Result<Vec<u8>> {
    let mut bytes = vec![0u8; 16384];
    let mut got = 0;
    unsafe {
        status(DeviceIoControl(
            file.as_raw_handle(),
            0x900a8,
            std::ptr::null(),
            0,
            bytes.as_mut_ptr().cast(),
            bytes.len() as u32,
            &mut got,
            std::ptr::null_mut(),
        ))?;
    }
    if got < 20 || got as usize > bytes.len() {
        return Err(io::ErrorKind::InvalidData.into());
    }
    bytes.truncate(got as usize);
    let u16_at = |at: usize| u16::from_le_bytes(bytes[at..at + 2].try_into().unwrap()) as usize;
    let u32_at = |at: usize| u32::from_le_bytes(bytes[at..at + 4].try_into().unwrap());
    let offset = u16_at(8);
    let length = u16_at(10);
    let flags = u32_at(16);
    if u32_at(0) != 0xa000000c
        || u16_at(4) != bytes.len() - 8
        || (offset | length) & 1 != 0
        || length == 0
        || flags & !1 != 0
        || offset + length > bytes.len() - 20
    {
        return Err(io::ErrorKind::InvalidData.into());
    }
    let words: Vec<_> = bytes[20 + offset..20 + offset + length]
        .chunks_exact(2)
        .map(|c| u16::from_le_bytes([c[0], c[1]]))
        .collect();
    let mut text = String::from_utf16(&words).map_err(|_| io::ErrorKind::InvalidData)?;
    if flags & 1 == 0 && text.starts_with("\\??\\") {
        text = if let Some(unc) = text.strip_prefix("\\??\\UNC\\") {
            format!("\\\\{unc}")
        } else {
            text[4..].into()
        };
    }
    Ok(text.into_bytes())
}
struct Search(Handle);
impl Drop for Search {
    fn drop(&mut self) {
        unsafe {
            FindClose(self.0);
        }
    }
}
fn search(value: Handle) -> io::Result<Search> {
    if value as isize == -1 {
        Err(io::Error::last_os_error())
    } else {
        Ok(Search(value))
    }
}
pub(in crate::platform) fn exact_leaf(path: &Path) -> io::Result<bool> {
    let name = wide(path.as_os_str())?;
    let mut found = MaybeUninit::<FindData>::zeroed();
    let _search = search(unsafe { FindFirstFileW(name.as_ptr(), found.as_mut_ptr()) })?;
    let found = unsafe { found.assume_init() };
    let n = found
        .name
        .iter()
        .position(|&v| v == 0)
        .unwrap_or(found.name.len());
    Ok(path.file_name() == Some(OsString::from_wide(&found.name[..n]).as_os_str()))
}
pub(in crate::platform) fn compare(a: &OsStr, b: &OsStr) -> io::Result<Ordering> {
    let a = wide(a)?;
    let b = wide(b)?;
    match unsafe { CompareStringOrdinal(a.as_ptr(), -1, b.as_ptr(), -1, 1) } {
        1 => Ok(Ordering::Less),
        2 => Ok(Ordering::Equal),
        3 => Ok(Ordering::Greater),
        _ => Err(io::Error::last_os_error()),
    }
}
pub(in crate::platform) fn stream_list(path: &Path) -> io::Result<Vec<(OsString, u64)>> {
    let path = wide(path.as_os_str())?;
    let mut data = MaybeUninit::<StreamData>::zeroed();
    let handle = unsafe { FindFirstStreamW(path.as_ptr(), 0, data.as_mut_ptr(), 0) };
    let search = match search(handle) {
        Ok(h) => h,
        Err(e) if matches!(e.raw_os_error(), Some(38 | 87 | 50)) => return Ok(Vec::new()),
        Err(e) => return Err(e),
    };
    let mut output = Vec::new();
    loop {
        let value = unsafe { data.assume_init_ref() };
        let n = value
            .name
            .iter()
            .position(|&c| c == 0)
            .ok_or(io::ErrorKind::InvalidData)?;
        let size = u64::try_from(value.size).map_err(|_| io::ErrorKind::InvalidData)?;
        output
            .try_reserve(1)
            .map_err(|_| io::ErrorKind::OutOfMemory)?;
        output.push((OsString::from_wide(&value.name[..n]), size));
        if unsafe { FindNextStreamW(search.0, data.as_mut_ptr()) } == 0 {
            let e = io::Error::last_os_error();
            if e.raw_os_error() == Some(38) {
                break;
            }
            return Err(e);
        }
    }
    Ok(output)
}
pub(in crate::platform) fn set_times(
    file: &File,
    birth: Option<u64>,
    access: Option<u64>,
    modified: Option<u64>,
) -> io::Result<()> {
    let convert = |t: u64| FileTime {
        low: t as u32,
        high: (t >> 32) as u32,
    };
    let b = birth.map(convert);
    let a = access.map(convert);
    let m = modified.map(convert);
    unsafe {
        status(SetFileTime(
            file.as_raw_handle(),
            b.as_ref().map_or(std::ptr::null(), |v| v),
            a.as_ref().map_or(std::ptr::null(), |v| v),
            m.as_ref().map_or(std::ptr::null(), |v| v),
        ))
    }
}
pub(in crate::platform) fn attributes(file: &File, value: u32) -> io::Result<()> {
    let value = Basic {
        attributes: if value == 0 { 128 } else { value },
        ..Basic::default()
    };
    unsafe {
        status(SetFileInformationByHandle(
            file.as_raw_handle(),
            0,
            (&value as *const Basic).cast(),
            size_of::<Basic>() as u32,
        ))
    }
}
pub(in crate::platform) fn rename(file: &File, path: &Path, replace: bool) -> io::Result<()> {
    let name = wide(path.as_os_str())?;
    let bytes = 20 + name.len() * 2;
    let mut buffer = vec![0u64; bytes.div_ceil(8)];
    // FILE_RENAME_INFO has an aligned OS-only variable tail at offset 20.
    let raw = unsafe {
        std::slice::from_raw_parts_mut(buffer.as_mut_ptr().cast::<u8>(), buffer.len() * 8)
    };
    raw[0] = u8::from(replace);
    raw[16..20].copy_from_slice(&((name.len() - 1) as u32 * 2).to_le_bytes());
    for (chunk, value) in raw[20..bytes].chunks_exact_mut(2).zip(name) {
        chunk.copy_from_slice(&value.to_le_bytes());
    }
    unsafe {
        status(SetFileInformationByHandle(
            file.as_raw_handle(),
            3,
            buffer.as_ptr().cast(),
            bytes as u32,
        ))
    }
}
pub(in crate::platform) fn discard(file: &File) {
    let delete = 1u8;
    unsafe {
        SetFileInformationByHandle(file.as_raw_handle(), 4, (&delete as *const u8).cast(), 1);
    }
}
pub(in crate::platform) fn finish(file: File) -> io::Result<()> {
    unsafe { status(CloseHandle(file.into_raw_handle())) }
}
pub(in crate::platform) fn symlink(path: &Path, target: &OsStr, directory: bool) -> io::Result<()> {
    let path = wide(path.as_os_str())?;
    let target = wide(target)?;
    let flags = u32::from(directory);
    if unsafe { CreateSymbolicLinkW(path.as_ptr(), target.as_ptr(), flags | 2) } != 0 {
        return Ok(());
    }
    if io::Error::last_os_error().raw_os_error() == Some(87)
        && unsafe { CreateSymbolicLinkW(path.as_ptr(), target.as_ptr(), flags) } != 0
    {
        return Ok(());
    }
    Err(io::Error::last_os_error())
}
struct Local(*mut c_void);
impl Drop for Local {
    fn drop(&mut self) {
        unsafe {
            LocalFree(self.0);
        }
    }
}
pub(in crate::platform) fn security(file: &File) -> io::Result<Vec<u8>> {
    let mut ptr = std::ptr::null_mut();
    let code = unsafe {
        GetSecurityInfo(
            file.as_raw_handle(),
            1,
            7,
            std::ptr::null_mut(),
            std::ptr::null_mut(),
            std::ptr::null_mut(),
            std::ptr::null_mut(),
            &mut ptr,
        )
    };
    if code != 0 {
        return Err(io::Error::from_raw_os_error(code as i32));
    }
    let descriptor = Local(ptr);
    if descriptor.0.is_null() {
        return Err(io::ErrorKind::InvalidData.into());
    }
    let size = unsafe { GetSecurityDescriptorLength(descriptor.0) } as usize;
    if !(20..=MAX_BYTES).contains(&size) {
        return Err(io::ErrorKind::InvalidData.into());
    }
    let mut out = Vec::new();
    out.try_reserve_exact(size)
        .map_err(|_| io::ErrorKind::OutOfMemory)?;
    out.extend_from_slice(unsafe { std::slice::from_raw_parts(descriptor.0.cast(), size) });
    Ok(out)
}
pub(in crate::platform) fn restore_security(file: &File, bytes: &[u8]) -> io::Result<()> {
    use super::super::windows_rules::Security;
    let expected = Security::parse(bytes).ok_or(io::ErrorKind::InvalidData)?;
    // Offsets, SIDs and every ACE are bounded before calling a pointer-only API.
    if unsafe { IsValidSecurityDescriptor(bytes.as_ptr().cast()) } == 0 {
        return Err(io::ErrorKind::InvalidData.into());
    }
    let current = security(file).ok();
    let current = current.as_deref().and_then(Security::parse);
    let mut scope = 0;
    if expected.control & 4 != 0 {
        scope |= 4 | if expected.control & 0x1000 != 0 {
            0x80000000
        } else {
            0x20000000
        };
    }
    if current
        .as_ref()
        .is_none_or(|c| expected.owner.is_some() && c.owner != expected.owner)
    {
        scope |= 1;
    }
    if current
        .as_ref()
        .is_none_or(|c| expected.group.is_some() && c.group != expected.group)
    {
        scope |= 2;
    }
    if let Some(c) = &current {
        if expected.control & 4 != 0
            && c.control & 4 != 0
            && expected.dacl == c.dacl
            && (expected.control ^ c.control) & 0x1000 == 0
        {
            scope &= !(4 | 0x80000000 | 0x20000000);
        }
    }
    if scope == 0 {
        return Ok(());
    }
    let ptr = |v: Option<&[u8]>| v.map_or(std::ptr::null(), |v| v.as_ptr().cast());
    let code = unsafe {
        SetSecurityInfo(
            file.as_raw_handle(),
            1,
            scope,
            ptr(expected.owner),
            ptr(expected.group),
            ptr(expected.dacl),
            std::ptr::null(),
        )
    };
    if code == 0 {
        Ok(())
    } else {
        Err(io::Error::from_raw_os_error(code as i32))
    }
}
