//! Adaptive legacy PPM match-length bins and explicit class-change events.
use super::tables::MATCH_SEEDS;
use crate::{decoders::legacy03::range::RangeDecoder, error::CodecError};
pub(super) enum LengthEvent {
    Group(u8),
    Length(u8),
}
pub(super) struct Lengths {
    pub rows: [[u16; 4]; 48],
    pub context: u8,
}
impl Default for Lengths {
    fn default() -> Self {
        let rows = std::array::from_fn(|i| {
            std::array::from_fn(|j| {
                u16::from_le_bytes([MATCH_SEEDS[8 * i + 2 * j], MATCH_SEEDS[8 * i + 2 * j + 1]])
            })
        });
        Self { rows, context: 7 }
    }
}
impl Lengths {
    pub fn reset_block(&mut self) {
        self.rows = Self::default().rows;
    }
    pub fn next(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        class: usize,
    ) -> Result<LengthEvent, CodecError> {
        let row = *self.rows.get(class).ok_or(CodecError::InvalidData)?;
        let threshold = reader.threshold(row[3].into())?;
        let stage = (0..3)
            .rev()
            .find(|&i| threshold >= u32::from(row[i]))
            .ok_or(CodecError::InvalidData)?;
        reader.remove(
            row[stage].into(),
            u32::from(row[stage + 1])
                .checked_sub(row[stage].into())
                .ok_or(CodecError::InvalidData)?,
        )?;
        if stage == 0 {
            return Ok(LengthEvent::Group(reader.uniform(10)? as u8));
        }
        self.update(class, stage as u8)?;
        Ok(LengthEvent::Length(stage as u8))
    }
    pub fn update(&mut self, class: usize, stage: u8) -> Result<(), CodecError> {
        if !(1..=2).contains(&stage) {
            return Err(CodecError::InvalidData);
        }
        let row = self.rows.get_mut(class).ok_or(CodecError::InvalidData)?;
        if stage == 1 {
            row[2] = row[2].wrapping_add(64);
        }
        row[3] = row[3].wrapping_add(64);
        if row[3] >= 16384 {
            let lower = (u32::from(row[2]) - u32::from(row[1]) + 1) >> 1;
            let upper = (u32::from(row[3]) - u32::from(row[2]) + 1) >> 1;
            row[2] = (lower + u32::from(row[1])) as u16;
            row[3] = (upper + u32::from(row[2])) as u16;
        }
        self.context = (self.context * 2 + stage - 1) & 7;
        Ok(())
    }
}
