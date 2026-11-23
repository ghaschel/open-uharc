//! Process and terminal OS boundaries used by the normal Rust CLI startup.
#[cfg(unix)]
use std::sync::atomic::{AtomicBool, Ordering};
#[cfg(unix)]
static INHERITED_PIPE_IGNORED: AtomicBool = AtomicBool::new(false);
#[cfg(target_os = "macos")]
#[repr(C)]
struct Action {
    handler: usize,
    mask: u32,
    flags: i32,
}
#[cfg(target_os = "macos")]
unsafe extern "C" {
    fn sigaction(signal: i32, action: *const Action, previous: *mut Action) -> i32;
}
#[cfg(unix)]
unsafe extern "C" {
    fn signal(number: i32, handler: usize) -> usize;
    fn nice(increment: i32) -> i32;
}
#[cfg(unix)]
extern "C" fn capture_sigpipe() {
    #[cfg(target_os = "macos")]
    {
        let mut previous = Action {
            handler: 0,
            mask: 0,
            flags: 0,
        };
        if unsafe { sigaction(13, std::ptr::null(), &mut previous) } == 0 {
            INHERITED_PIPE_IGNORED.store(previous.handler == 1, Ordering::Relaxed);
        }
    }
    #[cfg(target_os = "linux")]
    {
        let mut previous = std::mem::MaybeUninit::<libc::sigaction>::zeroed();
        if unsafe { libc::sigaction(libc::SIGPIPE, std::ptr::null(), previous.as_mut_ptr()) } == 0 {
            INHERITED_PIPE_IGNORED.store(
                unsafe { previous.assume_init() }.sa_sigaction == libc::SIG_IGN,
                Ordering::Relaxed,
            );
        }
    }
}
// Rust startup overwrites SIGPIPE. The OS invokes this initializer before that
// startup; it only reads the inherited disposition, with no allocation or I/O.
// exec preserves ignored signals and resets caught handlers to default.
// ASan redzones must not change this OS-defined array of function pointers.
// Only this immutable table slot is excluded; capture_sigpipe stays instrumented.
#[cfg(unix)]
#[cfg_attr(uharc_address_sanitizer, sanitize(address = "off"))]
#[used]
#[cfg_attr(
    target_os = "macos",
    unsafe(link_section = "__DATA,__mod_init_func,mod_init_funcs")
)]
#[cfg_attr(target_os = "linux", unsafe(link_section = ".init_array"))]
static CAPTURE: extern "C" fn() = capture_sigpipe;
/// Called by main before output; library operations do not change signal state.
pub fn restore_inherited_sigpipe() {
    #[cfg(unix)]
    unsafe {
        signal(
            13,
            usize::from(INHERITED_PIPE_IGNORED.load(Ordering::Relaxed)),
        );
    }
}
pub(crate) fn idle() {
    #[cfg(unix)]
    unsafe {
        nice(10);
    }
    #[cfg(windows)]
    unsafe {
        SetPriorityClass(GetCurrentProcess(), 0x40);
    }
}
#[cfg(target_os = "macos")]
#[repr(C)]
#[derive(Clone, Copy)]
struct Termios {
    input: u64,
    output: u64,
    control: u64,
    local: u64,
    characters: [u8; 20],
    input_speed: u64,
    output_speed: u64,
}
#[cfg(target_os = "linux")]
type Termios = libc::termios;
#[cfg(unix)]
unsafe extern "C" {
    fn tcgetattr(fd: i32, out: *mut Termios) -> i32;
    fn tcsetattr(fd: i32, when: i32, value: *const Termios) -> i32;
    fn ioctl(fd: i32, request: std::ffi::c_ulong, ...) -> i32;
}
#[cfg(windows)]
#[link(name = "kernel32")]
unsafe extern "system" {
    fn GetStdHandle(kind: u32) -> *mut std::ffi::c_void;
    fn GetConsoleMode(handle: *mut std::ffi::c_void, mode: *mut u32) -> i32;
    fn SetConsoleMode(handle: *mut std::ffi::c_void, mode: u32) -> i32;
    fn GetCurrentProcess() -> *mut std::ffi::c_void;
    fn SetPriorityClass(process: *mut std::ffi::c_void, class: u32) -> i32;
    fn ReadConsoleW(
        handle: *mut std::ffi::c_void,
        buffer: *mut u16,
        length: u32,
        read: *mut u32,
        input: *mut std::ffi::c_void,
    ) -> i32;
}
/// A single console key on Windows, ordinary stdin on POSIX or redirected input.
pub(crate) fn key() -> std::io::Result<u8> {
    #[cfg(windows)]
    {
        let handle = unsafe { GetStdHandle((-10i32) as u32) };
        let mut mode = 0;
        if unsafe { GetConsoleMode(handle, &mut mode) } != 0 {
            let _restore = EchoGuard {
                previous: Some((handle, mode)),
            };
            if unsafe { SetConsoleMode(handle, mode & !6) } == 0 {
                return Err(std::io::Error::last_os_error());
            }
            let (mut character, mut read) = (0u16, 0u32);
            if unsafe { ReadConsoleW(handle, &mut character, 1, &mut read, std::ptr::null_mut()) }
                == 0
            {
                return Err(std::io::Error::last_os_error());
            }
            if read == 0 {
                return Err(std::io::ErrorKind::UnexpectedEof.into());
            }
            return Ok(u8::try_from(character).unwrap_or(b'?'));
        }
    }
    use std::io::Read;
    let mut character = [0];
    std::io::stdin().read_exact(&mut character)?;
    Ok(character[0])
}
/// Restores terminal echo on every return path, including read errors.
pub(crate) struct EchoGuard {
    #[cfg(unix)]
    previous: Option<Termios>,
    #[cfg(windows)]
    previous: Option<(*mut std::ffi::c_void, u32)>,
}
impl EchoGuard {
    pub fn hide() -> Self {
        #[cfg(unix)]
        {
            let mut previous = std::mem::MaybeUninit::<Termios>::uninit();
            if unsafe { tcgetattr(0, previous.as_mut_ptr()) } != 0 {
                return Self { previous: None };
            }
            let previous = unsafe { previous.assume_init() };
            let mut hidden = previous;
            #[cfg(target_os = "macos")]
            {
                hidden.local &= !8;
            }
            #[cfg(target_os = "linux")]
            {
                hidden.c_lflag &= !libc::ECHO;
            }
            unsafe {
                tcsetattr(0, 0, &hidden);
            }
            Self {
                previous: Some(previous),
            }
        }
        #[cfg(windows)]
        {
            let handle = unsafe { GetStdHandle((-10i32) as u32) };
            let mut mode = 0;
            if unsafe { GetConsoleMode(handle, &mut mode) } == 0 {
                return Self { previous: None };
            }
            unsafe {
                SetConsoleMode(handle, mode & !4);
            }
            Self {
                previous: Some((handle, mode)),
            }
        }
    }
}
impl Drop for EchoGuard {
    fn drop(&mut self) {
        #[cfg(unix)]
        if let Some(previous) = &self.previous {
            unsafe {
                tcsetattr(0, 0, previous);
            }
        }
        #[cfg(windows)]
        if let Some((handle, mode)) = self.previous {
            unsafe {
                SetConsoleMode(handle, mode);
            }
        }
    }
}
pub(crate) fn terminal_width() -> Option<usize> {
    #[cfg(unix)]
    {
        #[repr(C)]
        struct Size {
            rows: u16,
            columns: u16,
            x: u16,
            y: u16,
        }
        let mut size = Size {
            rows: 0,
            columns: 0,
            x: 0,
            y: 0,
        };
        #[cfg(target_os = "macos")]
        let request = 0x40087468;
        #[cfg(target_os = "linux")]
        let request = libc::TIOCGWINSZ;
        if unsafe { ioctl(1, request, &mut size) } == 0 && size.columns > 1 {
            Some(usize::from(size.columns))
        } else {
            None
        }
    }
    #[cfg(windows)]
    {
        None
    }
}
