//! Per-encoder lookahead models for literal and multimedia block selection.
use super::{
    codec::CodecModel,
    multimedia,
    scoring_tables::DELTA_COST,
    tables::{ENTRY_STEP, PROBABILITY_COST, SELECTOR_BUCKET},
    transitions::{AlzS3Tab, AlzSelTab16},
};
use crate::{error::CodecError, shared::lzp::reset_vec};
const BASE: [usize; 10] = [0, 769, 801, 833, 929, 993, 997, 1001, 1009, 1012];
const CONTEXTS: [usize; 10] = [512, 32, 32, 96, 64, 4, 4, 8, 3, 5];
#[derive(Clone)]
struct Row {
    freq: [u16; 256],
    escape: u16,
    total: u16,
}
impl Default for Row {
    fn default() -> Self {
        Self {
            freq: [0; 256],
            escape: 1,
            total: 1,
        }
    }
}
impl Row {
    fn rescale(&mut self) {
        let mut sum = 0u32;
        for f in &mut self.freq {
            *f >>= 1;
            sum += u32::from(*f);
        }
        self.escape = (self.escape >> 2) + 1;
        self.total = (sum + u32::from(self.escape)) as u16;
    }
}
#[derive(Default)]
pub(crate) struct Live {
    rows: Vec<Row>,
    costs: Vec<u32>,
    // Only the most recently selected block is read by the parser. Its queries
    // are clipped to that block's length, even after dictionary offsets wrap.
    pub density: Vec<u32>,
    buffer: Vec<[u8; 2048]>,
    hist: Vec<[u32; 256]>,
    mirror: Vec<[u32; 256]>,
    k: [u32; 5],
    km: [u32; 5],
    previous: usize,
}
fn cost(freq: u32, total: u32) -> u32 {
    u32::from(PROBABILITY_COST[(freq << 14).checked_div(total).unwrap_or(0) as usize])
}
impl Live {
    pub fn prepare(&mut self, size: usize) -> Result<(), CodecError> {
        reset_vec(&mut self.rows, 512, Row::default())?;
        reset_vec(&mut self.costs, 0x4b00, 0)?;
        reset_vec(&mut self.density, size.min(0x4b00), 0)?;
        reset_vec(&mut self.buffer, 5, [0; 2048])?;
        reset_vec(&mut self.hist, 5, [0; 256])?;
        reset_vec(&mut self.mirror, 5, [0; 256])?;
        self.k = [0; 5];
        self.km = [0; 5];
        self.previous = 0;
        Ok(())
    }
    fn histogram(&mut self, input: &[u8], pos: usize, len: usize) -> usize {
        if len <= 2048 {
            return len;
        }
        let base = pos + 256;
        self.hist.fill([0; 256]);
        self.mirror.fill([0; 256]);
        for c in 0..5 {
            for i in 0..2048 {
                let value = if c > 0 && i >= c {
                    input[base + i].wrapping_sub(input[base + i - c])
                } else {
                    input[base + i]
                };
                self.buffer[c][i] = value;
                if i < 1024 {
                    self.hist[c][value as usize] += 1;
                } else {
                    self.mirror[c][value as usize] += 1;
                }
            }
            self.k[c] = self.hist[c].iter().map(|f| f * f).sum();
            self.km[c] = self.mirror[c].iter().map(|f| f * f).sum();
        }
        for i in 2048..len {
            let old = (i - 2048) & 2047;
            let new = (i - 1024) & 2047;
            for c in 0..5 {
                let a = self.buffer[c][old] as usize;
                let b = self.buffer[c][new] as usize;
                let value = if c > 0 {
                    input[base + i].wrapping_sub(input[base + i - c])
                } else {
                    input[base + i]
                };
                self.k[c] -= 2 * self.hist[c][a] - 1;
                self.hist[c][a] -= 1;
                self.k[c] += 2 * self.hist[c][b] + 1;
                self.hist[c][b] += 1;
                self.km[c] -= 2 * self.mirror[c][b] - 1;
                self.mirror[c][b] -= 1;
                self.km[c] += 2 * self.mirror[c][value as usize] + 1;
                self.mirror[c][value as usize] += 1;
                self.buffer[c][old] = value;
            }
            let (mut first, mut second) = (0, 0);
            for c in 1..5 {
                if self.k[c] > self.k[first] {
                    first = c;
                }
                if self.km[c] > self.km[second] {
                    second = c;
                }
            }
            if first != self.previous && 3 * self.k[first] < 4 * self.k[self.previous] {
                first = self.previous;
            }
            if second != self.previous && 3 * self.km[second] < 4 * self.km[self.previous] {
                second = self.previous;
            }
            self.previous = first;
            if first != second {
                return i - 512;
            }
        }
        len
    }
    fn copy_rows(&mut self, m: &CodecModel, start: usize, count: usize) {
        for i in 0..count {
            self.rows[i].freq = *m.bytes.frequency_row(start + i);
            self.rows[i].escape = m.bytes.row_escape(start + i);
            self.rows[i].total = m
                .bytes
                .row_total(start + i)
                .wrapping_add(self.rows[i].escape);
        }
    }
    fn symbol_cost(
        &mut self,
        m: &CodecModel,
        row: usize,
        escape: usize,
        sym: usize,
        step: u16,
    ) -> u32 {
        let r = &mut self.rows[row];
        if r.freq[sym] == 0 {
            let value = cost(
                m.bytes.frequency_row(escape)[sym].into(),
                m.bytes.row_total(escape).into(),
            ) + cost(r.escape.into(), r.total.into());
            r.escape = r.escape.wrapping_add(step);
            r.total = r.total.wrapping_add(step);
            value
        } else {
            cost(r.freq[sym].into(), r.total.into())
        }
    }
    fn update(&mut self, row: usize, sym: usize, step: u16) {
        let r = &mut self.rows[row];
        r.freq[sym] = r.freq[sym].wrapping_add(step);
        r.total = r.total.wrapping_add(step);
        if r.total >= 0x4000 {
            r.rescale();
        }
    }
    #[allow(clippy::too_many_arguments)]
    fn literal(
        &mut self,
        m: &CodecModel,
        input: &[u8],
        pos: usize,
        len: usize,
        class: usize,
        alternate: bool,
        budget: u32,
        level: usize,
        delta: &mut u32,
    ) -> u32 {
        self.copy_rows(
            m,
            if alternate { 512 } else { BASE[class] },
            if alternate { 256 } else { CONTEXTS[class] },
        );
        if alternate {
            for row in &mut self.rows[..256] {
                row.rescale();
            }
        }
        let mut history = m.state.rolling_history;
        let mut row = if class != 0 && class == m.state.escape_selector as usize {
            m.state.side_secondary as usize - BASE[class]
        } else {
            0
        };
        let mut direction = m.state.side_dir;
        let mut sum = 0u32;
        let perpos = budget / ((len >> level) as u32 + 1);
        for i in 0..len {
            let at = m.state.output_pos + i as u32;
            let byte = input[pos + i];
            let (sym, escape) = if class == 0 {
                let last = history as u8;
                let previous = (history >> 8) as u8;
                if alternate {
                    row = last as usize;
                    (byte as usize, 0x401)
                } else {
                    *delta += 12 - u32::from(DELTA_COST[last.wrapping_sub(byte) as usize]);
                    row = last as usize
                        + if last & 0xc0 == previous & 0xc0 {
                            256
                        } else {
                            0
                        };
                    (byte as usize, 0x3f9 + (last as usize >> 5))
                }
            } else {
                let bias = (history >> [0, 0, 8, 16, 24][class]) as u8;
                (
                    (if direction != 0 {
                        bias.wrapping_sub(byte)
                    } else {
                        byte.wrapping_sub(bias)
                    }) as usize,
                    0x402 + class,
                )
            };
            let value = self.symbol_cost(m, row, escape, sym, 32);
            self.costs[i] = value;
            sum = sum.wrapping_add(value);
            if i == 0x22b && (sum >> 9) > perpos {
                return u32::MAX;
            }
            if sum > budget {
                return sum;
            }
            self.update(row, sym, 32);
            if class != 0 {
                if sym >= 128 {
                    direction ^= 1;
                }
                row = match class {
                    1 => {
                        (usize::from(AlzSelTab16[row & 15]) << 4)
                            + usize::from(SELECTOR_BUCKET[sym])
                    }
                    2 => ((at as usize & 1) << 4) + usize::from(SELECTOR_BUCKET[sym]),
                    3 => ((at as usize % 3) << 5) + usize::from(AlzS3Tab[sym]),
                    _ => ((at as usize & 3) << 4) + usize::from(SELECTOR_BUCKET[sym]),
                };
            }
            history = (history << 8) | u32::from(byte);
        }
        sum
    }
    #[allow(clippy::too_many_arguments)]
    fn multimedia(
        &mut self,
        m: &CodecModel,
        input: &[u8],
        pos: usize,
        len: usize,
        source: usize,
        budget: u32,
        level: usize,
    ) -> usize {
        let hint = match source {
            1 => {
                let score: i32 = input[pos..pos + len]
                    .iter()
                    .map(|&b| if !(0x40..0xc0).contains(&b) { 1 } else { -1 })
                    .sum();
                5 + usize::from(score > 0)
            }
            2 => {
                let mut score = [0i32; 2];
                for (i, &b) in input[pos..pos + len].iter().enumerate() {
                    score[i & 1] += if !(0x40..0xc0).contains(&b) { 1 } else { -1 };
                }
                if score.iter().any(|&s| s > 0) { 8 } else { 7 }
            }
            4 => 9,
            _ => return 0,
        };
        self.copy_rows(m, BASE[hint], CONTEXTS[hint]);
        self.rows[CONTEXTS[hint]..8].fill(Row::default());
        let mut sim = CodecModel {
            state: m.state,
            ..CodecModel::default()
        };
        if hint != m.state.escape_selector as usize || m.state.escape_changed != 0 {
            sim.apply_escape(hint as u8);
        }
        let mut sum = 0u32;
        let perpos = budget / ((len >> level) as u32 + 1);
        for i in 0..len {
            let byte = input[pos + i];
            let s = &sim.state;
            let symbol = (if s.side_dir != 0 {
                s.side_bias.wrapping_sub(byte)
            } else {
                byte.wrapping_sub(s.side_bias)
            }) as usize;
            let absolute = s.side_secondary as usize;
            let relative = absolute.wrapping_sub(BASE[hint]);
            let row = if relative < 8 { relative } else { 0 };
            let step = ENTRY_STEP[absolute];
            let value = self.symbol_cost(m, row, 0x402 + hint, symbol, step);
            self.costs[i] = value;
            sum = sum.wrapping_add(value);
            if i == 0x22b && (sum >> 9) > perpos {
                sum = u32::MAX;
            }
            if sum > budget {
                return 0;
            }
            self.update(row, symbol, step);
            sim.state.output_pos += 1;
            sim.state.rolling_history = (sim.state.rolling_history << 8) | u32::from(byte);
            multimedia::post_update(&mut sim.state, byte);
        }
        if sum < budget { hint } else { 0 }
    }
    fn multimedia_source(&self, best: usize, len: usize, costs: &[u32; 5]) -> (usize, u32) {
        let q = if len == 0 {
            0
        } else {
            (costs[best] / len as u32 / 0x249).min(10)
        };
        let threshold = (if best == 1 { 0x50 } else { 0x4b }) - 4 * (10 - q);
        if best != 0
            && best != 3
            && u64::from(threshold) * u64::from(self.k[best]) > 64 * u64::from(self.k[0])
        {
            (
                best,
                if best == 4 {
                    costs[4] - (costs[4] >> 6)
                } else {
                    costs[best]
                },
            )
        } else {
            let mut maximum = 1;
            for k in 2..5 {
                if self.k[k] > self.k[maximum] {
                    maximum = k;
                }
            }
            let threshold = (if len >= 2048 { 0x50 } else { 0x41 }) + 4 * (10 - q);
            if maximum != 3
                && 64 * u64::from(self.k[maximum]) > u64::from(threshold) * u64::from(self.k[0])
            {
                (maximum, costs[best])
            } else {
                (0, 0)
            }
        }
    }
    pub fn select(
        &mut self,
        m: &CodecModel,
        input: &[u8],
        boundary: usize,
        pos: usize,
        level: usize,
        nomm: bool,
    ) -> (u8, usize) {
        let rest = boundary - pos;
        let maximum = if rest >= 0x4b00 { 0x3200 } else { rest };
        let mut delta = 0;
        if nomm {
            self.literal(
                m,
                input,
                pos,
                maximum,
                0,
                false,
                u32::MAX,
                level,
                &mut delta,
            );
            self.density[..maximum].copy_from_slice(&self.costs[..maximum]);
            return (0, maximum);
        }
        self.k = self.km;
        let len = if rest <= 256 {
            rest
        } else {
            self.histogram(input, pos, maximum - 256)
        };
        let current = if m.state.escape_changed != 0 {
            10
        } else {
            m.state.escape_selector as usize
        };
        let primary = [0, 1, 2, 3, 4, 1, 1, 2, 2, 4]
            .get(current)
            .copied()
            .unwrap_or(0);
        let mut costs = [0; 5];
        costs[primary] = self.literal(
            m,
            input,
            pos,
            len,
            primary,
            false,
            u32::MAX,
            level,
            &mut delta,
        );
        let mut best = primary;
        self.density[..len].copy_from_slice(&self.costs[..len]);
        for class in 0..5 {
            if class == primary {
                continue;
            }
            costs[class] = self.literal(
                m,
                input,
                pos,
                len,
                class,
                false,
                costs[best],
                level,
                &mut delta,
            );
            if costs[class] < costs[best] {
                best = class;
                self.density[..len].copy_from_slice(&self.costs[..len]);
            }
        }
        let (source, budget) = self.multimedia_source(best, len, &costs);
        let mm = if source != 0 {
            self.multimedia(m, input, pos, len, source, budget, level)
        } else {
            0
        };
        let mut candidate = if mm != 0 {
            self.density[..len].copy_from_slice(&self.costs[..len]);
            mm
        } else {
            best
        };
        if candidate <= 1 && len >= 2048 && delta >> 2 > len as u32 {
            let cost = self.literal(
                m,
                input,
                pos,
                len,
                0,
                true,
                costs[candidate],
                level,
                &mut delta,
            );
            if cost
                .wrapping_add((len as u32) << 6)
                .wrapping_add(costs[0] >> 6)
                < costs[candidate]
            {
                candidate = 10;
                self.density[..len].copy_from_slice(&self.costs[..len]);
            }
        }
        (candidate as u8, len)
    }
}

