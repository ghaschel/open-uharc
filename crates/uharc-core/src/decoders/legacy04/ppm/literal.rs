//! Long-list, short-list, indexed-order and frequency-plane literal cascade.
use super::{coding::BinaryCounts, model::Ppm, orders::OrderContext, prices::blend, tables::*};
use crate::{error::CodecError, shared::rangecoder::RangeDecoder};
#[derive(Default)]
pub(super) struct Excluded {
    bytes: [u8; 32],
    len: usize,
}
impl Excluded {
    pub fn push(&mut self, symbol: u8) -> Result<(), CodecError> {
        *self
            .bytes
            .get_mut(self.len)
            .ok_or(CodecError::InvalidData)? = symbol;
        self.len += 1;
        Ok(())
    }
    pub fn as_slice(&self) -> &[u8] {
        &self.bytes[..self.len]
    }
    fn transform(&mut self, prediction: u8, negative: bool, restore: bool) {
        for symbol in &mut self.bytes[..self.len] {
            *symbol = if negative {
                prediction.wrapping_sub(*symbol)
            } else if restore {
                symbol.wrapping_add(prediction)
            } else {
                symbol.wrapping_sub(prediction)
            };
        }
    }
}
fn list_interval<const N: usize>(
    reader: &mut RangeDecoder<'_>,
    counts: &[u8; N],
    symbols: &[u8; N],
    total: u32,
    excluded: &mut Excluded,
) -> Result<Option<usize>, CodecError> {
    let point = reader.threshold(total)?;
    let mut cumulative = 0;
    for i in 0..N {
        let count = u32::from(counts[i]);
        if count == 0 {
            break;
        }
        if excluded.as_slice().contains(&symbols[i]) {
            continue;
        }
        if point < cumulative + count {
            reader.remove(cumulative, count)?;
            return Ok(Some(i));
        }
        cumulative += count;
        excluded.push(symbols[i])?;
    }
    reader.remove(
        cumulative,
        total
            .checked_sub(cumulative)
            .ok_or(CodecError::InvalidData)?,
    )?;
    Ok(None)
}
impl Ppm {
    fn long_literal(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        excluded: &mut Excluded,
        priced: bool,
        skip: bool,
    ) -> Result<Option<u8>, CodecError> {
        if self.lists.long_index >= 0x40000 {
            return Ok(None);
        }
        let record = self.lists.long[self.lists.long_index];
        let short = self.lists.short[self.lists.short_index];
        self.lists.long_total =
            u32::from(record.escape) + record.counts.iter().map(|&v| u32::from(v)).sum::<u32>();
        if self.order_uses == 0
            && self.lists.confidence <= self.lists.observations
            && self.history.best_distance > 1
            && self.small_ranks[self.small_rank] > 1022
            && self.large_ranks[self.large_rank] > 0
        {
            return Ok(None);
        }
        if record.confidence & 63 < 8 && short.escape != 0 {
            let small = (992 - u32::from(record.confidence & 63) * 32) * u32::from(short.counts[0])
                / u32::from(short.total);
            let long = (u32::from(record.counts[0]) << 10) / self.lists.long_total;
            if small > long {
                return Ok(None);
            }
        }
        self.lists.used_long = true;
        let removed: u32 = record
            .counts
            .iter()
            .zip(&record.symbols)
            .filter(|(_, s)| excluded.as_slice().contains(s))
            .map(|(&count, _)| u32::from(count))
            .sum();
        self.lists.long_remaining = self
            .lists
            .long_total
            .checked_sub(removed)
            .ok_or(CodecError::InvalidData)?;
        if self.lists.long_remaining <= u32::from(record.escape) {
            return Ok(None);
        }
        self.lists.priced_long = priced;
        self.lists.used_long = !skip;
        if skip {
            return Ok(None);
        }
        let key = self.lists.key;
        let single =
            record.escape == 1 && u32::from_le_bytes(record.counts[..4].try_into().unwrap()) < 80;
        let cursor = if single {
            let extra = if self.history.raw {
                (key >> 11) as usize & 12
            } else {
                ((T436B8A[key as u8 as usize] as usize) << 3)
                    + ((T436B8A[(key >> 8) as u8 as usize] as usize) << 2)
            };
            let pair = T433E8C[record.counts[0] as usize] as usize + (key as usize & 240) + extra;
            if self
                .long_single
                .get_mut(pair)
                .ok_or(CodecError::InvalidData)?
                .decode(reader)?
            {
                Some(0)
            } else {
                excluded.push(record.symbols[0])?;
                None
            }
        } else {
            let mut total = self.lists.long_remaining;
            let mut pair_index = None;
            let mass = total - u32::from(record.escape);
            if record.escape < 32 && mass < 128 {
                let extra = if self.history.raw {
                    (key as usize & 192) * 2
                } else {
                    ((T436B8A[(key >> 8) as u8 as usize] as usize) << 8)
                        + ((T436B8A[key as u8 as usize] as usize) << 7)
                        + (usize::from(key as u8 == 223) << 9)
                };
                let index = T43404C[record.escape as usize] as usize
                    + ((T433FCC[mass as usize] as usize) << 3)
                    + extra;
                total = u32::from(
                    self.long_pairs
                        .get(index)
                        .ok_or(CodecError::InvalidData)?
                        .scaled_step(mass)?,
                );
                pair_index = Some(index);
            }
            let cursor = list_interval(reader, &record.counts, &record.symbols, total, excluded)?;
            if let Some(index) = pair_index {
                self.long_pairs[index].update(cursor.is_some());
            }
            cursor
        };
        self.lists.long_cursor = Some(cursor.unwrap_or(13));
        Ok(cursor.map(|i| record.symbols[i]))
    }
    fn short_literal(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        excluded: &mut Excluded,
        priced: bool,
        skip: bool,
        use_short: &mut bool,
    ) -> Result<Option<u8>, CodecError> {
        let record = self.lists.short[self.lists.short_index];
        *use_short = self.lists.short_misses == 0
            || record.misses == 0
            || self.rank_step < 65535 && self.small_ranks[self.small_rank] <= 1022;
        if !*use_short || record.escape == 0 {
            return Ok(None);
        }
        let mut count = 0;
        let mut remaining = u32::from(record.total);
        for i in 0..8 {
            if record.counts[i] == 0 {
                break;
            }
            count += 1;
            if excluded.as_slice().contains(&record.symbols[i]) {
                remaining = remaining
                    .checked_sub(record.counts[i].into())
                    .ok_or(CodecError::InvalidData)?;
            }
        }
        self.lists.short_remaining = remaining;
        if remaining * 4 <= u32::from(record.escape) * 5
            || u32::from(record.misses) * 4 + self.lists.short_misses >= 16
        {
            return Ok(None);
        }
        self.lists.priced_short = priced;
        if skip {
            return Ok(None);
        }
        let single =
            record.escape == 3 && u32::from_le_bytes(record.counts[..4].try_into().unwrap()) < 16;
        let cursor = if single {
            let index = record.counts[0] as usize >> 2;
            if self
                .short_single
                .get_mut(index)
                .ok_or(CodecError::InvalidData)?
                .decode(reader)?
            {
                if u32::from(record.counts[0]) > remaining / 4 {
                    self.lists.novel += 1;
                }
                Some(0)
            } else {
                excluded.push(record.symbols[0])?;
                None
            }
        } else {
            let mut pair_index = None;
            let mass = remaining - u32::from(record.escape);
            if count <= 4 && mass < 16 {
                let index = (mass as usize & 12) + count - 1;
                remaining = self.short_pairs[index].scaled_step(mass)?.into();
                pair_index = Some(index);
            }
            let cursor =
                list_interval(reader, &record.counts, &record.symbols, remaining, excluded)?;
            if let Some(index) = pair_index {
                self.short_pairs[index].update(cursor.is_some());
            }
            if let Some(i) = cursor
                && u32::from(record.counts[i]) * 4 >= remaining
            {
                self.lists.novel = 1 + u8::from(remaining > 16);
            }
            cursor
        };
        self.lists.short_cursor = Some(cursor.unwrap_or(8));
        Ok(cursor.map(|i| record.symbols[i]))
    }
    fn order_literal(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        excluded: &mut Excluded,
        priced: bool,
        skip: bool,
        use_order: &mut bool,
    ) -> Result<Option<u8>, CodecError> {
        *use_order = self.history.raw;
        let Some(selected) = self.orders.selected else {
            return Ok(None);
        };
        self.order_uses >>= 2;
        let entry = self.orders.tables[selected.order][selected.index];
        if excluded.as_slice().contains(&entry.prediction) {
            if entry.no > 3 || entry.yes >> 6 > entry.no {
                *use_order = false;
            }
            return Ok(None);
        }
        self.lists.priced_order = priced;
        if skip {
            return Ok(None);
        }
        let counts = if let Some(index) = self.orders.pair {
            self.orders.pairs[index]
        } else {
            BinaryCounts([entry.yes, entry.no])
        };
        let yes = u32::from(counts.0[0]);
        let no = u32::from(counts.0[1]);
        let matched = reader.threshold(yes + no)? < yes;
        reader.remove(
            if matched { 0 } else { yes },
            if matched { yes } else { no },
        )?;
        if self.orders.distance_prediction {
            if matched {
                self.small_ranks[self.small_rank] =
                    self.small_ranks[self.small_rank].wrapping_add(self.rank_step);
                self.large_ranks[self.large_rank] =
                    self.large_ranks[self.large_rank].wrapping_add(self.rank_step);
                self.rank_step = self.rank_step.saturating_mul(2).min(65535);
            } else {
                self.small_ranks[self.small_rank] >>= 1;
                self.large_ranks[self.large_rank] >>= 1;
                self.rank_step = (self.rank_step >> 1) + 255;
            }
        }
        if matched {
            Ok(Some(entry.prediction))
        } else {
            excluded.push(entry.prediction)?;
            Ok(None)
        }
    }
    pub fn literal(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<(), CodecError> {
        let [r0, r1, _] = self.history.words;
        let key = if self.history.alternate == 2 {
            ((r0 >> 8) & 255) + ((r0 >> 16) & 0xff00) + ((r1 << 8) & 0xff0000) + (r1 & 0xff000000)
        } else {
            r0
        };
        self.lists.key = key;
        self.lists.short_index = key as usize & 65535;
        self.lists.long_index = ((key >> 13) ^ key) as usize & 32767;
        self.lists.long_cursor = None;
        self.lists.short_cursor = None;
        self.lists.used_long = false;
        self.lists.priced_long = false;
        self.lists.priced_short = false;
        self.lists.priced_order = false;
        self.lists.priced_fallback = false;
        self.lists.price = 0;
        self.lists.novel = 0;
        self.prices.begin();
        let mut excluded = Excluded::default();
        if let Some(position) = self.excluded_position.take() {
            excluded.push(self.dictionary[position])?;
        }
        let distance = self.history.distance as usize;
        if self.history.best_distance > 1 || (2..=4).contains(&distance) {
            self.small_rank = if distance <= 4 {
                T433B90[distance] as usize + self.history.position as usize % distance
            } else {
                distance
            };
            self.large_rank = if distance <= 16 {
                T433BA4[distance] as usize + self.history.position as usize % distance
            } else {
                distance
            };
        }
        let prefer_delta = self.history.raw
            && if matches!(self.history.group, 5 | 6) {
                self.prices.contextual[0].wrapping_mul(31)
                    < self.prices.contextual[1].wrapping_shl(5)
            } else {
                self.prices.contextual[0] < self.prices.contextual[1]
            };
        let use_prediction = self.history.group != 0
            && (self.history.best_distance <= 4 || self.small_ranks[self.small_rank] <= 1022);
        let priced = prefer_delta && use_prediction;
        let skip = priced && self.prices.predictor < self.prices.cascade;
        while self.lists.long_index < 0x40000 {
            let record = &self.lists.long[self.lists.long_index];
            if record.escape == 0 {
                self.lists.long_index += 0x40000;
                break;
            }
            if record.key == key {
                break;
            }
            self.lists.long_index += 0x8000;
        }
        let mut symbol = self.long_literal(reader, &mut excluded, priced, skip)?;
        let mut use_short = false;
        let mut use_order = false;
        if symbol.is_none() {
            self.orders.selected = None;
            if self.history.raw
                && self.orders.select(&OrderContext {
                    history: [r0, r1],
                    dictionary: &self.dictionary,
                    cursor: self.cursor,
                    distance: self.history.distance,
                    position: self.history.position,
                    special_distance: self.special_distance,
                    best_distance_count: self.history.best_distance,
                })?
            {
                self.small_ranks[self.small_rank] >>= 1;
            }
            if self.orders.selected.is_some() {
                self.order_uses = self.order_uses.wrapping_add(2);
            }
            let short_first = self.orders.selected.is_none_or(|selected| {
                let entry = self.orders.tables[selected.order][selected.index];
                u32::from(entry.yes) * 3 < u32::from(entry.no) * 5 && entry.streak & 127 <= 2
            });
            if short_first {
                symbol = self.short_literal(reader, &mut excluded, priced, skip, &mut use_short)?;
            }
            if symbol.is_none() {
                symbol = self.order_literal(reader, &mut excluded, priced, skip, &mut use_order)?;
            }
            if symbol.is_none() && !short_first {
                symbol = self.short_literal(reader, &mut excluded, priced, skip, &mut use_short)?;
            }
        }
        if symbol.is_none() {
            self.lists.priced_fallback = priced;
            let mut delta_context = 0x201;
            let mut delta_fallback = 0x302;
            let (direct_context, mut prediction) = if !self.history.raw
                || self.history.best_distance <= 1
                || self.small_ranks[self.small_rank] == 0
            {
                let a = key as u8;
                let b = (key >> 8) as u8;
                if a == b {
                    delta_context += 1;
                }
                (
                    a as usize
                        + if !self.history.raw && T436B8A[b as usize] != 0 {
                            256
                        } else {
                            0
                        },
                    a,
                )
            } else {
                let mask = self.dictionary.len() - 1;
                let distance = self.history.best_distance as usize;
                let a = self.dictionary[self.cursor.wrapping_sub(distance) & mask];
                let b = self.dictionary[self.cursor.wrapping_sub(distance * 2) & mask];
                if a == b {
                    delta_context = 0x202;
                }
                (a as usize + 256, a)
            };
            if use_prediction {
                delta_context = self.history.context;
                delta_fallback = self.history.group as usize + 0x302;
                prediction = self.history.prediction;
            }
            let negative = use_prediction && self.history.negative;
            if !prefer_delta {
                let byte = self.prices.decode(
                    &self.frequencies,
                    reader,
                    direct_context,
                    0x2ff,
                    excluded.as_slice(),
                    self.lists.priced_fallback,
                )?;
                symbol = Some(byte);
                if self.history.raw {
                    let delta = if negative {
                        prediction.wrapping_sub(byte)
                    } else {
                        byte.wrapping_sub(prediction)
                    };
                    excluded.transform(prediction, negative, false);
                    self.prices.record(
                        &self.frequencies,
                        delta_context,
                        delta_fallback,
                        delta,
                        excluded.as_slice(),
                    )?;
                }
            } else {
                excluded.transform(prediction, negative, false);
                let delta = self.prices.decode(
                    &self.frequencies,
                    reader,
                    delta_context,
                    delta_fallback,
                    excluded.as_slice(),
                    self.lists.priced_fallback,
                )?;
                let byte = if negative {
                    prediction.wrapping_sub(delta)
                } else {
                    prediction.wrapping_add(delta)
                };
                symbol = Some(byte);
                excluded.transform(prediction, negative, true);
                self.prices.record(
                    &self.frequencies,
                    direct_context,
                    0x2ff,
                    byte,
                    excluded.as_slice(),
                )?;
            }
        }
        let symbol = symbol.ok_or(CodecError::InvalidData)?;
        self.lists.update_long(symbol)?;
        if use_short {
            self.lists.update_short(symbol)?;
        }
        if use_order {
            let (cost, clear_fallback) = self.orders.update(symbol, self.lists.priced_order)?;
            self.lists.price = self.lists.price.wrapping_add(cost);
            if clear_fallback {
                self.lists.priced_fallback = false;
            }
        }
        if priced {
            let mut delta = symbol.wrapping_sub(self.history.prediction);
            if self.history.negative {
                delta = delta.wrapping_neg();
            }
            let cost = self.frequencies.symbol_price(
                self.history.context,
                self.history.group as usize + 0x302,
                delta,
                &[],
            )?;
            self.prices.predictor = blend(self.prices.predictor, cost);
            if self.lists.priced_fallback {
                self.lists.price = self.lists.price.wrapping_add(self.prices.fallback_cost);
            }
            self.prices.cascade = blend(self.prices.cascade, self.lists.price);
        }
        self.prices.apply(&mut self.frequencies)?;
        self.emit(symbol, true, output, written)
    }
}
