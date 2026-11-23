#![warn(clippy::all)]
pub(super) mod attributes;
#[cfg(target_os = "macos")]
pub(super) mod darwin;
pub(crate) mod directory;
pub(super) mod ffi;
pub(crate) mod metadata;
pub(crate) mod root;
