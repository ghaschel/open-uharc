//! Lossless native name conversion; archive names remain byte strings.
use super::AppError;
use std::ffi::{OsStr, OsString};
#[cfg(unix)]
use std::os::unix::ffi::{OsStrExt, OsStringExt};
pub(super) fn bytes(value: &OsStr) -> Result<&[u8], AppError> {
    #[cfg(unix)]
    let value = value.as_bytes();
    #[cfg(windows)]
    let value = value.to_str().ok_or(AppError::InvalidName)?.as_bytes();
    if value.contains(&0) {
        return Err(AppError::InvalidName);
    }
    Ok(value)
}
pub(super) fn os(value: &[u8]) -> Result<OsString, AppError> {
    if value.contains(&0) {
        return Err(AppError::InvalidName);
    }
    #[cfg(unix)]
    {
        Ok(OsString::from_vec(value.to_vec()))
    }
    #[cfg(windows)]
    {
        Ok(OsString::from(
            std::str::from_utf8(value).map_err(|_| AppError::InvalidName)?,
        ))
    }
}
pub(super) fn basename(value: &[u8]) -> &[u8] {
    let name = value
        .rsplit(|&c| c == b'/' || c == b'\\')
        .next()
        .unwrap_or(value);
    if name.is_empty() { b"file" } else { name }
}

pub(super) fn safe_relative(value: &[u8]) -> bool {
    if value.is_empty()
        || matches!(value[0], b'/' | b'\\')
        || value.len() > 1 && value[0].is_ascii_alphabetic() && value[1] == b':'
        || value.contains(&0)
    {
        return false;
    }
    let mut depth = 0usize;
    for component in value.split(|&b| b == b'/' || b == b'\\') {
        match component {
            b"" | b"." => (),
            b".." => match depth.checked_sub(1) {
                Some(n) => depth = n,
                None => return false,
            },
            _ => depth += 1,
        }
    }
    true
}
/// Rebase full-path archives under the destination before resolving components.
/// The rooted filesystem layer still checks each resulting component and inode.
pub(super) fn legacy_relative(mut value: &[u8]) -> Result<Vec<u8>, AppError> {
    if value.len() > 1 && value[0].is_ascii_alphabetic() && value[1] == b':' {
        value = &value[2..];
    }
    while matches!(value.first(), Some(b'/' | b'\\')) {
        value = &value[1..];
    }
    if value.is_empty() {
        return Ok(Vec::new());
    }
    if !safe_relative(value) {
        return Err(AppError::InvalidName);
    }
    let mut components = Vec::new();
    for component in value.split(|&b| b == b'/' || b == b'\\') {
        match component {
            b"" | b"." => (),
            b".." => {
                components.pop();
            }
            _ => components.push(component),
        }
    }
    Ok(components.join(&b'/'))
}
