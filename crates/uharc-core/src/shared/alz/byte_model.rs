//! Adaptive literal contexts, exclusion and the reference cost mixer.
use super::{
    state::AlzState,
    tables::{ENTRY_STEP, ESCAPE_STEP, PROBABILITY_COST},
};
use crate::{
    error::CodecError,
    shared::{
        lzp::reset_vec,
        rangecoder::{RangeDecoder, RangeEncoder},
    },
};

#[derive(Clone)]
struct Row {
    frequency: [u16; 256],
    tree: [u16; 256],
    escape: u16,
    budget: u32,
}
impl Row {
    fn empty() -> Self {
        Self {
            frequency: [0; 256],
            tree: [0; 256],
            escape: 1,
            budget: 16384,
        }
    }
    fn rebuild(&mut self) {
        let mut prefix = [0u32; 257];
        for i in 0..256 {
            prefix[i + 1] = prefix[i] + u32::from(self.frequency[i]);
        }
        self.tree[0] = prefix[256] as u16;
        for i in 1usize..256 {
            self.tree[i] = (prefix[i] - prefix[i - i.isolate_lowest_one()]) as u16;
        }
    }
    fn add(&mut self, symbol: usize, step: u16) {
        self.frequency[symbol] = self.frequency[symbol].wrapping_add(step);
        let mut index = (symbol + 1) & 255;
        while index != 0 {
            self.tree[index] = self.tree[index].wrapping_add(step);
            index = (index + index.isolate_lowest_one()) & 255;
        }
        self.tree[0] = self.tree[0].wrapping_add(step);
    }
}
#[derive(Default)]
pub(crate) struct ByteModel {
    rows: Vec<Row>,
    pub predicted: Option<u8>,
    mixer: u32,
    cost_window: Vec<u32>,
    cost_position: u8,
    rolling_cost: u32,
    context_cost: u32,
    fallback_cost: u32,
}
impl ByteModel {
    pub(super) fn frequency_row(&self, context: usize) -> &[u16; 256] {
        &self.rows[context].frequency
    }
    pub(super) fn row_total(&self, context: usize) -> u16 {
        self.rows[context].tree[0]
    }
    pub(super) fn row_escape(&self, context: usize) -> u16 {
        self.rows[context].escape
    }
    pub(super) fn budget(&self) -> u32 {
        self.rolling_cost
    }
    pub(super) fn use_budget_estimate(&self) -> bool {
        self.rolling_cost >= 0x6d4250 && self.fallback_cost < self.context_cost
    }
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        reset_vec(&mut self.rows, 1056, Row::empty())?;
        reset_vec(&mut self.cost_window, 256, 37440)?;
        for (i, row) in self.rows.iter_mut().enumerate() {
            if (0x301..=0x3f8).contains(&i) {
                row.budget = 256;
            }
            if i >= 0x3f9 {
                row.frequency.fill(if i <= 0x400 { 2 } else { 4 });
                row.rebuild();
                row.escape = 0;
            }
        }
        self.predicted = None;
        self.mixer = 0;
        self.reset_costs();
        Ok(())
    }
    fn reset_costs(&mut self) {
        self.cost_window.fill(37440);
        self.cost_position = 255;
        self.rolling_cost = 0x91adc0;
        self.context_cost = 0;
        self.fallback_cost = 0;
    }
    pub fn rescale(&mut self, context: usize) {
        let row = &mut self.rows[context];
        for f in &mut row.frequency {
            *f = if *f > 16 { *f >> 1 } else { 0 };
        }
        row.rebuild();
        row.escape = (row.escape + 1) >> 1;
        row.budget =
            (u32::from(row.tree[0]) + u32::from(row.escape)) << if context < 0x300 { 6 } else { 8 };
    }
    fn rescale_escape(&mut self, context: usize) {
        let row = &mut self.rows[context];
        for f in &mut row.frequency {
            *f = (u32::from(*f) + 1).wrapping_shr(1) as u16;
        }
        row.rebuild();
    }
    pub fn rebuild(&mut self) {
        for row in &mut self.rows[..=0x300] {
            *row = Row::empty();
        }
        for c in 0x301..=0x3f8 {
            self.rescale(c);
        }
        for c in 0x3f9..=0x40b {
            self.rescale_escape(c);
        }
        self.reset_costs();
    }
    fn escape_increment(&mut self, context: usize, escape: usize, symbol: u8) {
        let row = &mut self.rows[escape];
        row.add(symbol as usize, ESCAPE_STEP[context]);
        if row.tree[0] >= 0x4000 {
            self.rescale_escape(escape);
        }
    }
    fn update(&mut self, context: usize, escape: usize, symbol: u8) {
        let row = &self.rows[context];
        let symbol = symbol as usize;
        let budget = row
            .budget
            .wrapping_sub(u32::from(row.frequency[symbol]) + u32::from(row.escape));
        if row.frequency[symbol] == 0 {
            self.escape_increment(context, escape, symbol as u8);
            self.rows[context].escape = self.rows[context].escape.wrapping_add(ENTRY_STEP[context]);
        }
        let row = &mut self.rows[context];
        row.add(symbol, ENTRY_STEP[context]);
        row.budget = budget;
        if u32::from(row.escape) + u32::from(row.tree[0]) >= 0x4000 || budget & 0x8000_0000 != 0 {
            self.rescale(context);
        }
    }
    fn total(&self, context: usize) -> u32 {
        let row = &self.rows[context];
        u32::from(row.tree[0].wrapping_sub(self.predicted.map_or(0, |p| row.frequency[p as usize])))
    }
    fn cost(width: u32, total: u32) -> Result<u32, CodecError> {
        if total == 0 {
            return Err(CodecError::InvalidData);
        }
        let index = ((width & 65535) << 14) / total;
        PROBABILITY_COST
            .get(index as usize)
            .map(|&c| u32::from(c))
            .ok_or(CodecError::InvalidData)
    }
    fn add_cost(&mut self, width: u32, total: u32) -> Result<(), CodecError> {
        self.mixer = self.mixer.wrapping_add(Self::cost(width, total)?);
        Ok(())
    }
    fn decode_context(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        context: usize,
        total: u32,
        threshold: u32,
        coded_total: u32,
    ) -> Result<u8, CodecError> {
        let row = &self.rows[context];
        let mut remaining = total.wrapping_sub(threshold) & 65535;
        let mut base = 0;
        let mut step = 128;
        let mut predicted = self.predicted;
        let excluded = predicted.map_or(0, |p| u32::from(row.frequency[p as usize]));
        while step != 0 {
            let node = u32::from(row.tree[base + step]);
            if predicted.is_some_and(|p| base + step > p as usize) {
                if node < remaining.wrapping_add(excluded) {
                    base += step;
                    remaining = remaining.wrapping_sub(node.wrapping_sub(excluded) & 65535) & 65535;
                    predicted = None;
                }
            } else if remaining > node {
                base += step;
                remaining = remaining.wrapping_sub(node) & 65535;
            }
            step >>= 1;
        }
        let high = (remaining + threshold) & 65535;
        let width = u32::from(row.frequency[base]);
        let low = high.checked_sub(width).ok_or(CodecError::InvalidData)?;
        reader.remove(low, width)?;
        self.add_cost(width, coded_total)?;
        Ok(base as u8)
    }
    fn decode_contexts(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        context: usize,
        escape: usize,
    ) -> Result<u8, CodecError> {
        let total = self.total(context);
        if total == 0 {
            let total = self.total(escape);
            let threshold = reader.threshold(total)?;
            return self.decode_context(reader, escape, total, threshold, total);
        }
        let combined = (total + u32::from(self.rows[context].escape)) & 65535;
        let threshold = reader.threshold(combined)?;
        if threshold < total {
            return self.decode_context(reader, context, total, threshold, combined);
        }
        reader.remove(total, combined - total)?;
        self.add_cost(combined - total, combined)?;
        // Keep masking and summation separate so the safe fixed-size kernel
        // can vectorize. Predictor exclusion is applied exactly once.
        let (eligible, sum, _) = crate::shared::probability::novel_weights(
            &self.rows[context].frequency,
            &self.rows[escape].frequency,
            self.predicted.as_slice(),
        );
        let mut blocks = [0u32; 16];
        for (sum, block) in blocks.iter_mut().zip(eligible.as_chunks::<16>().0) {
            *sum = block.iter().map(|&f| u32::from(f)).sum();
        }
        let total = sum & 65535;
        let threshold = reader.threshold(total)?;
        let mut cumulative = 0;
        for block in (0..16).rev() {
            if sum <= 65535 && threshold >= cumulative + blocks[block] {
                cumulative += blocks[block];
                continue;
            }
            for symbol in (block * 16..block * 16 + 16).rev() {
                let width = u32::from(eligible[symbol]);
                if threshold < cumulative + width {
                    reader.remove(cumulative, width)?;
                    self.add_cost(width, total)?;
                    return Ok(symbol as u8);
                }
                cumulative = (cumulative + width) & 65535;
            }
        }
        Err(CodecError::InvalidData)
    }
    fn known_cost(
        &self,
        context: usize,
        symbol: u8,
        excluded: Option<usize>,
    ) -> Result<u32, CodecError> {
        let row = &self.rows[context];
        let mut total = u32::from(row.tree[0]);
        if context < 0x3f9 {
            total = (total + u32::from(row.escape)) & 65535;
        }
        if let Some(excluded) = excluded {
            let sum: u32 = self.rows[excluded]
                .frequency
                .iter()
                .zip(&row.frequency)
                .map(|(&m, &f)| if m == 0 { 0 } else { u32::from(f) })
                .sum();
            total = total.wrapping_sub(sum) & 65535;
        }
        if let Some(predicted) = self.predicted
            && excluded.is_none_or(|c| self.rows[c].frequency[predicted as usize] == 0)
        {
            total = total.wrapping_sub(u32::from(row.frequency[predicted as usize])) & 65535;
        }
        if total == 0 {
            return Ok(0);
        }
        Self::cost(u32::from(row.frequency[symbol as usize]), total)
    }
    fn evaluate(&self, context: usize, escape: usize, symbol: u8) -> Result<u32, CodecError> {
        if self.rows[context].frequency[symbol as usize] != 0 {
            return self.known_cost(context, symbol, None);
        }
        let total = self.total(context);
        if total != 0 {
            let e = u32::from(self.rows[context].escape);
            Ok(Self::cost(e, e + total)?.wrapping_add(self.known_cost(
                escape,
                symbol,
                Some(context),
            )?))
        } else {
            self.known_cost(escape, symbol, None)
        }
    }
    fn accumulate(&mut self, cost: u32, window: bool, fallback: bool) {
        if window {
            self.cost_window[self.cost_position as usize] = cost;
            self.rolling_cost = self.rolling_cost.wrapping_add(cost);
        }
        if fallback {
            self.fallback_cost = (self.fallback_cost.wrapping_mul(31) >> 5).wrapping_add(cost);
        }
        self.context_cost = (self.context_cost.wrapping_mul(31) >> 5).wrapping_add(cost);
    }
    fn encode_context(
        &mut self,
        writer: &mut RangeEncoder,
        context: usize,
        symbol: u8,
        coded_total: u32,
    ) -> Result<(), CodecError> {
        if self.predicted == Some(symbol) {
            return Err(CodecError::InvalidData);
        }
        let row = &self.rows[context];
        let mut prefix = 0u32;
        let mut index = symbol as usize;
        while index != 0 {
            prefix = (prefix + u32::from(row.tree[index])) & 65535;
            index -= index.isolate_lowest_one();
        }
        if let Some(predicted) = self.predicted.filter(|&p| p < symbol) {
            prefix = prefix.wrapping_sub(u32::from(row.frequency[predicted as usize])) & 65535;
        }
        let width = u32::from(row.frequency[symbol as usize]);
        let low = self
            .total(context)
            .checked_sub(prefix + width)
            .ok_or(CodecError::InvalidData)?;
        writer.encode(low, width, coded_total)?;
        self.add_cost(width, coded_total)
    }
    fn encode_contexts(
        &mut self,
        writer: &mut RangeEncoder,
        context: usize,
        escape: usize,
        symbol: u8,
    ) -> Result<(), CodecError> {
        let total = self.total(context);
        if total == 0 {
            return self.encode_context(writer, escape, symbol, self.total(escape));
        }
        let combined = (total + u32::from(self.rows[context].escape)) & 65535;
        if self.rows[context].frequency[symbol as usize] != 0 && self.predicted != Some(symbol) {
            return self.encode_context(writer, context, symbol, combined);
        }
        writer.encode(total, combined - total, combined)?;
        self.add_cost(combined - total, combined)?;
        let counts = &self.rows[context].frequency;
        let fallback = &self.rows[escape].frequency;
        let sym = usize::from(symbol);
        // Encoding needs two masked totals and one weight, not a stored row.
        // Keep the caller's later 16-bit wrapping after exact u32 reductions.
        let mass = |counts: &[u16], weights: &[u16]| {
            counts
                .iter()
                .zip(weights)
                .map(
                    |(&present, &weight)| {
                        if present == 0 { u32::from(weight) } else { 0 }
                    },
                )
                .sum::<u32>()
        };
        let mut low = mass(&counts[sym + 1..], &fallback[sym + 1..]);
        let mut sum = low + mass(&counts[..=sym], &fallback[..=sym]);
        if let Some(predicted) = self.predicted.filter(|&p| counts[usize::from(p)] == 0) {
            let p = usize::from(predicted);
            sum -= u32::from(fallback[p]);
            if p > sym {
                low -= u32::from(fallback[p]);
            }
        }
        let width = if counts[sym] == 0 && self.predicted != Some(symbol) {
            u32::from(fallback[sym])
        } else {
            0
        };
        let low = low & 65535;
        writer.encode(low, width, sum & 65535)?;
        self.add_cost(width, sum & 65535)
    }
    pub(super) fn encode(
        &mut self,
        writer: &mut RangeEncoder,
        context: usize,
        escape: usize,
        symbol: u8,
        state: &AlzState,
    ) -> Result<(), CodecError> {
        self.cost_position = self.cost_position.wrapping_add(1);
        self.rolling_cost = self
            .rolling_cost
            .wrapping_sub(self.cost_window[self.cost_position as usize]);
        self.mixer = 0;
        let predicted = self.predicted;
        if !(0x6d4250..0xfeff01).contains(&self.rolling_cost) {
            self.encode_contexts(writer, context, escape, symbol)?;
            let cost = self.mixer;
            self.update(context, escape, symbol);
            self.accumulate(cost, true, true);
        } else if self.rolling_cost < 0x91adc0 {
            if self.fallback_cost >= self.context_cost {
                self.encode_contexts(writer, context, escape, symbol)?;
                let cost = self.mixer;
                self.mixer = 0;
                self.predicted = None;
                let restored = if state.bm_side_active == 0 {
                    symbol
                } else if state.side_dir == 0 {
                    state.side_bias.wrapping_add(symbol)
                } else {
                    state.side_bias.wrapping_sub(symbol)
                };
                let secondary = self.evaluate(0x300, 0x402, restored)?;
                self.escape_increment(0x300, 0x402, restored);
                self.fallback_cost =
                    (self.fallback_cost.wrapping_mul(31) >> 5).wrapping_add(secondary);
                self.update(context, escape, symbol);
                self.accumulate(cost, true, false);
            } else {
                self.predicted = None;
                let raw = if state.bm_side_active == 0 {
                    symbol
                } else if state.side_dir == 0 {
                    state.side_bias.wrapping_add(symbol)
                } else {
                    state.side_bias.wrapping_sub(symbol)
                };
                self.encode_contexts(writer, 0x300, 0x402, raw)?;
                let cost = self.mixer;
                self.cost_window[self.cost_position as usize] = cost;
                self.rolling_cost = self.rolling_cost.wrapping_add(cost);
                self.predicted = predicted;
                self.mixer = 0;
                let secondary = self.evaluate(context, escape, symbol)?;
                self.escape_increment(0x300, 0x402, raw);
                self.fallback_cost = (self.fallback_cost.wrapping_mul(31) >> 5).wrapping_add(cost);
                self.update(context, escape, symbol);
                self.accumulate(secondary, false, false);
            }
        } else {
            writer.encode(u32::from(symbol), 1, 256)?;
            let cost = self.evaluate(context, escape, symbol)?;
            self.update(context, escape, symbol);
            self.accumulate(cost, true, true);
        }
        Ok(())
    }
    pub fn decode(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        context: usize,
        escape: usize,
        state: &AlzState,
    ) -> Result<u8, CodecError> {
        if context >= self.rows.len() || escape >= self.rows.len() {
            return Err(CodecError::InvalidData);
        }
        self.cost_position = self.cost_position.wrapping_add(1);
        self.rolling_cost = self
            .rolling_cost
            .wrapping_sub(self.cost_window[self.cost_position as usize]);
        self.mixer = 0;
        let predicted = self.predicted;
        let symbol;
        if !(0x6d4250..0xfeff01).contains(&self.rolling_cost) {
            symbol = self.decode_contexts(reader, context, escape)?;
            let cost = self.mixer;
            self.update(context, escape, symbol);
            self.accumulate(cost, true, true);
        } else if self.rolling_cost < 0x91adc0 {
            if self.fallback_cost >= self.context_cost {
                symbol = self.decode_contexts(reader, context, escape)?;
                let cost = self.mixer;
                self.mixer = 0;
                self.predicted = None;
                let restored = if state.bm_side_active == 0 {
                    symbol
                } else if state.side_dir == 0 {
                    state.side_bias.wrapping_add(symbol)
                } else {
                    state.side_bias.wrapping_sub(symbol)
                };
                let secondary = self.evaluate(0x300, 0x402, restored)?;
                self.escape_increment(0x300, 0x402, restored);
                self.fallback_cost =
                    (self.fallback_cost.wrapping_mul(31) >> 5).wrapping_add(secondary);
                self.update(context, escape, symbol);
                self.accumulate(cost, true, false);
            } else {
                self.predicted = None;
                let raw = self.decode_contexts(reader, 0x300, 0x402)?;
                let cost = self.mixer;
                self.cost_window[self.cost_position as usize] = cost;
                self.rolling_cost = self.rolling_cost.wrapping_add(cost);
                self.predicted = predicted;
                self.mixer = 0;
                symbol = if state.bm_side_active == 0 {
                    raw
                } else if state.side_dir == 0 {
                    raw.wrapping_sub(state.side_bias)
                } else {
                    state.side_bias.wrapping_sub(raw)
                };
                let secondary = self.evaluate(context, escape, symbol)?;
                self.escape_increment(0x300, 0x402, raw);
                self.fallback_cost = (self.fallback_cost.wrapping_mul(31) >> 5).wrapping_add(cost);
                self.update(context, escape, symbol);
                self.accumulate(secondary, false, false);
            }
        } else {
            symbol = reader.uniform(256)? as u8;
            let cost = self.evaluate(context, escape, symbol)?;
            self.update(context, escape, symbol);
            self.accumulate(cost, true, true);
        }
        Ok(symbol)
    }
}

