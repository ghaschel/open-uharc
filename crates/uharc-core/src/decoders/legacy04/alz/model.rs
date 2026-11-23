//! Legacy ALZ symbol frequencies, exclusion, price accounting and token decisions.
use super::tables::PRICE;
use crate::{
    error::CodecError,
    shared::{probability::novel_weights, rangecoder::RangeDecoder},
};
#[derive(Default)]
pub(super) struct LiteralModel {
    pub counts: Vec<[u16; 256]>,
    trees: Vec<[u16; 256]>,
    pub escapes: Vec<u16>,
    pub excluded: Option<u8>,
    pub fallback: usize,
    pub price: u32,
}
impl LiteralModel {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        for buffer in [&mut self.counts, &mut self.trees] {
            buffer
                .try_reserve(1041usize.saturating_sub(buffer.len()))
                .map_err(|_| CodecError::AllocationFailed)?;
            buffer.resize(1041, [0; 256]);
            buffer.fill([0; 256]);
        }
        self.escapes
            .try_reserve(1027usize.saturating_sub(self.escapes.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.escapes.resize(1027, 1);
        self.escapes.fill(1);
        for context in 1027..1041 {
            self.counts[context].fill(8);
            self.rebuild(context);
        }
        self.excluded = None;
        self.fallback = 0;
        self.price = 0;
        Ok(())
    }
    fn rebuild(&mut self, context: usize) {
        let row = &self.counts[context];
        let tree = &mut self.trees[context];
        tree[0] = row.iter().copied().fold(0u16, u16::wrapping_add);
        tree[1..].copy_from_slice(&row[..255]);
        for i in 1usize..256 {
            let next = i + i.isolate_lowest_one();
            if next < 256 {
                tree[next] = tree[next].wrapping_add(tree[i]);
            }
        }
    }
    pub fn rescale(&mut self, context: usize) {
        for count in &mut self.counts[context] {
            *count = ((u32::from(*count) + 1) >> 1) as u16;
        }
        self.rebuild(context);
        if context < 1027 {
            self.escapes[context] = (self.escapes[context] >> 2) + 1;
        }
    }
    pub fn block_reset(&mut self) {
        self.counts[..769].fill([0; 256]);
        self.trees[..769].fill([0; 256]);
        self.escapes[..769].fill(1);
        for context in 769..1041 {
            self.rescale(context);
        }
    }
    fn add(&mut self, context: usize, symbol: usize, amount: u16) {
        self.counts[context][symbol] = self.counts[context][symbol].wrapping_add(amount);
        let tree = &mut self.trees[context];
        tree[0] = tree[0].wrapping_add(amount);
        let mut index = (symbol + 1) & 255;
        while index != 0 {
            tree[index] = tree[index].wrapping_add(amount);
            index = (index + index.isolate_lowest_one()) & 255;
        }
    }
    pub fn update(&mut self, context: usize, symbol: u8) -> Result<(), CodecError> {
        if context >= 1027 || self.fallback >= 1041 {
            return Err(CodecError::InvalidData);
        }
        let increment = if context >= 1017 {
            44
        } else if context >= 1009 {
            10
        } else {
            33
        };
        if self.counts[context][symbol as usize] == 0 {
            let escape = if (993..=1016).contains(&context) {
                8
            } else if context == 768 {
                6
            } else {
                15
            };
            self.escapes[context] = self.escapes[context].wrapping_add(increment);
            self.add(self.fallback, symbol as usize, escape);
            if self.trees[self.fallback][0] >= 16384 {
                self.rescale(self.fallback);
            }
        }
        if context != 768 {
            self.add(context, symbol as usize, increment);
            if u32::from(self.escapes[context]) + u32::from(self.trees[context][0]) >= 16384 {
                self.rescale(context);
            }
        }
        Ok(())
    }
    fn record_price(
        &mut self,
        frequency: u32,
        total: u32,
        clamped: bool,
    ) -> Result<(), CodecError> {
        if total == 0 {
            return Err(CodecError::InvalidData);
        }
        let index = (frequency << 14) / total;
        let index = if clamped {
            index.min(16383)
        } else {
            index & 16383
        };
        self.price = self.price.wrapping_add(u32::from(PRICE[index as usize]));
        Ok(())
    }
    fn total(&self, context: usize) -> Result<u32, CodecError> {
        let row = self.counts.get(context).ok_or(CodecError::InvalidData)?;
        let total = u32::from(self.trees[context][0]);
        total
            .checked_sub(
                self.excluded
                    .map_or(0, |symbol| u32::from(row[symbol as usize])),
            )
            .ok_or(CodecError::InvalidData)
    }
    pub fn symbol(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        context: usize,
    ) -> Result<u8, CodecError> {
        if context >= 1027 || self.fallback >= 1041 {
            return Err(CodecError::InvalidData);
        }
        let mut row = context;
        let mut total = self.total(context)?;
        let threshold;
        let interval_total;
        if total == 0 {
            row = self.fallback;
            total = self.total(row)?;
            interval_total = total;
            threshold = reader.threshold(total)?;
        } else {
            let escape = u32::from(self.escapes[context]);
            interval_total = total + escape;
            threshold = reader.threshold(interval_total)?;
            if threshold >= total {
                self.record_price(escape, interval_total, true)?;
                reader.remove(total, escape)?;
                let (weights, total, _) = novel_weights(
                    &self.counts[context],
                    &self.counts[self.fallback],
                    self.excluded.as_slice(),
                );
                let threshold = reader.threshold(total)?;
                let mut low = 0;
                for symbol in (0..256).rev() {
                    let frequency = u32::from(weights[symbol]);
                    if threshold < low + frequency {
                        self.record_price(frequency, total, true)?;
                        reader.remove(low, frequency)?;
                        return Ok(symbol as u8);
                    }
                    low += frequency;
                }
                return Err(CodecError::InvalidData);
            }
        }
        let mut remaining = total - threshold;
        let mut symbol = 0usize;
        let mut exclusion = self.excluded;
        for shift in (0..8).rev() {
            let next = symbol + (1 << shift);
            let excluded = exclusion
                .filter(|&b| next > b as usize)
                .map_or(0, |b| u32::from(self.counts[row][b as usize]));
            let mass = u32::from(self.trees[row][next])
                .checked_sub(excluded)
                .ok_or(CodecError::InvalidData)?;
            if remaining > mass {
                symbol = next;
                remaining -= mass;
                if excluded != 0 {
                    exclusion = None;
                }
            }
        }
        let frequency = u32::from(self.counts[row][symbol]);
        let low = (threshold + remaining)
            .checked_sub(frequency)
            .ok_or(CodecError::InvalidData)?;
        self.record_price(frequency, interval_total, true)?;
        reader.remove(low, frequency)?;
        Ok(symbol as u8)
    }
    pub fn accumulate_price(&mut self, mut context: usize, symbol: u8) -> Result<(), CodecError> {
        if context >= 1041 || self.fallback >= 1041 {
            return Err(CodecError::InvalidData);
        }
        let mut frequency = u32::from(self.counts[context][symbol as usize]);
        let mut overlap = None;
        if frequency == 0 {
            let total = self.total(context)?;
            if total != 0 {
                let escape = u32::from(*self.escapes.get(context).ok_or(CodecError::InvalidData)?);
                self.record_price(escape, total + escape, false)?;
                overlap = Some(context);
            }
            context = self.fallback;
            frequency = u32::from(self.counts[context][symbol as usize]);
        }
        let total = if context < 1027 {
            self.total(context)? + u32::from(self.escapes[context])
        } else if let Some(overlap) = overlap {
            novel_weights(
                &self.counts[overlap],
                &self.counts[context],
                self.excluded.as_slice(),
            )
            .1
        } else {
            self.total(context)?
        };
        if total != 0 {
            self.record_price(frequency, total, false)?;
        }
        Ok(())
    }
}
pub(super) fn rescale_decision(row: &mut [u16; 6]) {
    let old = *row;
    for i in 2..6 {
        row[i] =
            row[i - 1].wrapping_add(((u32::from(old[i]) - u32::from(old[i - 1]) + 1) >> 1) as u16);
    }
}
