//! Legacy PPM literal intervals, exclusions and code-length prices.
use super::{frequencies::Frequencies, tables::PRICE};
use crate::{
    error::CodecError,
    shared::{probability::novel_weights, rangecoder::RangeDecoder},
};

pub(super) fn price(frequency: u32, total: u32) -> Result<u32, CodecError> {
    if total == 0 || frequency > total {
        return Err(CodecError::InvalidData);
    }
    let key = (frequency << 14) / total;
    if key == 16384 {
        return Ok(0);
    }
    Ok(u32::from(
        *PRICE.get(key as usize).ok_or(CodecError::InvalidData)?,
    ))
}
impl Frequencies {
    fn total_excluding(&self, context: usize, excluded: &[u8]) -> u32 {
        let plane = &self.planes[context];
        excluded
            .iter()
            .fold(u32::from(plane.cumulative[0]), |sum, &symbol| {
                sum.wrapping_sub(u32::from(plane.counts[symbol as usize])) & 65535
            })
    }
    pub fn decode_symbol(
        &self,
        reader: &mut RangeDecoder<'_>,
        context: usize,
        fallback: usize,
        excluded: &[u8],
    ) -> Result<(u8, u32), CodecError> {
        if context >= 0x2ff || fallback >= self.planes.len() || excluded.len() > 255 {
            return Err(CodecError::InvalidData);
        }
        let mut row = context;
        let mut total = self.total_excluding(row, excluded);
        let interval;
        let threshold;
        if total == 0 {
            row = fallback;
            total = self.total_excluding(row, excluded);
            interval = total;
            threshold = reader.threshold(interval)?;
        } else {
            let escape = u32::from(self.planes[row].escape);
            interval = total + escape;
            threshold = reader.threshold(interval)?;
            if threshold >= total {
                let first = price(escape, interval)?;
                reader.remove(total, escape)?;
                let (weights, eligible, sum) = novel_weights(
                    &self.planes[row].counts,
                    &self.planes[fallback].counts,
                    excluded,
                );
                let total = u32::from(self.planes[fallback].cumulative[0])
                    .wrapping_sub(sum.wrapping_sub(eligible));
                let point = reader.threshold(total)?;
                let mut cumulative = 0u32;
                for symbol in (0..256).rev() {
                    let frequency = u32::from(weights[symbol]);
                    if point < cumulative + frequency {
                        reader.remove(cumulative, frequency)?;
                        return Ok((symbol as u8, first + price(frequency, total)?));
                    }
                    cumulative += frequency;
                }
                return Err(CodecError::InvalidData);
            }
        }
        let plane = &self.planes[row];
        let mut remaining = total
            .checked_sub(threshold)
            .ok_or(CodecError::InvalidData)?;
        let mut symbol = 0usize;
        let mut consumed = [false; 256];
        for shift in (0..8).rev() {
            let next = symbol + (1 << shift);
            let removed: u32 = excluded
                .iter()
                .enumerate()
                .filter(|&(i, &s)| !consumed[i] && next > s as usize)
                .map(|(_, &s)| u32::from(plane.counts[s as usize]))
                .sum();
            let mass = u32::from(plane.cumulative[next])
                .checked_sub(removed)
                .ok_or(CodecError::InvalidData)?;
            if remaining > mass {
                symbol = next;
                remaining -= mass;
                for (i, &s) in excluded.iter().enumerate() {
                    if next > s as usize {
                        consumed[i] = true;
                    }
                }
            }
        }
        let frequency = u32::from(plane.counts[symbol]);
        let low = (threshold + remaining)
            .checked_sub(frequency)
            .ok_or(CodecError::InvalidData)?;
        reader.remove(low, frequency)?;
        Ok((symbol as u8, price(frequency, interval)?))
    }
    pub fn symbol_price(
        &self,
        mut context: usize,
        fallback: usize,
        symbol: u8,
        excluded: &[u8],
    ) -> Result<u32, CodecError> {
        if context >= self.planes.len() || fallback >= self.planes.len() {
            return Err(CodecError::InvalidData);
        }
        let mut result = 0;
        let mut overlap = None;
        if self.planes[context].counts[symbol as usize] == 0 {
            let total = self.total_excluding(context, excluded);
            if total != 0 {
                let escape = u32::from(self.planes[context].escape);
                result += price(escape, escape + total)?;
                overlap = Some(context);
            }
            context = fallback;
        }
        let frequency = u32::from(self.planes[context].counts[symbol as usize]);
        let total = if context < 0x2ff {
            self.total_excluding(context, excluded)
                .wrapping_add(u32::from(self.planes[context].escape))
                & 65535
        } else if let Some(previous) = overlap {
            let (_, eligible, sum) = novel_weights(
                &self.planes[previous].counts,
                &self.planes[context].counts,
                excluded,
            );
            u32::from(self.planes[context].cumulative[0]).wrapping_sub(sum.wrapping_sub(eligible))
                & 65535
        } else {
            self.total_excluding(context, excluded)
        };
        result += price(frequency, total)?;
        Ok(result)
    }
}

