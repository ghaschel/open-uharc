//! Adaptive legacy PPM match-length bins and explicit class-change events.
use super::tables::{T433BE8, T433E77};
use crate::{error::CodecError, shared::rangecoder::RangeDecoder};
pub(super) enum LengthEvent {
    Group(u8),
    Length(u8),
}
pub(super) struct Lengths {
    pub rows: [[u16; 4]; 82],
    pub context: u8,
}
impl Default for Lengths {
    fn default() -> Self {
        let rows = std::array::from_fn(|i| {
            std::array::from_fn(|j| {
                u16::from_le_bytes([T433BE8[8 * i + 2 * j], T433BE8[8 * i + 2 * j + 1]])
            })
        });
        Self { rows, context: 0 }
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
            row[2] = row[2].wrapping_add(32);
        }
        row[3] = row[3].wrapping_add(32);
        if row[3] >= 16384 {
            let lower = (u32::from(row[2]) - u32::from(row[1]) + 1) >> 1;
            let upper = (u32::from(row[3]) - u32::from(row[2]) + 1) >> 1;
            row[2] = (lower + u32::from(row[1])) as u16;
            row[3] = (upper + u32::from(row[2])) as u16;
        }
        self.context = *T433E77
            .get(2 * self.context as usize + stage as usize)
            .ok_or(CodecError::InvalidData)?;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn adaptive_bins_class_changes_and_context_transitions_match_independent_c() {
        let mut seed = 0x74391bu32;
        let mut input = vec![0; 65536];
        for byte in &mut input {
            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
            *byte = (seed >> 24) as u8;
        }
        input[0] = 0;
        let mut reader = RangeDecoder::new(&input).unwrap();
        let mut model = Lengths::default();
        let mut group = 0;
        for line in
            include_str!("../../../../../../tests/fixtures/rust-native/legacy04/ppm-length.tsv")
                .lines()
        {
            let f: Vec<usize> = line.split('\t').map(|s| s.parse().unwrap()).collect();
            let symbol = loop {
                match model.next(&mut reader, f[1]).unwrap() {
                    LengthEvent::Group(g) => group = g,
                    LengthEvent::Length(s) => break s,
                }
            };
            assert_eq!(
                (
                    symbol as usize,
                    model.context as usize,
                    group as usize,
                    reader.position()
                ),
                (f[2], f[3], f[4], f[5]),
                "step {}",
                f[0]
            );
        }
    }
}
