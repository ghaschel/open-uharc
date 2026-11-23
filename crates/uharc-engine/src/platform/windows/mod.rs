//! Owned Windows handles, rooted filesystem operations and metadata.
pub(crate) mod metadata;
pub(crate) mod native;
pub(crate) mod root;
#[link(name = "kernel32")]
#[link(name = "advapi32")]
unsafe extern "system" {}
