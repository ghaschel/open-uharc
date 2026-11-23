#![allow(dead_code)]
#[cfg(target_os = "macos")]
use std::os::unix::fs::OpenOptionsExt;
use std::{
    ffi::{CString, c_char, c_int, c_void},
    fs::{self, FileTimes, OpenOptions, Permissions},
    os::unix::{ffi::OsStrExt, fs::PermissionsExt},
    path::{Path, PathBuf},
    sync::atomic::{AtomicU64, Ordering},
    time::{Duration, UNIX_EPOCH},
};
static SERIAL: AtomicU64 = AtomicU64::new(0);
pub struct Temp(pub PathBuf);
impl Temp {
    pub fn new() -> Self {
        let p = std::env::temp_dir().join(format!(
            "uha-owned-meta-{}-{}",
            std::process::id(),
            SERIAL.fetch_add(1, Ordering::Relaxed)
        ));
        fs::create_dir(&p).unwrap();
        Self(p)
    }
}
impl Drop for Temp {
    fn drop(&mut self) {
        fn clean(path: &Path) {
            if let Ok(m) = fs::symlink_metadata(path) {
                if m.is_dir() {
                    let _ = fs::set_permissions(path, Permissions::from_mode(0o700));
                    if let Ok(entries) = fs::read_dir(path) {
                        for e in entries.flatten() {
                            clean(&e.path());
                        }
                    }
                    let _ = fs::remove_dir(path);
                } else {
                    let _ = fs::remove_file(path);
                }
            }
        }
        clean(&self.0);
    }
}
#[cfg(target_os = "macos")]
unsafe extern "C" {
    fn setxattr(
        path: *const c_char,
        name: *const c_char,
        data: *const c_void,
        length: usize,
        position: u32,
        options: c_int,
    ) -> c_int;
    fn chflags(path: *const c_char, flags: u32) -> c_int;
    fn lchmod(path: *const c_char, mode: u16) -> c_int;
}
#[cfg(target_os = "linux")]
unsafe extern "C" {
    fn setxattr(
        path: *const c_char,
        name: *const c_char,
        data: *const c_void,
        length: usize,
        flags: c_int,
    ) -> c_int;
    fn lsetxattr(
        path: *const c_char,
        name: *const c_char,
        data: *const c_void,
        length: usize,
        flags: c_int,
    ) -> c_int;
}
pub fn attr(path: &Path, name: &[u8], data: &[u8], link: bool) {
    let p = CString::new(path.as_os_str().as_bytes()).unwrap();
    let name = CString::new(name).unwrap();
    let rc = unsafe {
        #[cfg(target_os = "macos")]
        let r = setxattr(
            p.as_ptr(),
            name.as_ptr(),
            data.as_ptr().cast(),
            data.len(),
            0,
            i32::from(link),
        );
        #[cfg(target_os = "linux")]
        let r = if link {
            lsetxattr(
                p.as_ptr(),
                name.as_ptr(),
                data.as_ptr().cast(),
                data.len(),
                0,
            )
        } else {
            setxattr(
                p.as_ptr(),
                name.as_ptr(),
                data.as_ptr().cast(),
                data.len(),
                0,
            )
        };
        r
    };
    assert_eq!(
        rc,
        0,
        "{}: {}",
        path.display(),
        std::io::Error::last_os_error()
    );
}
pub fn times(path: &Path, link: bool, access: u64, modified: u64) {
    #[cfg(target_os = "linux")]
    if link {
        let p = CString::new(path.as_os_str().as_bytes()).unwrap();
        let times = [
            libc::timespec {
                tv_sec: access as i64,
                tv_nsec: 123456789,
            },
            libc::timespec {
                tv_sec: modified as i64,
                tv_nsec: 987654321,
            },
        ];
        assert_eq!(
            unsafe {
                libc::utimensat(
                    libc::AT_FDCWD,
                    p.as_ptr(),
                    times.as_ptr(),
                    libc::AT_SYMLINK_NOFOLLOW,
                )
            },
            0
        );
        return;
    }
    let mut options = OpenOptions::new();
    options.read(true);
    #[cfg(target_os = "macos")]
    if link {
        options.custom_flags(0x200000);
    }
    let file = options.open(path).unwrap();
    file.set_times(
        FileTimes::new()
            .set_accessed(UNIX_EPOCH + Duration::new(access, 123456789))
            .set_modified(UNIX_EPOCH + Duration::new(modified, 987654321)),
    )
    .unwrap();
}
#[cfg(target_os = "macos")]
pub fn mac_setup(file: &Path, link: &Path) {
    unsafe extern "C" {
        fn acl_init(count: c_int) -> *mut c_void;
        fn acl_create_entry(acl: *mut *mut c_void, entry: *mut *mut c_void) -> c_int;
        fn acl_set_tag_type(entry: *mut c_void, tag: u32) -> c_int;
        fn acl_set_qualifier(entry: *mut c_void, qualifier: *const c_void) -> c_int;
        fn acl_get_permset(entry: *mut c_void, set: *mut *mut c_void) -> c_int;
        fn acl_add_perm(set: *mut c_void, permission: u32) -> c_int;
        fn acl_set_permset(entry: *mut c_void, set: *mut c_void) -> c_int;
        fn acl_set_file(path: *const c_char, kind: u32, acl: *mut c_void) -> c_int;
        fn acl_free(p: *mut c_void) -> c_int;
        fn getuid() -> u32;
        fn mbr_uid_to_uuid(uid: u32, uuid: *mut u8) -> c_int;
    }
    let path = CString::new(file.as_os_str().as_bytes()).unwrap();
    let link = CString::new(link.as_os_str().as_bytes()).unwrap();
    unsafe {
        let mut uuid = [0; 16];
        assert_eq!(mbr_uid_to_uuid(getuid(), uuid.as_mut_ptr()), 0);
        let mut acl = acl_init(1);
        assert!(!acl.is_null());
        let mut entry = std::ptr::null_mut();
        let mut set = std::ptr::null_mut();
        assert_eq!(acl_create_entry(&mut acl, &mut entry), 0);
        assert_eq!(acl_set_tag_type(entry, 1), 0);
        assert_eq!(acl_set_qualifier(entry, uuid.as_ptr().cast()), 0);
        assert_eq!(acl_get_permset(entry, &mut set), 0);
        assert_eq!(acl_add_perm(set, 2), 0);
        assert_eq!(acl_set_permset(entry, set), 0);
        assert_eq!(acl_set_file(path.as_ptr(), 256, acl), 0);
        acl_free(acl);
        assert_eq!(chflags(path.as_ptr(), 0x8001), 0);
        assert_eq!(lchmod(link.as_ptr(), 0o703), 0);
    }
}
pub fn fifo(path: &Path) {
    let path = CString::new(path.as_os_str().as_bytes()).unwrap();
    #[cfg(target_os = "macos")]
    unsafe extern "C" {
        fn mkfifo(path: *const c_char, mode: u16) -> c_int;
    }
    #[cfg(target_os = "macos")]
    assert_eq!(unsafe { mkfifo(path.as_ptr(), 0o600) }, 0);
    #[cfg(target_os = "linux")]
    assert_eq!(unsafe { libc::mkfifo(path.as_ptr(), 0o600) }, 0);
}
