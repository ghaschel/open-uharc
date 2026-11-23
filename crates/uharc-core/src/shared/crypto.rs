//! Original UHARC password transformation, retained for format compatibility.
//! This is a legacy cipher, not a replacement cryptographic protocol.
use crate::{error::CodecError, shared::crc32};
pub const DEFAULT_PASSWORD: &[u8] = b"UHARC Default Password";

pub struct CryptoKey {
    table: [u8; 256],
}
impl CryptoKey {
    pub fn new(password: &[u8]) -> Self {
        let mut table = [0u8; 256];
        if !password.is_empty() {
            table[0] = password.len() as u8;
            for i in 0..255 {
                table[i + 1] = password[i % password.len()];
            }
            for offset in (0..256).step_by(8) {
                let crc = crc32::update(u32::MAX, &table);
                let a =
                    u32::from_le_bytes(table[offset..offset + 4].try_into().expect("fixed word"))
                        ^ crc;
                let b = u32::from_le_bytes(
                    table[offset + 4..offset + 8]
                        .try_into()
                        .expect("fixed word"),
                ) ^ !crc;
                table[offset..offset + 4].copy_from_slice(&a.to_le_bytes());
                table[offset + 4..offset + 8].copy_from_slice(&b.to_le_bytes());
            }
        }
        Self { table }
    }
    /// Start a fresh keystream for each archive section; sections do not share
    /// stream position. A stream itself may be applied in arbitrary chunks.
    pub fn stream(&self) -> CryptoState {
        CryptoState {
            table: self.table,
            index: 0,
            previous: 254,
        }
    }
    pub fn apply_section(&self, bytes: &mut [u8]) {
        self.stream().apply(bytes);
    }
}
pub struct CryptoState {
    table: [u8; 256],
    index: u8,
    previous: u8,
}
impl CryptoState {
    pub fn apply(&mut self, bytes: &mut [u8]) {
        for byte in bytes {
            self.previous = self.previous.wrapping_add(1);
            self.index = self.index.wrapping_add(1);
            let value = self.table[usize::from(self.index)];
            let updated = self.table[usize::from(self.index.wrapping_sub(1))].wrapping_add(value);
            self.table[usize::from(self.index)] = updated;
            *byte ^= updated;
            let prior = &mut self.table[usize::from(self.previous)];
            *prior = prior.wrapping_sub(value);
        }
    }
}
pub fn metadata_crypt(bytes: &mut [u8], password: &[u8], core_crc: u32) -> Result<(), CodecError> {
    if password.is_empty() {
        return Err(CodecError::PasswordRequired);
    }
    const PREFIX: &[u8] = b"UHARC metadata v1 ";
    const HEX: &[u8; 16] = b"0123456789ABCDEF";
    let length = PREFIX
        .len()
        .checked_add(9)
        .and_then(|n| n.checked_add(password.len()))
        .ok_or(CodecError::AllocationFailed)?;
    let mut derived = Vec::new();
    derived
        .try_reserve_exact(length)
        .map_err(|_| CodecError::AllocationFailed)?;
    derived.extend_from_slice(PREFIX);
    for shift in (0..8).rev() {
        derived.push(HEX[((core_crc >> (shift * 4)) & 15) as usize]);
    }
    derived.push(b':');
    derived.extend_from_slice(password);
    let key = CryptoKey::new(&derived);
    derived.fill(0);
    key.apply_section(bytes);
    Ok(())
}
