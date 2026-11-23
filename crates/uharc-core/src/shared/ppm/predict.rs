//! Record prediction probabilities and literal-path selection.
use super::{
    coding::Coding,
    state::{AdaptiveLiteral, PpmModel},
    tables::PPMS_PAGETAB,
};
use crate::error::CodecError;
pub(super) fn adapt(probability: &mut u32, hit: bool) {
    *probability = if hit {
        *probability + ((8192 - *probability) >> 6)
    } else {
        *probability - (*probability >> 6)
    };
}
impl PpmModel {
    pub(crate) fn predicted_record(
        &mut self,
        coder: &mut Coding<'_, '_>,
        record: usize,
        target: Option<u8>,
    ) -> Result<Option<u8>, CodecError> {
        let context = self.c48;
        let mut second = (context & 65535) as usize;
        if self.byte_class == 0 && self.novel[((context >> 16) & 255) as usize] != 0 {
            second += 65536;
        }
        let ctx = self.context();
        let recent = self.pred_byte[ctx];
        let row = &self.rec2s[second];
        let predicted = row[usize::from(row[19] & 15) + 9];
        let symbol = self.rec1s[record][13];
        let mut index = u32::from(self.rec1s[record][1]);
        if symbol == predicted {
            index += u32::from(row[19] >> 4);
        }
        if symbol == recent {
            index += u32::from(self.cls_idx[ctx]);
        }
        let mut sse = u32::from(symbol == predicted || symbol == recent);
        if row[7] != 0 && self.c54 < 6 {
            sse |= 16;
        }
        if self.byte_class == 0 {
            if self.novel[symbol as usize] != 0 {
                sse |= 2;
            }
        } else {
            if self.win_pos <= self.t46a[symbol as usize] {
                sse |= 256;
            }
            if u32::from(symbol) == context & 255 {
                sse |= 2;
            }
        }
        if index < 30 {
            sse |= context & 224;
            if self.byte_class == 0 {
                sse |= u32::from(self.novel[((context >> 8) & 255) as usize]) << 2;
                sse |= u32::from(self.novel[(context & 255) as usize]) << 3;
            } else {
                if context & 224 == (context >> 8) & 224 {
                    sse |= 8;
                }
                if context & 224 == u32::from(symbol) & 224 {
                    sse |= 4;
                }
            }
        }
        if self.last_ctx == self.last_sym[symbol as usize] {
            sse |= 512;
        }
        let index = PPMS_PAGETAB
            .get(index as usize)
            .ok_or(CodecError::InvalidData)?
            .wrapping_mul(1024)
            .wrapping_add(sse) as usize;
        let probability = self
            .pred_prob
            .get_mut(index)
            .ok_or(CodecError::InvalidData)?;
        let hit = coder.bit(*probability & 65535, 8192, target == Some(symbol))?;
        adapt(probability, hit);
        Ok(hit.then_some(symbol))
    }
    pub(crate) fn predicted_entry(
        &mut self,
        coder: &mut Coding<'_, '_>,
        record: usize,
        target: Option<u8>,
    ) -> Result<(bool, u32), CodecError> {
        let symbol = self.rec2s[record][9];
        let ctx = self.context();
        let predicted = if self.byte_class != 0 {
            self.byte_state.pred[ctx & 255]
        } else {
            self.pred_byte[ctx]
        };
        let mut sse = u32::from(symbol == predicted);
        let mut index = u32::from(self.rec2s[record][1] >> 1);
        if symbol == predicted {
            index += u32::from(self.cls_idx[ctx]);
        }
        if index < 16 {
            if self.byte_class == 0 {
                sse |= u32::from(self.novel[((self.c48 >> 8) & 255) as usize]) << 1;
                sse |= u32::from(self.novel[(self.c48 & 255) as usize]) << 2;
            } else {
                sse |= (self.c48 & 192) >> 5;
            }
        }
        if self.byte_class != 0 && self.win_pos <= self.t46a[symbol as usize] {
            sse |= 8;
        }
        if self.last_ctx == self.last_sym[symbol as usize] {
            sse |= 16;
        }
        let index = (PPMS_PAGETAB
            .get(index as usize)
            .ok_or(CodecError::InvalidData)?
            * 32
            + sse) as usize;
        let probability = self
            .entry_prob
            .get_mut(index)
            .ok_or(CodecError::InvalidData)?;
        let old = *probability & 65535;
        let hit = coder.bit(old, 8192, target == Some(symbol))?;
        adapt(probability, hit);
        Ok((hit, old))
    }
    pub(crate) fn adaptive_literal(
        &mut self,
        coder: &mut Coding<'_, '_>,
        ctx: usize,
        next: usize,
        target: Option<u8>,
    ) -> Result<AdaptiveLiteral, CodecError> {
        let mut result = AdaptiveLiteral {
            sse2_idx: -1,
            sse2_up_idx: -1,
            kernel_excl: -1,
            ..Default::default()
        };
        let age = self
            .age
            .wrapping_sub(self.age_ring[((self.age_ctr + 1) & 255) as usize]);
        let flag = usize::from(next == 0x301);
        let (kernel, work) = if !(0x6d4250..0xfeff01).contains(&age) {
            (ctx, next)
        } else if age < 0x91adc0 {
            if self.rec_a[flag] > self.rec_b[flag] {
                (512, 0x302 + flag)
            } else {
                (ctx, next)
            }
        } else {
            result.sym = coder.uniform(256, target.map_or(0, u32::from))? as i32;
            result.supported = 1;
            result.path_a = 1;
            result.kctx = ctx as i32;
            result.work_ctx = next as i32;
            return Ok(result);
        };
        self.work_ctx = work as i32;
        let (symbol, state) = self.kernel(coder, kernel, target)?;
        result.sym = symbol.into();
        result.supported = 1;
        result.kctx = kernel as i32;
        result.work_ctx = work as i32;
        result.weight = state.weight;
        result.sse2_idx = state.sse2_idx;
        result.sse2_up_idx = state.sse2_up_idx;
        result.kernel_excl = state.kernel_excl;
        Ok(result)
    }
}