#[cfg(test)]
mod tests {
    use super::{CodecModel, Live};

    #[test]
    fn density_storage_is_bounded_and_cleared_when_reused() {
        let mut live = Live::default();
        for size in [1_048_576, 17, 0, 65_537, 255] {
            live.prepare(size).unwrap();
            assert!(live.density.capacity() <= 0x4b00);
            assert!(live.density.iter().all(|&cost| cost == 0));
            live.density.fill(u32::MAX);
        }
    }

    #[test]
    fn selected_costs_use_block_offsets_at_different_input_positions() {
        let mut model = CodecModel::default();
        model.prepare(40).unwrap();
        let mut relocated = Live::default();
        for size in [1, 255, 256, 257, 2048, 0x4aff, 0x4b00, 40_000] {
            let block: Vec<u8> = (0..size).map(|i| ((i * 17) ^ (i >> 4)) as u8).collect();
            for level in [1, 3] {
                for nomm in [false, true] {
                    let mut reference = Live::default();
                    reference.prepare(size).unwrap();
                    let expected = reference.select(&model, &block, size, 0, level, nomm);
                    let costs = reference.density[..expected.1].to_vec();
                    for offset in [17, 2053] {
                        let mut input = vec![0x91; offset];
                        input.extend_from_slice(&block);
                        relocated.prepare(input.len()).unwrap();
                        let actual =
                            relocated.select(&model, &input, input.len(), offset, level, nomm);
                        assert_eq!(actual, expected);
                        assert_eq!(&relocated.density[..actual.1], costs);
                    }
                }
            }
        }
    }
}
