//! Safe filesystem and process interfaces; native bindings stay within this module.
pub mod fs;
#[cfg(unix)]
mod posix;
pub mod process;
pub(crate) mod time;
#[cfg(windows)]
mod windows;
#[cfg(any(windows, test))]
mod windows_rules;
