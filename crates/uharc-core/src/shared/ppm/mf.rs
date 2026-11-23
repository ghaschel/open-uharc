//! Dictionary matching and bounded length-tree decoding.
use super::{
    coding::Coding,
    state::{Match, PpmModel},
    tables::*,
};
use crate::error::CodecError;
use crate::shared::rangecoder::RangeEncoder;
pub(super) fn hash_one(ctx: u32) -> usize {
    ((ctx >> 13) ^ ctx) as usize & 0x3ffff
}
pub(super) fn hash_three(a: u32, b: u32, c: u32) -> usize {
    ((((a >> 15) ^ a) << 4) ^ (((b >> 15) ^ b) << 6) ^ ((c >> 15) ^ c)) as usize & 0x3ffff
}
fn backward(window: &[u8], a: usize, b: usize) -> usize {
    for n in (0..64).step_by(8) {
        let x = u64::from_le_bytes(window[a - n - 7..=a - n].try_into().unwrap());
        let y = u64::from_le_bytes(window[b - n - 7..=b - n].try_into().unwrap());
        if x != y {
            return n + ((x ^ y).leading_zeros() as usize / 8);
        }
    }
    64
}
impl PpmModel {
    pub(crate) fn class_escape(
        &mut self,
        writer: &mut RangeEncoder,
        ctx: usize,
        class: u8,
    ) -> Result<(), CodecError> {
        self.write_class(writer, ctx, 0)?;
        writer.encode(u32::from(class), 1, 10)?;
        self.select_class(class)
    }
    fn write_class(
        &self,
        writer: &mut RangeEncoder,
        ctx: usize,
        class: usize,
    ) -> Result<(), CodecError> {
        let row = self.lzp_class_rec[ctx];
        writer.encode(
            row[class].into(),
            u32::from(row[class + 1])
                .checked_sub(row[class].into())
                .ok_or(CodecError::InvalidData)?,
            row[3].into(),
        )
    }
    fn encode_length(
        &mut self,
        writer: &mut RangeEncoder,
        bank: usize,
        maximum: u8,
        wanted: u32,
        emit: bool,
    ) -> Result<bool, CodecError> {
        let mut node = 14usize;
        loop {
            let mut length = (node as u32 + 1) & 255;
            if u32::from(maximum) < length {
                let stop = wanted < length;
                if emit {
                    let probability = &mut self.len_prob[bank * 256 + node];
                    Coding::Encode(writer).bit(*probability, 4096, stop)?;
                    if stop {
                        *probability += (4096 - *probability) >> 4;
                    } else {
                        *probability -= *probability >> 4;
                    }
                }
                if stop {
                    length = node as u32;
                }
            } else if wanted < length {
                return Ok(false);
            }
            let next = PPMS_LENTREE[node * 2 + usize::from(length > node as u32)];
            if next == 0 {
                return Ok(length == wanted);
            }
            node = next as usize;
        }
    }
    pub(crate) fn match_encode(
        &mut self,
        writer: &mut RangeEncoder,
        symbols: &[u8],
        dictionary: bool,
        mut no_match: impl FnMut(&mut Self, &mut RangeEncoder, usize) -> Result<(), CodecError>,
    ) -> Result<Match, CodecError> {
        let mut result = Match {
            lzp_ctx: -1,
            ..Default::default()
        };
        let Some((position, kind, flag, h1)) = self.match_candidate()? else {
            return Ok(result);
        };
        let (maximum, bank) = self.match_limits(flag, h1)?;
        let mut wanted = 0u32;
        for (n, &symbol) in symbols.iter().take(255).enumerate() {
            let index = (position + n as u32) & self.win_mask;
            let distance = index.wrapping_sub(self.win_pos & self.win_mask) & self.win_mask;
            let predicted = if (distance as usize) < n {
                symbols[distance as usize]
            } else {
                self.window[index as usize]
            };
            if predicted != symbol {
                break;
            }
            wanted += 1;
        }
        result.lzp_ctx = kind as i32;
        if dictionary
            && wanted >= u32::from(maximum)
            && self.encode_length(writer, bank, maximum, wanted, false)?
        {
            self.write_class(writer, kind, 1)?;
            if !self.encode_length(writer, bank, maximum, wanted, true)? {
                return Err(CodecError::InvalidData);
            }
            result.lzp_cls = 1;
            return self.finish_match(result, position, h1, wanted);
        }
        no_match(self, writer, kind)?;
        self.write_class(writer, kind, 2)?;
        result.lzp_cls = 2;
        Ok(result)
    }
    pub(crate) fn lzp_update(&mut self, ctx: usize, class: usize) -> Result<(), CodecError> {
        let row = &mut self.lzp_class_rec[ctx];
        if class == 1 {
            row[2] = row[2].wrapping_add(32);
        }
        row[3] = row[3].wrapping_add(32);
        if row[3] >= 0x4000 {
            let a = u32::from(row[2]);
            let b = u32::from(row[1]);
            let x = ((a - b + 1) >> 1) + b;
            let y = (u32::from(row[3]) - a + 1) >> 1;
            row[2] = x as u16;
            row[3] = (x + y) as u16;
        }
        self.base46 = *PPMS_LZPTRANS
            .get(self.base46 as usize * 2 + class)
            .ok_or(CodecError::InvalidData)?;
        Ok(())
    }
    pub(crate) fn lzp_nomatch(&mut self) {
        let h = hash_one(self.roll_ctx0);
        self.d8 = self.d8.wrapping_add(1);
        self.len_tab[h] = 0;
    }
    fn lzp_class(&mut self, coder: &mut Coding<'_, '_>, ctx: usize) -> Result<usize, CodecError> {
        loop {
            let row = self.lzp_class_rec[ctx];
            let total = u32::from(row[3]);
            let threshold = coder.threshold(total, 0)?;
            let class = if threshold >= u32::from(row[2]) {
                2
            } else if threshold >= u32::from(row[1]) {
                1
            } else {
                0
            };
            coder.interval(
                u32::from(row[class]),
                u32::from(row[class + 1])
                    .checked_sub(u32::from(row[class]))
                    .ok_or(CodecError::InvalidData)?,
                total,
            )?;
            if class != 0 {
                return Ok(class);
            }
            let selected = coder.uniform(10, 0)? as u8;
            self.select_class(selected)?;
        }
    }
    fn classify_match(&self, h: usize, saved: u8, position: &mut u32) -> u32 {
        *position = self.win_pos.wrapping_sub(self.d4) & self.win_mask;
        if position.wrapping_sub(self.win_pos) & self.win_mask >= 0x104 {
            let base = (position.wrapping_sub(4) & self.win_mask) as usize;
            let w = u32::from_be_bytes(self.window[base..base + 4].try_into().unwrap());
            let ctx = self.roll_ctx0;
            if w & 65535 == ctx & 65535
                || w & 0xffff00ff == ctx & 0xffff00ff
                || w & 0xffffff00 == ctx & 0xffffff00
            {
                return 11;
            }
        }
        if saved >= 64 && self.len_tab[h] == 0 {
            return 0;
        }
        if self.roll_ctx0 != self.ht1_ctx[h] {
            return if *position != u32::MAX { 31 } else { 0 };
        }
        *position = self.ht1_pos[h];
        u32::from(*position != u32::MAX)
    }
    fn match_candidate(&mut self) -> Result<Option<(u32, usize, bool, usize)>, CodecError> {
        let h1 = hash_one(self.roll_ctx0);
        let h2 = hash_three(self.roll_ctx0, self.roll_ctx1, self.roll_ctx2);
        self.link_ptr = h1 as u32;
        let saved = self.link_tab[h1];
        let (mut best, mut position) = (0, 0);
        let mut current = self.win_pos;
        if current < 64 {
            current += self.win_wrap;
        }
        for candidate in [self.ht2_prev[h2], self.ht2_new[h2]] {
            if candidate == u32::MAX || candidate.wrapping_sub(self.win_pos) & self.win_mask < 0x140
            {
                continue;
            }
            let previous = if candidate < 64 {
                candidate + self.win_wrap
            } else {
                candidate
            };
            if self.window[(current - 12) as usize] != self.window[(previous - 12) as usize] {
                continue;
            }
            let length = backward(
                &self.window,
                (current - 1) as usize,
                (previous - 1) as usize,
            );
            if length >= best {
                best = length;
                position = candidate;
            }
        }
        let (mut kind, flag) = if self.b8 != 0 {
            position = self.win_pos.wrapping_sub(self.d4) & self.win_mask;
            (80 + u32::from(self.b8 > 2), true)
        } else if best >= if self.d8 >= 16 { 12 } else { 48 } {
            (21, false)
        } else {
            let kind = self.classify_match(h1, saved, &mut position);
            (kind, kind == 11)
        };
        self.ht1_pos[h1] = self.win_pos;
        self.ht1_ctx[h1] = self.roll_ctx0;
        self.ht2_prev[h2] = self.ht2_new[h2];
        self.ht2_new[h2] = self.win_pos;
        if kind == 0 || position.wrapping_sub(self.win_pos) & self.win_mask < 256 {
            return Ok(None);
        }
        if self.b8 == 0 {
            kind = if self.len_tab[h1] == 0 {
                kind + u32::from(self.base46) + 39
            } else {
                kind + u32::from(self.base46) - 1
            } & 255;
        }
        if self.has_cont != 0
            && self.window[self.cont_ofs as usize]
                == self.window[(position & self.win_mask) as usize]
        {
            self.lzp_update(kind as usize, 2)?;
            self.len_tab[h1] = 0;
            self.b8 = 0;
            return Ok(None);
        }
        Ok(Some((position, kind as usize, flag, h1)))
    }
    fn match_limits(&self, flag: bool, h1: usize) -> Result<(u8, usize), CodecError> {
        let result = if flag {
            (
                *PPMS_MAXLEN20
                    .get(((self.c4g << 2) / self.dcg) as usize)
                    .ok_or(CodecError::InvalidData)?,
                usize::from(self.b8 > 0) + 3 + usize::from(self.b8 > 2),
            )
        } else {
            let maximum = if self.a8g > self.dcg {
                *PPMS_MAXLEN10
                    .get(((self.a8g << 2) / self.dcg) as usize)
                    .ok_or(CodecError::InvalidData)?
            } else {
                let v = PPMS_MAXLEN30
                    .get(((self.c4g << 2) / self.dcg) as usize)
                    .ok_or(CodecError::InvalidData)?
                    .wrapping_sub(self.byte_class);
                if self.marker_fl != 0 {
                    v.wrapping_mul(2)
                } else {
                    v
                }
            };
            (
                maximum,
                usize::from(self.len_tab[h1] > 14) + usize::from(self.len_tab[h1] > 62),
            )
        };
        Ok(result)
    }
    pub(crate) fn match_decode(&mut self, coder: &mut Coding<'_, '_>) -> Result<Match, CodecError> {
        let mut result = Match {
            lzp_ctx: -1,
            ..Default::default()
        };
        let Some((position, kind, flag, h1)) = self.match_candidate()? else {
            return Ok(result);
        };
        let class = self.lzp_class(coder, kind)?;
        result.lzp_ctx = kind as i32;
        result.lzp_cls = class as i32;
        if class != 1 {
            return Ok(result);
        }
        let (maximum, bank) = self.match_limits(flag, h1)?;
        let mut node = 14usize;
        let length = loop {
            let mut value = (node as u32 + 1) & 255;
            if u32::from(maximum) < value {
                let probability = &mut self.len_prob[bank * 256 + node];
                let stop = coder.bit(*probability, 4096, false)?;
                if stop {
                    value = node as u32;
                    *probability += (4096 - *probability) >> 4;
                } else {
                    *probability -= *probability >> 4;
                }
            }
            let next = *PPMS_LENTREE
                .get(node * 2 + usize::from(value > node as u32))
                .ok_or(CodecError::InvalidData)?;
            if next == 0 {
                break value;
            }
            node = next as usize;
        };
        self.finish_match(result, position, h1, length)
    }
    fn finish_match(
        &mut self,
        mut result: Match,
        position: u32,
        h1: usize,
        length: u32,
    ) -> Result<Match, CodecError> {
        let distance = self.win_pos.wrapping_sub(position & self.win_mask) & self.win_mask;
        if distance == self.d4 {
            self.d8 >>= 1;
        } else {
            self.d4 = distance;
            self.d8 = self.d8.wrapping_add(length);
        }
        self.len_tab[h1] = length as u8;
        if length == 255 {
            self.has_cont = 0;
            self.cont_ofs = 0;
            self.b8 = self.b8.wrapping_add(1);
        } else {
            self.cont_ofs = ((position & self.win_mask) + length) & self.win_mask;
            self.has_cont = 1;
            self.b8 = 0;
        }
        result.is_match = 1;
        result.raw_len = length as i32;
        for n in 0..length as usize {
            let index = (position + n as u32) & self.win_mask;
            let distance = index.wrapping_sub(self.win_pos & self.win_mask) & self.win_mask;
            result.raw_syms[n] = if (distance as usize) < n {
                result.raw_syms[distance as usize]
            } else {
                self.window[index as usize]
            };
        }
        Ok(result)
    }
}
