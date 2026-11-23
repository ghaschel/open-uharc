//! Checked little-endian fields and fallible allocation shared by wire formats.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
use super::ArchiveError;
pub(crate) fn bytes(data: &[u8], offset: usize, length: usize) -> Result<&[u8], ArchiveError> {
    data.get(offset..offset.checked_add(length).ok_or(ArchiveError::Truncated)?)
        .ok_or(ArchiveError::Truncated)
}
pub(crate) fn u16le(data: &[u8], offset: usize) -> Result<u16, ArchiveError> {
    Ok(u16::from_le_bytes(
        bytes(data, offset, 2)?.try_into().unwrap(),
    ))
}
pub(crate) fn u24le(data: &[u8], offset: usize) -> Result<u32, ArchiveError> {
    let b = bytes(data, offset, 3)?;
    Ok(u32::from(b[0]) | u32::from(b[1]) << 8 | u32::from(b[2]) << 16)
}
pub(crate) fn u32le(data: &[u8], offset: usize) -> Result<u32, ArchiveError> {
    Ok(u32::from_le_bytes(
        bytes(data, offset, 4)?.try_into().unwrap(),
    ))
}
pub(crate) fn u64le(data: &[u8], offset: usize) -> Result<u64, ArchiveError> {
    Ok(u64::from_le_bytes(
        bytes(data, offset, 8)?.try_into().unwrap(),
    ))
}
pub(crate) fn zeroed(length: usize) -> Result<Vec<u8>, ArchiveError> {
    let mut out = Vec::new();
    out.try_reserve_exact(length)?;
    out.resize(length, 0);
    Ok(out)
}
pub(crate) fn copy(data: &[u8]) -> Result<Vec<u8>, ArchiveError> {
    let mut out = Vec::new();
    out.try_reserve_exact(data.len())?;
    out.extend_from_slice(data);
    Ok(out)
}
pub(crate) fn mask_header(mut plain: [u8; 39]) -> [u8; 39] {
    let checksum = uharc_core::shared::crc32::ieee(&plain[4..35]) as u16;
    for i in 0..31 {
        plain[4 + i] ^= (checksum as u8).wrapping_add((i * i) as u8);
    }
    plain[37..39].copy_from_slice(&checksum.to_le_bytes());
    plain
}
