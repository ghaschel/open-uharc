//! Stateful legacy dictionary and escaped-byte expansion.
use super::tables::{T43691C, T436254, WORDS};
use crate::error::CodecError;
#[derive(Default)]
pub(super) struct TextOutput {
    pub mode: u8,
    pub marker: u8,
}
impl TextOutput {
    pub fn emit(
        &mut self,
        encoded: u8,
        output: &mut [u8],
        written: &mut usize,
        literal_limit: u32,
        escape_limit: u32,
    ) -> Result<(), CodecError> {
        let symbol = !encoded;
        let produced = *written as u32;
        let mut append = |bytes: &[u8]| -> Result<(), CodecError> {
            let end = written
                .checked_add(bytes.len())
                .ok_or(CodecError::InvalidData)?;
            output
                .get_mut(*written..end)
                .ok_or(CodecError::InvalidData)?
                .copy_from_slice(bytes);
            *written = end;
            Ok(())
        };
        if self.mode == 1 {
            self.mode = 0;
            if produced < escape_limit {
                let mark = u32::from(self.marker)
                    .checked_sub(166)
                    .ok_or(CodecError::InvalidData)?;
                let at = 1826 + mark * 11 + u32::from(symbol);
                return append(&[*T436254.get(at as usize).ok_or(CodecError::InvalidData)?]);
            }
            return if symbol == 254 {
                append(&[254])
            } else {
                append(&[0, 0, 3, 3, symbol])
            };
        }
        if produced >= escape_limit && symbol == 254 {
            self.mode = 1;
            return Ok(());
        }
        if produced >= literal_limit || symbol < 128 && self.mode == 0 {
            return append(&[symbol]);
        }
        let class = T43691C[symbol as usize];
        if class >= 200 {
            let byte = symbol.wrapping_sub(self.mode);
            self.mode = 0;
            return append(&[byte]);
        }
        if class == 100 {
            self.marker = symbol;
            self.mode = 1;
            return Ok(());
        }
        if class == 99 {
            self.mode = 32;
            return Ok(());
        }
        let word = *WORDS.get(class as usize).ok_or(CodecError::InvalidData)?;
        if self.mode != 0 {
            let (&first, rest) = word.split_first().ok_or(CodecError::InvalidData)?;
            append(&[first.wrapping_sub(32)])?;
            self.mode = 0;
            append(rest)
        } else {
            append(word)
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn dictionary_escapes_case_changes_and_cutoffs_match_independent_c() {
        let mut state = TextOutput::default();
        let mut output = vec![0; 65536];
        let mut written = 0;
        for line in
            include_str!("../../../../../../tests/fixtures/rust-native/legacy04/ppm-text.tsv")
                .lines()
        {
            let f: Vec<_> = line.split('\t').collect();
            let scenario: u32 = f[0].parse().unwrap();
            let step: u32 = f[1].parse().unwrap();
            if step == 0 {
                state = TextOutput::default();
                written = 0;
            }
            let before = written;
            state
                .emit(
                    f[2].parse().unwrap(),
                    &mut output,
                    &mut written,
                    if scenario == 1 { 128 } else { u32::MAX },
                    if scenario == 2 { 32 } else { u32::MAX },
                )
                .unwrap();
            let bytes: Vec<_> = if f[5] == "-" {
                vec![]
            } else {
                f[5].as_bytes()
                    .as_chunks::<2>()
                    .0
                    .iter()
                    .map(|s| u8::from_str_radix(std::str::from_utf8(s).unwrap(), 16).unwrap())
                    .collect()
            };
            assert_eq!(
                &output[before..written],
                bytes,
                "scenario {scenario}, step {step}"
            );
            assert_eq!(
                (state.mode, state.marker),
                (f[3].parse().unwrap(), f[4].parse().unwrap())
            );
        }
    }
    #[test]
    fn rejects_expansion_past_declared_output() {
        let mut state = TextOutput::default();
        let mut buffer = [0xa5; 4];
        let mut written = 0;
        assert!(
            state
                .emit(115, &mut buffer[1..3], &mut written, u32::MAX, u32::MAX)
                .is_err()
        );
        assert_eq!((buffer[0], buffer[3]), (0xa5, 0xa5));
    }
}
