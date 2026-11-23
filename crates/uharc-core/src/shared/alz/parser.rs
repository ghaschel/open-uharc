//! ALZ lookahead decisions and literal-run cost governor.
use super::{
    codec::CodecModel,
    live::Live,
    scoring_tables::{DENSITY_FACTOR, DISTANCE_BITS, MAP_CLASS},
    search::{Match, Search, prefer_current},
    tables::PROBABILITY_COST,
};
use crate::{
    context::EncodeContext,
    error::CodecError,
    options::DictionarySetting,
    progress::{ProgressEvent, Stage},
    shared::{lzp::reset_vec, rangecoder::RangeEncoder},
};
#[derive(Default)]
pub(crate) struct Parser {
    model: CodecModel,
    search: Search,
    live: Live,
    predicted: Vec<u8>,
}
fn probability(freq: u16, total: u16) -> u32 {
    u32::from(
        PROBABILITY_COST[if total == 0 {
            16384
        } else {
            ((u32::from(freq) << 14) / u32::from(total)).min(16384) as usize
        }],
    )
}
fn pair(input: &[u8], pos: usize, token: usize) -> usize {
    usize::from(input[pos])
        | (usize::from(input.get(pos + 1).copied().unwrap_or(0)) << 8)
        | if token == 1 { 0 } else { 65536 }
}
fn boundary(ends: &[u32], member: &mut usize, previous: usize, size: usize) -> usize {
    let target = previous + (size - previous).min(0x20000);
    while *member < ends.len() && (ends[*member] as usize) < target {
        *member += 1;
    }
    ends.get(*member).map_or(size, |&e| e as usize)
}
impl Parser {
    pub fn reset(&mut self) {
        self.model.reset();
    }
    fn accept(
        &self,
        input: &[u8],
        current: Match,
        level: usize,
        base: usize,
        block_len: usize,
    ) -> bool {
        let m = &self.model;
        let n = current.len as u32;
        let distance = current.distance;
        let token = current.token;
        if n >= 255 {
            return true;
        }
        let slot = match token {
            2 => 0,
            3 => (1..12)
                .find(|&i| m.state.recent_distance[i] == distance)
                .unwrap_or(255),
            _ => 255,
        } as u32;
        let mut match_cost = 4u32;
        let mut accum = 0u32;
        if (m.state.repeat_run == 0 || token == 1)
            && distance > 1
            && self.predicted[pair(input, m.state.output_pos as usize, token)] as u32 == n
        {
            match_cost -= 1;
        }
        if token == 1 {
            accum = n.wrapping_mul(distance);
            match_cost += level as u32;
            if distance >= 256 {
                match_cost += 1;
                if distance >= 65536 {
                    match_cost += DISTANCE_BITS[((distance >> 19) as usize).min(63)] + 1;
                }
            }
        } else if slot != 0 {
            if n < 4 {
                match_cost -= 1;
                accum = (n - 1).wrapping_mul(slot);
            } else {
                accum = n.wrapping_mul(slot);
            }
        } else {
            match_cost -= if n < 5 { 2 } else { 1 };
        }
        if accum != 0 {
            let mut q = accum.wrapping_shl(2) / (7 - level as u32);
            loop {
                q >>= 1;
                if q == 0 {
                    break;
                }
                match_cost += 1;
            }
        }
        match_cost = match_cost.wrapping_mul(4680);
        let budget = m.bytes.budget();
        let offset = (m.state.output_pos as usize - base) & m.mask as usize;
        let key = (offset + current.len).min(block_len);
        let mut literal_cost = if budget >= 0x91adc0 {
            37440u32.wrapping_mul(n)
        } else if m.bytes.use_budget_estimate() || key <= offset {
            (budget >> 8).wrapping_mul(n)
        } else {
            let sum = self.live.density[base + offset..base + key]
                .iter()
                .fold(0u32, |a, &b| a.wrapping_add(b));
            let mean = sum / (key - offset) as u32;
            if mean < 0x1248 {
                mean.wrapping_mul(n)
            } else {
                let v = mean.wrapping_add(budget >> 8) / 0x1248;
                let k = (budget >> 5) / (mean + 1);
                let factor = DENSITY_FACTOR[(v & 63) as usize]
                    .wrapping_add(k)
                    .wrapping_add(0x3b);
                (mean.wrapping_mul(factor) >> 6).wrapping_mul(n)
            }
        };
        let row = m.token_class[m.token_context().0];
        match_cost = match_cost.wrapping_add(probability(row[token + 1] - row[token], row[5]));
        literal_cost = literal_cost.wrapping_add(probability(row[5] - row[4], row[5]));
        if match_cost < literal_cost {
            return true;
        }
        let mut class = m.state.literal_mode as usize;
        let mut remaining = n.saturating_sub(1);
        for _ in 0..remaining.min(64) {
            class = MAP_CLASS[class & 255] as usize;
            let row = m.token_class[class];
            let cost = probability(row[5] - row[4], row[5]);
            if class == 0 {
                return match_cost < literal_cost.wrapping_add(cost.wrapping_mul(remaining));
            }
            literal_cost = literal_cost.wrapping_add(cost);
            if match_cost < literal_cost {
                return true;
            }
            remaining -= 1;
            if remaining == 0 {
                break;
            }
        }
        match_cost < literal_cost
    }
    pub fn encode(
        &mut self,
        input: &[u8],
        ends: &[u32],
        order: u8,
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        if input.len() > u32::MAX as usize {
            return Err(CodecError::SizeLimitExceeded {
                size: input.len() as u64,
                limit: u32::MAX as u64,
            });
        }
        if ends.windows(2).any(|p| p[0] > p[1])
            || ends.last().is_some_and(|&n| n as usize != input.len())
        {
            return Err(CodecError::InvalidData);
        }
        self.model.prepare(order)?;
        if input.is_empty() {
            return Ok(Vec::new());
        }
        let level = ((order - 40) / 16 + 1) as usize;
        self.search
            .prepare(self.model.history.len(), input.len(), level)?;
        self.live.prepare(input.len())?;
        reset_vec(&mut self.predicted, 131072, 0)?;
        let mut writer = RangeEncoder::new();
        let mut member = 0;
        let mut next = boundary(ends, &mut member, 0, input.len());
        let (selector, mut block_len) = self.live.select(
            &self.model,
            input,
            next,
            0,
            level,
            !context.options.multimedia,
        );
        self.model.encode_escape(&mut writer, selector)?;
        let mut block_base = 0;
        let mut live_end = block_len;
        let mut pending = 0;
        let mut carried = Match::default();
        let mut checkpoint = 0;
        while (self.model.state.output_pos as usize) < input.len() {
            let pos = self.model.state.output_pos as usize;
            if pos >= checkpoint {
                context.progress.update(ProgressEvent {
                    stage: Stage::Compressing(context.options.mode),
                    completed: pos as u64,
                    total: Some(input.len() as u64),
                    packed: writer.len() as u64,
                });
                checkpoint = pos + 65536;
            }
            self.search.include(pos);
            if pos >= next {
                self.model.rebuild_for_encode();
                next = boundary(ends, &mut member, next, input.len());
                let (selector, len) = self.live.select(
                    &self.model,
                    input,
                    next,
                    pos,
                    level,
                    !context.options.multimedia,
                );
                self.model.encode_escape(&mut writer, selector)?;
                block_base = pos;
                block_len = len;
                live_end = pos + len.max(1);
            }
            let in_drain = level < 3 && pending != 0;
            let mut current = carried;
            let mut have = if in_drain {
                pending -= 1;
                false
            } else {
                current.len >= 1
                    && current.distance != u32::MAX
                    && current.distance > 0
                    && current.len <= input.len() - pos
                    && self
                        .model
                        .can_encode_match(current.token, current.distance, current.len)
                    && current.distance != pos as u32
            };
            let mut defer = false;
            if !in_drain {
                let scan = if pos + 1 < input.len() {
                    self.search
                        .scan(input, pos + 1, &self.model.state.recent_distance)
                } else {
                    Match::default()
                };
                if !have {
                    current = Match::default();
                }
                defer = !prefer_current(current, scan);
                carried = scan;
            }
            let mut emit_literal = true;
            if have {
                let accept = self.accept(input, current, level, block_base, block_len);
                emit_literal = !accept;
                if level < 3 && !defer && !accept && current.len >= 2 {
                    pending = (current.len - 2) >> level;
                    carried.len = 0;
                }
                if defer {
                    emit_literal = true;
                }
            }
            if context.options.dictionary == DictionarySetting::Disabled {
                have = false;
                emit_literal = true;
            }
            if have && !emit_literal {
                self.search.include_match(pos, current.len, level);
                self.model.encode_token(&mut writer, current.token)?;
                self.model.encode_match(
                    &mut writer,
                    current.token,
                    current.distance,
                    current.len,
                )?;
                if (current.token == 1 || self.model.state.repeat_run == 0) && current.distance > 1
                {
                    self.predicted[pair(input, pos, current.token)] = current.len as u8;
                }
                self.model.commit_match(current.distance, current.len);
                carried.len = 0;
                let after = self.model.state.output_pos as usize;
                if current.len >= 2 && after < input.len() {
                    carried = self
                        .search
                        .scan(input, after, &self.model.state.recent_distance);
                }
                continue;
            }
            if pos >= live_end {
                let (selector, len) = self.live.select(
                    &self.model,
                    input,
                    next,
                    pos,
                    level,
                    !context.options.multimedia,
                );
                if selector != self.model.state.escape_selector
                    || self.model.state.escape_changed != 0
                {
                    self.model.encode_token(&mut writer, 0)?;
                    self.model.encode_escape(&mut writer, selector)?;
                }
                block_base = pos;
                block_len = len;
                live_end = pos + len.max(1);
            }
            self.model.encode_token(&mut writer, 4)?;
            self.model.encode_literal(&mut writer, input[pos])?;
        }
        let output = writer.finish()?;
        context.progress.update(ProgressEvent {
            stage: Stage::Compressing(context.options.mode),
            completed: input.len() as u64,
            total: Some(input.len() as u64),
            packed: output.len() as u64,
        });
        Ok(output)
    }
}
