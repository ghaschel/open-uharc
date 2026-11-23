//! Literal frequencies, exclusions and Fenwick prefix trees owned by one stream.
use super::reset_vec;
use crate::{
    error::CodecError,
    shared::rangecoder::{RangeDecoder, RangeEncoder},
};
const ESCAPE: usize = 318;
#[derive(Default)]
pub(crate) struct LiteralModel {
    frequencies: Vec<[u16; 256]>,
    trees: Vec<[u16; 256]>,
    escapes: Vec<u16>,
}
impl LiteralModel {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        reset_vec(&mut self.frequencies, 319, [0; 256])?;
        reset_vec(&mut self.trees, 319, [0; 256])?;
        reset_vec(&mut self.escapes, 319, 1)?;
        self.reset();
        Ok(())
    }
    pub fn reset(&mut self) {
        self.frequencies.fill([0; 256]);
        self.trees.fill([0; 256]);
        self.escapes.fill(1);
        self.escapes[ESCAPE] = 0;
        self.frequencies[ESCAPE].fill(8);
        self.trees[ESCAPE][0] = 2048;
        for i in 1usize..256 {
            self.trees[ESCAPE][i] = i.isolate_lowest_one() as u16 * 8;
        }
    }
    fn total(&self, ctx: usize, previous: Option<u8>) -> u32 {
        u32::from(self.trees[ctx][0])
            - previous.map_or(0, |p| u32::from(self.frequencies[ctx][p as usize]))
    }
    fn prefix(&self, ctx: usize, symbol: usize) -> u32 {
        let mut index = symbol;
        let mut total = 0;
        while index != 0 {
            total += u32::from(self.trees[ctx][index]);
            index -= index.isolate_lowest_one();
        }
        total
    }
    fn add(&mut self, ctx: usize, symbol: usize, delta: u16) {
        self.frequencies[ctx][symbol] = self.frequencies[ctx][symbol].saturating_add(delta);
        let mut index = (symbol + 1) as u8;
        while index != 0 {
            self.trees[ctx][index as usize] = self.trees[ctx][index as usize].saturating_add(delta);
            index = index.wrapping_add(index.isolate_lowest_one());
        }
        self.trees[ctx][0] = self.trees[ctx][0].saturating_add(delta);
    }
    fn rescale(&mut self, ctx: usize) {
        let mut prefix = [0u32; 257];
        for (i, f) in self.frequencies[ctx].iter_mut().enumerate() {
            *f = ((*f as u32 + 1) >> 1) as u16;
            prefix[i + 1] = prefix[i] + u32::from(*f);
        }
        if ctx < ESCAPE {
            self.escapes[ctx] = (self.escapes[ctx] >> 2) + 1;
        }
        self.trees[ctx][0] = prefix[256].min(65535) as u16;
        for i in 1usize..256 {
            self.trees[ctx][i] = (prefix[i] - prefix[i - i.isolate_lowest_one()]).min(65535) as u16;
        }
    }
    pub fn update(&mut self, ctx: usize, symbol: u8) {
        let symbol = symbol as usize;
        if ctx != ESCAPE && self.frequencies[ctx][symbol] == 0 {
            self.escapes[ctx] += 32;
            self.add(ESCAPE, symbol, 16);
            if self.trees[ESCAPE][0] >= 16384 {
                self.rescale(ESCAPE);
            }
        }
        self.add(ctx, symbol, 32);
        if u32::from(self.trees[ctx][0]) + u32::from(self.escapes[ctx]) >= 16384 {
            self.rescale(ctx);
        }
    }
    pub fn encode(
        &self,
        w: &mut RangeEncoder,
        ctx: usize,
        previous: Option<u8>,
        symbol: u8,
    ) -> Result<(), CodecError> {
        let sym = symbol as usize;
        let prev = previous.map(usize::from);
        let direct = self.total(ctx, previous);
        if ctx == ESCAPE {
            let low = self.prefix(ctx, sym)
                - prev
                    .filter(|&p| p < sym)
                    .map_or(0, |p| u32::from(self.frequencies[ctx][p]));
            return w.encode(low, u32::from(self.frequencies[ctx][sym]), direct);
        }
        if direct != 0 {
            let combined = direct + u32::from(self.escapes[ctx]);
            if prev != Some(sym) && self.frequencies[ctx][sym] != 0 {
                let mut low = self.frequencies[ctx][sym + 1..]
                    .iter()
                    .map(|&f| u32::from(f))
                    .sum::<u32>();
                if let Some(p) = prev.filter(|&p| p > sym) {
                    low -= u32::from(self.frequencies[ctx][p]);
                }
                return w.encode(low, u32::from(self.frequencies[ctx][sym]), combined);
            }
            w.encode(direct, combined - direct, combined)?;
        }
        if prev == Some(sym) || self.frequencies[ctx][sym] != 0 {
            return Err(CodecError::InvalidData);
        }
        let mut total = 0;
        let mut above = 0;
        for s in 0..256 {
            let weight = if self.frequencies[ctx][s] == 0 {
                u32::from(self.frequencies[ESCAPE][s])
            } else {
                0
            };
            total += weight;
            if s > sym {
                above += weight;
            }
        }
        if let Some(p) = prev.filter(|&p| self.frequencies[ctx][p] == 0) {
            total -= u32::from(self.frequencies[ESCAPE][p]);
            if p > sym {
                above -= u32::from(self.frequencies[ESCAPE][p]);
            }
        }
        w.encode(above, u32::from(self.frequencies[ESCAPE][sym]), total)
    }
    pub fn decode(
        &self,
        r: &mut RangeDecoder<'_>,
        ctx: usize,
        previous: Option<u8>,
    ) -> Result<u8, CodecError> {
        let prev = previous.map(usize::from);
        let direct = self.total(ctx, previous);
        if ctx == ESCAPE {
            let threshold = r.threshold(direct)?;
            let mut low = 0;
            for s in 0..256 {
                if prev == Some(s) {
                    continue;
                }
                let f = u32::from(self.frequencies[ctx][s]);
                if threshold < low + f {
                    r.remove(low, f)?;
                    return Ok(s as u8);
                }
                low += f;
            }
            return Err(CodecError::InvalidData);
        }
        if direct != 0 {
            let combined = direct + u32::from(self.escapes[ctx]);
            let threshold = r.threshold(combined)?;
            if threshold < direct {
                // The wire ordering descends; the Fenwick search ascends.
                let target = direct - 1 - threshold;
                let mut index = 0usize;
                let mut accumulated = 0;
                let previous_index = prev.unwrap_or(4096);
                let excluded = prev.map_or(0, |p| u32::from(self.frequencies[ctx][p]));
                for bit in [128, 64, 32, 16, 8, 4, 2, 1] {
                    let next = index + bit;
                    let value = accumulated + u32::from(self.trees[ctx][next]);
                    if value - if previous_index < next { excluded } else { 0 } <= target {
                        index = next;
                        accumulated = value;
                    }
                }
                let prefix = accumulated - if previous_index < index { excluded } else { 0 };
                let frequency = u32::from(self.frequencies[ctx][index]);
                if prev == Some(index)
                    || frequency == 0
                    || prefix > target
                    || target >= prefix + frequency
                {
                    return Err(CodecError::InvalidData);
                }
                r.remove(direct - prefix - frequency, frequency)?;
                return Ok(index as u8);
            }
            r.remove(direct, combined - direct)?;
        }
        let mut weights = [0u16; 256];
        let mut blocks = [0u32; 16];
        let mut total = 0;
        for (block, sum) in blocks.iter_mut().enumerate() {
            for j in 0..16 {
                let s = block * 16 + j;
                let weight = if self.frequencies[ctx][s] == 0 {
                    self.frequencies[ESCAPE][s]
                } else {
                    0
                };
                weights[s] = weight;
                *sum += u32::from(weight);
            }
            total += *sum;
        }
        if let Some(p) = prev {
            total -= u32::from(weights[p]);
            blocks[p >> 4] -= u32::from(weights[p]);
            weights[p] = 0;
        }
        let threshold = r.threshold(total)?;
        let mut low = 0;
        for block in (0..16).rev() {
            if threshold >= low + blocks[block] {
                low += blocks[block];
                continue;
            }
            for s in (block * 16..block * 16 + 16).rev() {
                let frequency = u32::from(weights[s]);
                if threshold < low + frequency {
                    r.remove(low, frequency)?;
                    return Ok(s as u8);
                }
                low += frequency;
            }
            break;
        }
        Err(CodecError::InvalidData)
    }
}
