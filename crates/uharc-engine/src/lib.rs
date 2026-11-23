//! Owned UHARC archive and command-line operations with narrow OS boundaries.
#![cfg_attr(uharc_address_sanitizer, feature(sanitize))]
#![deny(unsafe_op_in_unsafe_fn)]
#![warn(clippy::all)]
#[cfg(not(any(target_os = "macos", target_os = "linux", windows)))]
compile_error!("UHARC currently provides macOS, Linux and Windows platform backends");
#[cfg(not(target_pointer_width = "64"))]
compile_error!("UHARC currently requires a 64-bit target");
#[cfg(all(windows, not(target_env = "msvc")))]
compile_error!("Windows currently requires an MSVC/UCRT target");
pub mod app;
pub mod archive;
mod decoders;
mod encoders;
pub mod metadata;
pub mod platform;
