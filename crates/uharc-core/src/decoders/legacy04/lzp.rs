//! Version 0.4 LZP: 330 adaptive contexts, dictionary history and file clocks.
use crate::{
    error::CodecError,
    shared::{probability::novel_weights_fused as novel_weights, rangecoder::RangeDecoder},
};
const LITERAL_SEEDS: [u16; 50] = [
    11, 12, 13, 14, 14, 14, 14, 14, 11, 12, 13, 14, 14, 14, 14, 14, 11, 12, 13, 14, 14, 14, 14, 14,
    6, 7, 8, 9, 9, 9, 9, 9, 6, 7, 8, 9, 9, 9, 9, 9, 6, 7, 8, 9, 9, 9, 9, 9, 49, 79,
];
const NEXT_STATE: [u8; 16] = [6, 0, 6, 0, 6, 1, 6, 2, 6, 3, 6, 3, 7, 4, 7, 5];
const LENGTH_CONTEXT: [usize; 12] = [318, 318, 319, 320, 321, 322, 323, 323, 324, 324, 324, 324];
#[derive(Clone, Copy)]
struct HashEntry {
    position: u32,
    context: u32,
}
impl Default for HashEntry {
    fn default() -> Self {
        Self {
            position: u32::MAX,
            context: u32::MAX,
        }
    }
}
#[derive(Default)]
pub(super) struct Lzp {
    hashes: Vec<HashEntry>,
    lengths: Vec<u8>,
    pairs: Vec<u32>,
    dictionary: Vec<u8>,
    // Suffix totals at each 16-symbol boundary, including the row total at 0.
    frequencies: Vec<[u16; 16]>,
    counts: Vec<[u16; 256]>,
    escapes: Vec<u16>,
    decisions: Vec<[u16; 3]>,
    state: u8,
    position: usize,
    context: u32,
    excluded: Option<usize>,
    matched: Option<usize>,
    run: u32,
    distance: usize,
    threshold: usize,
}
fn resize<T: Default + Clone>(buffer: &mut Vec<T>, size: usize) -> Result<(), CodecError> {
    buffer
        .try_reserve(size.saturating_sub(buffer.len()))
        .map_err(|_| CodecError::AllocationFailed)?;
    buffer.resize_with(size, T::default);
    buffer.fill(T::default());
    Ok(())
}
impl Lzp {
    fn prepare(&mut self, order: u8) -> Result<(), CodecError> {
        resize(&mut self.hashes, 262144)?;
        resize(&mut self.lengths, 262144)?;
        resize(&mut self.pairs, 65536)?;
        self.pairs.fill(u32::MAX);
        resize(&mut self.dictionary, 1usize << (order + 2))?;
        self.frequencies
            .try_reserve(330usize.saturating_sub(self.frequencies.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.frequencies.resize(330, [0; 16]);
        self.counts
            .try_reserve(330usize.saturating_sub(self.counts.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.counts.resize(330, [0; 256]);
        resize(&mut self.escapes, 328)?;
        resize(&mut self.decisions, 50)?;
        self.state = 0;
        self.position = 0;
        self.context = 0;
        self.excluded = None;
        self.matched = None;
        self.run = 0;
        self.distance = 0;
        self.reset_models();
        Ok(())
    }
    fn reset_models(&mut self) {
        self.frequencies[..328].fill([0; 16]);
        self.counts[..328].fill([0; 256]);
        for context in 328..330 {
            self.frequencies[context] = std::array::from_fn(|i| ((256 - 16 * i) * 8) as u16);
            self.counts[context].fill(8);
        }
        self.escapes.fill(1);
        for (e, &seed) in self.decisions.iter_mut().zip(&LITERAL_SEEDS) {
            *e = [0, seed, 99];
        }
        self.threshold = 65536;
    }
    fn rescale(&mut self, context: usize) {
        let row = &mut self.counts[context];
        for count in row.iter_mut() {
            *count = count.wrapping_add(1) >> 1;
        }
        let groups = &mut self.frequencies[context];
        let mut sum = 0u16;
        for group in (0..16).rev() {
            for &count in &row[group * 16..group * 16 + 16] {
                sum = sum.wrapping_add(count);
            }
            groups[group] = sum;
        }
        if context < 328 {
            self.escapes[context] = (self.escapes[context] >> 2) + 1;
        }
    }
    fn add(&mut self, context: usize, symbol: usize, amount: u16) {
        self.counts[context][symbol] = self.counts[context][symbol].wrapping_add(amount);
        for total in &mut self.frequencies[context][..=symbol / 16] {
            *total = total.wrapping_add(amount);
        }
    }
    fn update(&mut self, context: usize, symbol: u8) {
        let fallback = 328 + usize::from(context >= 318);
        let symbol = symbol as usize;
        if self.counts[context][symbol] == 0 {
            self.escapes[context] = self.escapes[context].wrapping_add(32);
            self.add(fallback, symbol, 16);
            if self.frequencies[fallback][0] >= 16384 {
                self.rescale(fallback);
            }
        }
        self.add(context, symbol, 32);
        if u32::from(self.escapes[context]) + u32::from(self.frequencies[context][0]) >= 16384 {
            self.rescale(context);
        }
    }
    fn symbol(&mut self, reader: &mut RangeDecoder<'_>, context: usize) -> Result<u8, CodecError> {
        let excluded = self.excluded.map(|p| self.dictionary[p]);
        let fallback = 328 + usize::from(context >= 318);
        let mut context_index = context;
        let mut total = u32::from(self.frequencies[context][0]);
        if let Some(symbol) = excluded {
            total = total
                .checked_sub(u32::from(self.counts[context][symbol as usize]))
                .ok_or(CodecError::InvalidData)?;
        }
        let threshold;
        if total == 0 {
            context_index = fallback;
            total = u32::from(self.frequencies[fallback][0]);
            if let Some(symbol) = excluded {
                total -= u32::from(self.counts[fallback][symbol as usize]);
            }
            threshold = reader.threshold(total)?;
        } else {
            let escape = u32::from(self.escapes[context]);
            threshold = reader.threshold(total + escape)?;
            if threshold >= total {
                reader.remove(total, escape)?;
                let (weights, total, _) = novel_weights(
                    &self.counts[context],
                    &self.counts[fallback],
                    excluded.as_slice(),
                );
                let threshold = reader.threshold(total)?;
                let mut low = 0;
                for symbol in (0..256).rev() {
                    let frequency = u32::from(weights[symbol]);
                    if threshold < low + frequency {
                        reader.remove(low, frequency)?;
                        return Ok(symbol as u8);
                    }
                    low += frequency;
                }
                return Err(CodecError::InvalidData);
            }
        }
        // The bitstream orders symbols from 255 down. Find the last suffix
        // containing the threshold, then search only its 16 symbol counts.
        let groups = &self.frequencies[context_index];
        let row = &self.counts[context_index];
        let mut group = 0usize;
        let mut high = total;
        for step in [8, 4, 2, 1] {
            let next = group + step;
            let excluded_mass = if excluded.is_some_and(|b| b as usize >= next * 16) {
                u32::from(row[excluded.unwrap() as usize])
            } else {
                0
            };
            let mass = u32::from(groups[next])
                .checked_sub(excluded_mass)
                .ok_or(CodecError::InvalidData)?;
            if threshold < mass {
                group = next;
                high = mass;
            }
        }
        for (symbol, &count) in row.iter().enumerate().skip(group * 16).take(16) {
            let frequency = if excluded == Some(symbol as u8) {
                0
            } else {
                u32::from(count)
            };
            let low = high.checked_sub(frequency).ok_or(CodecError::InvalidData)?;
            if threshold >= low {
                reader.remove(low, frequency)?;
                return Ok(symbol as u8);
            }
            high = low;
        }
        Err(CodecError::InvalidData)
    }
    fn update_decision(&mut self, index: usize, bit: bool) -> Result<(), CodecError> {
        let e = self
            .decisions
            .get_mut(index)
            .ok_or(CodecError::InvalidData)?;
        if !bit {
            e[1] = e[1].wrapping_add(64);
        }
        e[2] = e[2].wrapping_add(64);
        if e[2] >= 16384 {
            let a = u32::from(e[0]);
            let b = u32::from(e[1]);
            let c = u32::from(e[2]);
            e[1] = (a + (b - a).div_ceil(2)) as u16;
            e[2] = (u32::from(e[1]) + (c - b).div_ceil(2)) as u16;
        }
        self.state = NEXT_STATE[2 * self.state as usize + usize::from(bit)];
        Ok(())
    }
    fn decision(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        index: usize,
    ) -> Result<bool, CodecError> {
        let e = *self.decisions.get(index).ok_or(CodecError::InvalidData)?;
        let bit = reader.binary(u32::from(e[1]), u32::from(e[2]))?;
        self.update_decision(index, bit)?;
        Ok(bit)
    }
    fn emit(&mut self, byte: u8, output: &mut [u8], written: &mut usize) {
        if let Some(out) = output.get_mut(*written) {
            *out = !byte;
        }
        *written += 1;
        self.context = (self.context << 8) | u32::from(byte);
        self.dictionary[self.position] = byte;
        self.position = (self.position + 1) & (self.dictionary.len() - 1);
    }
    fn literal(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<(), CodecError> {
        let low = self.context as u8;
        let high = (self.context >> 8) as u8;
        let order = |b: u8| !((133..=158).contains(&b) || (165..=190).contains(&b));
        let context = match self.context & 65535 {
            65535 => 314,
            0xd1df => 315,
            0xd3df => 316,
            _ if low == 0xdf => {
                if order(high) {
                    317
                } else {
                    223
                }
            }
            _ if !order(low) && order(high) => low as usize + 123,
            _ => low as usize,
        };
        let byte = self.symbol(reader, context)?;
        self.update(context, byte);
        self.excluded = None;
        if let Some(position) = self.matched
            && self.dictionary[position] == byte
        {
            self.excluded = Some((position + 1) & (self.dictionary.len() - 1));
        }
        self.emit(byte, output, written);
        Ok(())
    }
    fn try_match(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<bool, CodecError> {
        let mask = self.dictionary.len() - 1;
        let position = self.position;
        let hash = ((self.context ^ (self.context >> 13)) & 0x3ffff) as usize;
        let entry = self.hashes[hash];
        let mut candidate = entry.position as usize;
        let mut decision = 0usize;
        self.matched = None;
        if self.run != 0 {
            candidate = position.wrapping_sub(self.distance) & mask;
            decision = 48 + usize::from(self.run > 2);
        }
        if decision == 0 {
            if entry.position == u32::MAX || entry.context != self.context {
                candidate = position.wrapping_sub(self.distance) & mask;
                if candidate.wrapping_sub(position) & mask >= 260 {
                    let start = candidate.wrapping_sub(4) & mask;
                    let bytes = std::array::from_fn(|i| self.dictionary[(start + i) & mask]);
                    let previous = u32::from_be_bytes(bytes);
                    if [0xffff, 0xffff00ff, 0xffffff00]
                        .iter()
                        .any(|&m| previous & m == self.context & m)
                    {
                        decision = 9;
                    }
                }
                if decision == 0 {
                    let pair = self.pairs[(self.context & 65535) as usize];
                    if pair != u32::MAX {
                        candidate = pair as usize;
                        decision = 17;
                    }
                }
            } else {
                decision = 1;
            }
        }
        self.hashes[hash] = HashEntry {
            position: position as u32,
            context: self.context,
        };
        self.pairs[(self.context & 65535) as usize] = position as u32;
        if decision == 0 || candidate.wrapping_sub(position) & mask < 256 {
            self.run = 0;
            return Ok(false);
        }
        if self.run == 0 {
            decision = if self.lengths[hash] != 0 {
                decision + self.state as usize - 1
            } else {
                decision + self.state as usize + 23
            };
        }
        let candidate = candidate & mask;
        if self
            .excluded
            .is_some_and(|p| self.dictionary[p] == self.dictionary[candidate])
        {
            self.update_decision(decision, true)?;
            self.run = 0;
            return Ok(false);
        }
        self.matched = Some(candidate);
        if self.decision(reader, decision)? {
            self.lengths[hash] = 0;
            self.run = 0;
            return Ok(false);
        }
        let length_context = if self.run != 0 {
            326 + usize::from(self.run > 2)
        } else {
            LENGTH_CONTEXT
                .get(self.lengths[hash] as usize)
                .copied()
                .unwrap_or(325)
        };
        self.excluded = None;
        let length = self.symbol(reader, length_context)?;
        self.update(length_context, length);
        self.lengths[hash] = length;
        self.distance = position.wrapping_sub(candidate) & mask;
        if length != 255 {
            self.excluded = Some((candidate + length as usize) & mask);
            self.run = 0;
        } else {
            self.excluded = None;
            self.run = self.run.wrapping_add(1);
        }
        let length = if length == 0 { 256 } else { length as usize };
        for i in 0..length {
            let byte = self.dictionary[(candidate + i) & mask];
            self.emit(byte, output, written);
        }
        Ok(true)
    }
    pub fn decode(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        order: u8,
        ends: &[u32],
    ) -> Result<(), CodecError> {
        if output.is_empty() {
            return Ok(());
        }
        self.prepare(order)?;
        let mut reader = RangeDecoder::new(input)?;
        let mut written = 0;
        let mut member = 0;
        while written < output.len() {
            if !self.try_match(&mut reader, output, &mut written)? {
                self.literal(&mut reader, output, &mut written)?;
            }
            while member + 1 < ends.len() && written > ends[member] as usize {
                let boundary = ends[member] as usize;
                member += 1;
                if boundary > self.threshold {
                    self.reset_models();
                    self.threshold = written + 65536;
                }
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests;