/// A pair of adaptive byte counters. Its first interval means `true`.
#[derive(Clone, Copy)]
pub(super) struct BinaryCounts(pub [u8; 2]);
impl BinaryCounts {
    pub fn update(&mut self, first: bool) {
        let at = usize::from(!first);
        self.0[at] = self.0[at].wrapping_add(1);
        if self.0.iter().any(|&v| v >= 254) {
            self.0 = self.0.map(|v| ((u16::from(v) + 1) >> 1) as u8);
        }
    }
    pub fn scaled_step(&self, step: u32) -> Result<u8, CodecError> {
        if self.0[0] == 0 {
            return Err(CodecError::InvalidData);
        }
        Ok(((u32::from(self.0[1]) * step / u32::from(self.0[0])).max(1) + step).min(255) as u8)
    }
    pub fn decode(&mut self, reader: &mut RangeDecoder<'_>) -> Result<bool, CodecError> {
        let split = u32::from(self.0[0]);
        let total = split + u32::from(self.0[1]);
        let first = reader.threshold(total)? < split;
        reader.remove(
            if first { 0 } else { split },
            if first { split } else { total - split },
        )?;
        self.update(first);
        Ok(first)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn intervals_exclusions_prices_and_consumption_match_independent_c() {
        let mut seed = 0x74391bu32;
        let mut input = [0; 4096];
        for byte in &mut input {
            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
            *byte = (seed >> 24) as u8;
        }
        input[0] = 0;
        let mut model = Frequencies::default();
        let mut reader = RangeDecoder::new(&input).unwrap();
        for line in
            include_str!("../../../../../../tests/fixtures/rust-native/legacy04/ppm-coding.tsv")
                .lines()
        {
            let f: Vec<u32> = line.split('\t').map(|s| s.parse().unwrap()).collect();
            let (context, fallback, warmup, step) = (f[0] as usize, f[1] as usize, f[2], f[3]);
            if step == 0 {
                model.prepare().unwrap();
                let mut seed = 0x539df2u32;
                for n in 0..warmup {
                    seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                    let symbol = if n % 4 == 0 { seed >> 24 } else { n % 13 } as u8;
                    model.update(context, fallback, symbol).unwrap();
                }
                reader = RangeDecoder::new(&input).unwrap();
            }
            let excluded = &[146, 157, 142, 139][..(step % 5) as usize];
            let (symbol, price) = model
                .decode_symbol(&mut reader, context, fallback, excluded)
                .unwrap_or_else(|e| {
                    panic!("context {context}, warmup {warmup}, step {step}: {e:?}")
                });
            let estimated = model
                .symbol_price(context, fallback, symbol, excluded)
                .unwrap();
            assert_eq!(
                (
                    u32::from(symbol),
                    price,
                    estimated,
                    reader.position() as u32
                ),
                (f[4], f[5], f[6], f[7]),
                "context {context}, warmup {warmup}, step {step}"
            );
            model.update(context, fallback, symbol).unwrap();
        }
    }
}
