//! UHA02's 48-byte header, full CRCs and default-password table cipher.
use super::{ArchiveError, Header, wire::*};
use uharc_core::shared::crc32;

pub(super) fn header(raw: &[u8], offset: usize) -> Result<Header, ArchiveError> {
    let encoded = bytes(raw, offset, 48)?;
    let mut plain: [u8; 48] = encoded.try_into().unwrap();
    for i in 0..40 {
        plain[4 + i] ^= encoded[44].wrapping_add((i * i) as u8);
    }
    let header_checksum = u32le(encoded, 44)?;
    if crc32::ieee(&plain[4..44]) != header_checksum {
        return Err(ArchiveError::Checksum("header"));
    }
    let file_count = u32le(&plain, 12)?;
    let packed_size = u32le(&plain, 20)?;
    let names_packed = u32le(&plain, 28)?;
    let attributes_packed = u32le(&plain, 32)?;
    let attributes2_packed = u32le(&plain, 36)?;
    let mut cursor = offset.checked_add(48).ok_or(ArchiveError::Truncated)?;
    let mut section = |size: u64| {
        let start = cursor;
        cursor = cursor
            .checked_add(usize::try_from(size).map_err(|_| ArchiveError::Truncated)?)
            .ok_or(ArchiveError::Truncated)?;
        Ok::<_, ArchiveError>(start..cursor)
    };
    Ok(Header {
        version: 2,
        created: u32le(&plain, 4)?,
        flags: 0,
        family: 0,
        order: plain[9],
        directory_count: u16le(&plain, 10)?,
        unpacked_size: u32le(&plain, 16)?,
        packed_size,
        file_count,
        names_unpacked: u32le(&plain, 24)?,
        names_packed,
        attributes_packed,
        attributes2_packed,
        names_checksum: 0,
        attributes_checksum: 0,
        attributes2_checksum: 0,
        header_checksum,
        contents_checksum: Some(u32le(&plain, 40)?),
        offset,
        data: section(u64::from(packed_size))?,
        crcs: section(u64::from(file_count) * 4)?,
        names: section(u64::from(names_packed))?,
        attributes: section(u64::from(attributes_packed))?,
        attributes2: section(u64::from(attributes2_packed))?,
    })
}

pub(super) fn table_key() -> [u8; 256] {
    let password = b"UHARC Default Password";
    let mut key = std::array::from_fn(|i| password[i % password.len()]);
    for offset in (0..256).step_by(8) {
        let crc = crc32::update(u32::MAX, &key);
        for (i, byte) in crc.to_le_bytes().iter().enumerate() {
            key[offset + i] ^= byte;
            key[offset + 4 + i] ^= !byte;
        }
    }
    key
}
pub(super) fn apply_section(mut key: [u8; 256], data: &mut [u8]) {
    let mut position = 0u8;
    for byte in data {
        let previous = key[position as usize];
        position = position.wrapping_add(1);
        key[position as usize] = key[position as usize].wrapping_add(previous);
        *byte ^= key[position as usize];
    }
}
