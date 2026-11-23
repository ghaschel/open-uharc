use crate::error::CodecError;
/// Restore the legacy 1728-by-2376 monochrome fax layout.
pub fn restore_fax(bytes: &mut [u8]) -> Result<(), CodecError> {
    if bytes.len() != 513216 {
        return Ok(());
    }
    let mut output = super::zeroed(bytes.len())?;
    let mut at = 0;
    for row in 0..2376 {
        let mask = 1 << (7 - (row & 7));
        let base = (row >> 3) * 1728;
        for x in (0..1728).step_by(8) {
            let mut byte = 0;
            for bit in 0..8 {
                if bytes[base + x + bit] & mask != 0 {
                    byte |= 0x80 >> bit;
                }
            }
            output[at] = byte;
            at += 1;
        }
    }
    bytes.copy_from_slice(&output);
    Ok(())
}