#[cfg(test)]
mod tests {
    use super::{ByteModel, RangeDecoder, RangeEncoder, Row};

    #[test]
    fn fallback_search_preserves_block_edges_exclusions_and_coder_state() {
        let mut model = ByteModel::default();
        model.rows.resize(2, Row::empty());
        model.rows[0].frequency[42] = 1;
        model.rows[0].rebuild();
        for fallback in [
            [1u16; 256],
            [255u16; 256],
            std::array::from_fn(|s| {
                if [0, 15, 16, 31, 127, 128, 239, 240, 255].contains(&s) {
                    (s % 7 + 1) as u16
                } else {
                    0
                }
            }),
        ] {
            model.rows[1].frequency = fallback;
            model.rows[1].rebuild();
            for excluded in [
                &[][..],
                &[0][..],
                &[15][..],
                &[16][..],
                &[127][..],
                &[128][..],
                &[240][..],
                &[255][..],
            ] {
                let weights: [u32; 256] = std::array::from_fn(|s| {
                    if s == 42 || excluded.contains(&(s as u8)) {
                        0
                    } else {
                        u32::from(fallback[s])
                    }
                });
                let total: u32 = weights.iter().sum();
                for symbol in 0..256 {
                    let width = weights[symbol];
                    if width == 0 {
                        continue;
                    }
                    let low: u32 = weights[symbol + 1..].iter().sum();
                    for point in [low, low + width - 1] {
                        let mut writer = RangeEncoder::new();
                        writer.encode(1, 1, 2).unwrap();
                        writer.encode(point, 1, total).unwrap();
                        writer.encode(7, 1, 13).unwrap();
                        let packed = writer.finish().unwrap();
                        let mut actual = RangeDecoder::new(&packed).unwrap();
                        let mut expected = RangeDecoder::new(&packed).unwrap();
                        assert_eq!(expected.threshold(2).unwrap(), 1);
                        expected.remove(1, 1).unwrap();
                        assert_eq!(expected.threshold(total).unwrap(), point);
                        expected.remove(low, width).unwrap();
                        model.predicted = excluded.first().copied();
                        assert_eq!(
                            model.decode_contexts(&mut actual, 0, 1).unwrap(),
                            symbol as u8
                        );
                        assert_eq!(actual.position(), expected.position());
                        for scale in [7, 251, 16] {
                            assert_eq!(actual.uniform(scale), expected.uniform(scale));
                        }
                        assert_eq!(model.rows[1].frequency, fallback);
                        assert_eq!(model.predicted, excluded.first().copied());
                    }
                }
            }
        }
    }
    #[test]
    fn literal_tree_matches_descending_intervals_with_and_without_exclusion() {
        let mut sparse = [0u16; 256];
        for (symbol, width) in [(0, 5), (3, 1), (127, 7), (128, 3), (255, 2)] {
            sparse[symbol] = width;
        }
        let mut model = ByteModel::default();
        model.rows.push(Row::empty());
        for frequencies in [sparse, [1; 256], [255; 256]] {
            model.rows[0].frequency = frequencies;
            model.rows[0].rebuild();
            for predicted in [
                None,
                Some(0),
                Some(3),
                Some(127),
                Some(128),
                Some(156),
                Some(255),
            ] {
                model.predicted = predicted;
                let total: u32 = frequencies
                    .iter()
                    .enumerate()
                    .filter(|&(i, _)| Some(i as u8) != predicted)
                    .map(|(_, &width)| u32::from(width))
                    .sum();
                let mut low = 0;
                // Build expected intervals linearly, without the Fenwick tree
                // or the literal encoder. Check both edges of every interval.
                for symbol in (0..256).rev() {
                    if predicted == Some(symbol as u8) {
                        continue;
                    }
                    let width = u32::from(frequencies[symbol]);
                    if width == 0 {
                        continue;
                    }
                    for threshold in [low, low + width - 1] {
                        let mut writer = RangeEncoder::new();
                        writer.encode(threshold, 1, total).unwrap();
                        let packed = writer.finish().unwrap();
                        let mut reader = RangeDecoder::new(&packed).unwrap();
                        let actual_threshold = reader.threshold(total).unwrap();
                        assert_eq!(actual_threshold, threshold);
                        assert_eq!(
                            model
                                .decode_context(&mut reader, 0, total, actual_threshold, total)
                                .unwrap(),
                            symbol as u8
                        );
                        assert_eq!(model.predicted, predicted);
                    }
                    low += width;
                }
                assert_eq!(low, total);
            }
            assert_eq!(model.rows[0].frequency, frequencies);
        }
    }
    #[test]
    fn rescale_zero_floor_rounding_tree_and_budget_match_linear_oracle() {
        let values = [0u16, 1, 2, 3, 15, 16, 17, 32767, 32768, 65534, 65535];
        for ctx in [0, 0x300] {
            for escape_only in [false, true] {
                let mut model = ByteModel::default();
                model.rows.resize(ctx + 1, Row::empty());
                let mut expected = std::array::from_fn(|i| values[i % values.len()]);
                model.rows[ctx].frequency = expected;
                model.rows[ctx].escape = 32767;
                let mut escape = 32767u16;
                for _ in 0..17 {
                    expected = expected.map(|x| {
                        if escape_only {
                            x / 2 + x % 2
                        } else if x <= 16 {
                            0
                        } else {
                            x / 2
                        }
                    });
                    if escape_only {
                        model.rescale_escape(ctx);
                    } else {
                        model.rescale(ctx);
                        escape = escape / 2 + escape % 2;
                    }
                    let row = &model.rows[ctx];
                    assert_eq!(row.frequency, expected);
                    assert_eq!(row.escape, escape);
                    for i in 0usize..256 {
                        let span = if i == 0 {
                            &expected[..]
                        } else {
                            &expected[i - i.isolate_lowest_one()..i]
                        };
                        assert_eq!(
                            row.tree[i],
                            (span.iter().map(|&x| u32::from(x)).sum::<u32>() % 65536) as u16
                        );
                    }
                    if !escape_only {
                        assert_eq!(
                            row.budget,
                            (u32::from(row.tree[0]) + u32::from(escape))
                                * if ctx < 0x300 { 64 } else { 256 }
                        );
                    }
                }
            }
        }
    }
    #[test]
    fn escaped_encoder_totals_and_prefixes_match_wide_linear_oracle() {
        for fallback in [
            [1u16; 256],
            [512; 256],
            [65535; 256],
            std::array::from_fn(|i| (i % 17) as u16),
        ] {
            for symbol in 0..256 {
                for predicted in [
                    None,
                    Some(0),
                    Some(7),
                    Some(127),
                    Some(255),
                    Some(symbol as u8),
                ] {
                    let counts =
                        std::array::from_fn(|i| if i % 7 == 0 && i != symbol { 4 } else { 0 });
                    let mut model = ByteModel {
                        predicted,
                        mixer: 19,
                        ..ByteModel::default()
                    };
                    model.rows = vec![Row::empty(), Row::empty()];
                    model.rows[0].frequency = counts;
                    model.rows[0].escape = 7;
                    model.rows[0].rebuild();
                    model.rows[1].frequency = fallback;
                    model.rows[1].rebuild();
                    let direct: u32 = (0..256)
                        .filter(|&i| Some(i as u8) != predicted)
                        .map(|i| u32::from(counts[i]))
                        .sum();
                    let eligible = |i: usize| counts[i] == 0 && Some(i as u8) != predicted;
                    let total = ((0..256)
                        .filter(|&i| eligible(i))
                        .map(|i| u64::from(fallback[i]))
                        .sum::<u64>()
                        % 65536) as u32;
                    let low = ((symbol + 1..256)
                        .filter(|&i| eligible(i))
                        .map(|i| u64::from(fallback[i]))
                        .sum::<u64>()
                        % 65536) as u32;
                    let width = if eligible(symbol) {
                        u32::from(fallback[symbol])
                    } else {
                        0
                    };
                    let mut reference = RangeEncoder::new();
                    let mut mixer = 19u32;
                    let expected = (|| {
                        reference.encode(direct, 7, direct + 7)?;
                        mixer = mixer.wrapping_add(ByteModel::cost(7, direct + 7)?);
                        reference.encode(low, width, total)?;
                        mixer = mixer.wrapping_add(ByteModel::cost(width, total)?);
                        Ok(())
                    })();
                    let mut actual = RangeEncoder::new();
                    assert_eq!(
                        model.encode_contexts(&mut actual, 0, 1, symbol as u8),
                        expected
                    );
                    assert_eq!(actual.finish(), reference.finish());
                    assert_eq!(model.mixer, mixer);
                    assert_eq!(model.rows[0].frequency, counts);
                    assert_eq!(model.rows[1].frequency, fallback);
                    assert_eq!(model.predicted, predicted);
                }
            }
        }
    }
}
