//! Owned legacy PPM state and block boundaries.
use super::{
    coding::BinaryCounts,
    frequencies::Frequencies,
    history::History,
    length::Lengths,
    orders::Orders,
    prices::Prices,
    records::{Lists, LongRecord, ShortRecord},
    tables::*,
    text::TextOutput,
};
use crate::{error::CodecError, shared::rangecoder::RangeDecoder};
#[derive(Clone, Copy)]
pub(super) struct MatchHead {
    pub position: u32,
    pub key: u32,
}
pub(in crate::decoders::legacy04) struct Ppm {
    pub(super) dictionary: Vec<u8>,
    pub(super) cursor: usize,
    pub(super) history: History,
    pub(super) lists: Lists,
    pub(super) orders: Orders,
    pub(super) frequencies: Frequencies,
    pub(super) lengths: Lengths,
    pub(super) prices: Prices,
    pub(super) text: TextOutput,
    pub(super) shallow: Vec<MatchHead>,
    pub(super) deep: Vec<[u32; 2]>,
    pub(super) last_length: Vec<u8>,
    pub(super) match_streak: u32,
    pub(super) match_distance: u32,
    pub(super) excluded_position: Option<usize>,
    pub(super) trigger: u32,
    pub(super) literal_limit: u32,
    pub(super) escape_limit: u32,
    pub(super) boundary: u32,
    pub(super) boundary_member: usize,
    pub(super) special_distance: u8,
    pub(super) small_ranks: [u32; 265],
    pub(super) large_ranks: [u32; 391],
    pub(super) small_rank: usize,
    pub(super) large_rank: usize,
    pub(super) rank_step: u32,
    pub(super) order_uses: u32,
    pub(super) long_pairs: [BinaryCounts; 1024],
    pub(super) long_single: [BinaryCounts; 512],
    pub(super) short_pairs: [BinaryCounts; 16],
    pub(super) short_single: [BinaryCounts; 4],
}
impl Default for Ppm {
    fn default() -> Self {
        Self {
            dictionary: Vec::new(),
            cursor: 0,
            history: History::default(),
            lists: Lists::default(),
            orders: Orders::default(),
            frequencies: Frequencies::default(),
            lengths: Lengths::default(),
            prices: Prices::default(),
            text: TextOutput::default(),
            shallow: Vec::new(),
            deep: Vec::new(),
            last_length: Vec::new(),
            match_streak: 0,
            match_distance: u32::MAX,
            excluded_position: None,
            trigger: u32::MAX,
            literal_limit: 0,
            escape_limit: u32::MAX,
            boundary: 0,
            boundary_member: 0,
            special_distance: 0,
            small_ranks: [0; 265],
            large_ranks: [0; 391],
            small_rank: 0,
            large_rank: 0,
            rank_step: 511,
            order_uses: 0,
            long_pairs: [BinaryCounts([1, 1]); 1024],
            long_single: [BinaryCounts([1, 1]); 512],
            short_pairs: [BinaryCounts([1, 1]); 16],
            short_single: [BinaryCounts([1, 1]); 4],
        }
    }
}
fn reset<T: Clone>(array: &mut Vec<T>, count: usize, value: T) -> Result<(), CodecError> {
    array
        .try_reserve(count.saturating_sub(array.len()))
        .map_err(|_| CodecError::AllocationFailed)?;
    array.resize(count, value.clone());
    array.fill(value);
    Ok(())
}
impl Ppm {
    pub(super) fn prepare(&mut self, order: u8, flags: u8, ends: &[u32]) -> Result<(), CodecError> {
        if !(24..=39).contains(&order) {
            return Err(CodecError::UnsupportedOrder(order));
        }
        reset(&mut self.dictionary, 1 << (order - 14), 0)?;
        reset(
            &mut self.shallow,
            0x40000,
            MatchHead {
                position: u32::MAX,
                key: u32::MAX,
            },
        )?;
        reset(&mut self.deep, 0x40000, [u32::MAX; 2])?;
        reset(&mut self.last_length, 0x40000, 0)?;
        self.lists.prepare()?;
        self.orders.prepare()?;
        self.frequencies.prepare()?;
        self.history = History::default();
        self.lengths = Lengths::default();
        self.prices = Prices::default();
        self.text = TextOutput::default();
        self.cursor = 0;
        self.match_streak = 0;
        self.match_distance = u32::MAX;
        self.excluded_position = None;
        self.trigger = u32::MAX;
        self.literal_limit = 0;
        self.escape_limit = u32::MAX;
        self.special_distance = 0;
        self.boundary = 0;
        self.boundary_member = 0;
        if flags & 0x40 != 0 && !ends.is_empty() {
            let mut previous = 0;
            for &end in ends {
                if end - previous == 0xfb670 {
                    break;
                }
                previous = end;
            }
            self.escape_limit = previous;
            self.special_distance = if previous == 0 { 10 } else { 0 };
        }
        Ok(())
    }
    pub(super) fn header(&mut self, reader: &mut RangeDecoder<'_>) -> Result<(), CodecError> {
        self.history.raw = reader.uniform(2)? != 0;
        if !self.history.raw {
            let mut shift = 0;
            loop {
                let value = reader.uniform(2048)?;
                if shift > 22 || shift == 22 && value > 1023 {
                    return Err(CodecError::InvalidData);
                }
                self.literal_limit |= value << shift;
                if reader.uniform(2)? == 0 {
                    break;
                }
                shift += 11;
            }
            self.trigger = self.literal_limit;
        }
        Ok(())
    }
    pub(super) fn block(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        ends: &[u32],
        size: usize,
        written: usize,
    ) -> Result<(), CodecError> {
        self.orders.prepare()?;
        self.frequencies.reset_block();
        self.lengths.reset_block();
        self.lists.rescale_short();
        self.lists.short_misses = 0;
        self.order_uses = 0;
        self.small_rank = 0;
        self.large_rank = 0;
        self.small_ranks.fill(0);
        self.large_ranks.fill(0);
        self.rank_step = 511;
        self.history.reset_block();
        self.prices = Prices::default();
        self.long_pairs.fill(BinaryCounts([1, 1]));
        self.long_single.fill(BinaryCounts([1, 1]));
        self.short_pairs.fill(BinaryCounts([1, 1]));
        self.short_single.fill(BinaryCounts([1, 1]));
        for bank in 0..8 {
            for k in 0..11 {
                for j in 0..8 {
                    let pair = &mut self.long_pairs[bank * 128 + k * 8 + j].0;
                    if j < k {
                        pair[0] += T4150D0[k - j];
                    } else if j > k {
                        pair[1] += (T4150D0[j - k] >> 1) + 1;
                    }
                }
            }
        }
        for row in self.long_single.as_chunks_mut::<4>().0.iter_mut().take(64) {
            row[1].0[0] += 2;
            row[2].0[0] += 5;
            row[3].0[0] += 8;
        }
        for row in self.long_single[256..].as_chunks_mut::<4>().0 {
            for (pair, add) in row.iter_mut().zip([13, 23, 39, 63]) {
                pair.0[0] += add;
            }
        }
        for (index, lane, add) in [
            (2, 1, 2),
            (3, 1, 4),
            (8, 0, 2),
            (13, 0, 2),
            (7, 1, 2),
            (12, 0, 4),
        ] {
            self.short_pairs[index].0[lane] += add;
        }
        for (index, add) in [(1, 2), (2, 5), (3, 8)] {
            self.short_single[index].0[0] += add;
        }
        if ends.is_empty() {
            self.boundary = size as u32;
        } else {
            let sum = self
                .boundary
                .saturating_add(if self.history.raw { 0x10000 } else { 0x40000 })
                .min(size as u32);
            while sum
                > *ends
                    .get(self.boundary_member)
                    .ok_or(CodecError::InvalidData)?
            {
                self.boundary_member += 1;
                let end = *ends
                    .get(self.boundary_member)
                    .ok_or(CodecError::InvalidData)?;
                if end >= self.trigger || end >= self.escape_limit {
                    break;
                }
            }
            self.boundary = ends[self.boundary_member];
        }
        if self.boundary_member != 0 {
            let previous_end = ends[self.boundary_member - 1];
            let current_size = self.boundary - previous_end;
            let previous_size = previous_end
                - if self.boundary_member > 1 {
                    ends[self.boundary_member - 2]
                } else {
                    0
                };
            if matches!(
                (previous_size, current_size),
                (0x75a45, 0x68302) | (0x8f4d0, 0x2d9a22)
            ) {
                self.lists.long[..0x8000].fill(LongRecord::default());
            }
            if matches!(
                (previous_size, current_size),
                (0x17e5f8, 0x2cc640) | (0x2cc640, 0x6af80)
            ) {
                self.lists.rescale_long();
                self.lists.rescale_short();
            }
            if matches!(
                (previous_size, current_size),
                (0x388dc2, 0x16dd2e) | (0x7d4c0, 0x3c41e)
            ) || previous_size != 0xfb670
                && current_size == 0xfb670
                && written as u32 >= self.escape_limit
            {
                self.lists.long[..0x8000].fill(LongRecord::default());
                self.lists.short.fill(ShortRecord::default());
                if written as u32 >= self.escape_limit {
                    self.special_distance = 10;
                }
            }
        }
        self.history.select_group(reader.uniform(10)? as u8)
    }
    pub(super) fn emit(
        &mut self,
        symbol: u8,
        observe: bool,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<(), CodecError> {
        self.text.emit(
            symbol,
            output,
            written,
            self.literal_limit,
            self.escape_limit,
        )?;
        self.history
            .update(symbol, observe, &self.dictionary, self.cursor)?;
        self.dictionary[self.cursor] = symbol;
        self.cursor = (self.cursor + 1) & (self.dictionary.len() - 1);
        Ok(())
    }
}
