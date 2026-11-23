//! Per-encoder block boundaries and multimedia class selection.
use super::{
    block_length::BlockLength,
    mm::*,
    scoring::{ClassScorer, CostArena},
    state::{Multimedia6, Multimedia7, PpmModel},
    tables::*,
};
use crate::{error::CodecError, shared::rangecoder::RangeEncoder};
#[derive(Default)]
pub(crate) struct Selection {
    pub enabled: bool,
    pub bound: usize,
    pub next: usize,
    pub class: usize,
    length: BlockLength,
    scorer: ClassScorer,
    flat: ClassScorer,
    scan: CostArena,
}
fn extent(remaining: usize) -> usize {
    if remaining >= 0x4b00 {
        0x3200
    } else {
        remaining
    }
}
fn family(class: usize, bytes: &[u8]) -> usize {
    match class {
        1 => {
            let bias = bytes
                .iter()
                .map(|&b| if !(64..192).contains(&b) { 1i32 } else { -1 })
                .sum::<i32>();
            5 + usize::from(bias > 0)
        }
        2 => {
            let mut bias = [0i32; 2];
            for (i, &b) in bytes.iter().enumerate() {
                bias[i & 1] += if !(64..192).contains(&b) { 1 } else { -1 };
            }
            7 + usize::from(bias[0] > 0 || bias[1] > 0)
        }
        4 => 9,
        _ => class,
    }
}
fn preferred_family(class: usize, cost: u64, length: usize, totals: &[u32; 5]) -> Option<usize> {
    let per_byte = if length == 0 {
        10
    } else {
        (cost / length as u64 / 0x249).min(10) as u32
    };
    let factor = if class == 1 { 80 } else { 75 } - (10 - per_byte) * 4;
    if class != 0 && class != 3 && factor.wrapping_mul(totals[class]) > totals[0].wrapping_shl(6) {
        return Some(class);
    }
    let mut alternative = 1;
    if totals[2] > totals[alternative] {
        alternative = 2;
    }
    if totals[3] > totals[alternative] {
        alternative = 3;
    }
    if totals[4] > totals[alternative] {
        alternative = 4;
    } else if alternative == 3 {
        return None;
    }
    let factor = if length >= 2048 { 80 } else { 65 } + (10 - per_byte) * 4;
    (totals[alternative].wrapping_shl(6) > factor.wrapping_mul(totals[0])).then_some(alternative)
}
impl Selection {
    pub fn prepare(&mut self, enabled: bool, bound: usize, class: usize) -> Result<(), CodecError> {
        self.enabled = enabled;
        self.bound = bound;
        self.next = 0;
        self.class = class;
        self.length = BlockLength::default();
        self.scorer.prepare()?;
        self.flat.prepare()?;
        self.scan.prepare()
    }
    fn family_cost(
        &mut self,
        model: &PpmModel,
        raw: &[u8],
        position: usize,
        length: usize,
        class: usize,
        budget: u64,
    ) -> Result<u64, CodecError> {
        if !(5..=9).contains(&class) {
            return Err(CodecError::InvalidData);
        }
        self.scan.load(model, class);
        let base = CLS_CTXBASE[class];
        let same = class == model.flag3934 as usize;
        let mut context = if same { model.cls_ctx } else { base };
        let mut previous = if same { model.cls_base } else { 0 };
        let mut negative = if same { model.cls_neg } else { 0 };
        let mut phase = if same { model.cls_phase } else { 0 };
        let mut symbols = model.last_ctx;
        let mut mm6 = if same {
            model.mm6
        } else {
            Multimedia6::default()
        };
        let mut mm7 = if same {
            model.mm7
        } else {
            Multimedia7::default()
        };
        if !same {
            if class >= 7 {
                ppm_mm7_reset(&mut mm7, class as u8);
            } else {
                ppm_mm6_reset(&mut mm6);
            }
        }
        let mut cost = 0u64;
        for &byte in raw
            .get(position..position + length)
            .ok_or(CodecError::InvalidData)?
        {
            let byte = !byte;
            let mut delta = byte.wrapping_sub(previous);
            if negative != 0 {
                delta = delta.wrapping_neg();
            }
            if delta >= 128 {
                negative = u8::from(negative == 0);
            }
            let relative = context.checked_sub(base).ok_or(CodecError::InvalidData)? as usize;
            if relative >= 256 {
                return Err(CodecError::InvalidData);
            }
            let step = *model
                .tstep2
                .get(context as usize)
                .ok_or(CodecError::InvalidData)?;
            cost += u64::from(self.scan.cost(relative, delta, false));
            self.scan.feed(relative, delta, step);
            if cost > budget {
                break;
            }
            if class >= 7 {
                ppm_mm7_update(&mut mm7, phase, byte, delta, negative);
                symbols = symbols.wrapping_add(1);
                phase = symbols % CLS_STRIDE[class];
                ppm_mm7_predict(&mut mm7, phase, &mut previous, &mut negative, &mut context);
            } else {
                ppm_mm6_update(
                    &mut mm6,
                    if class == 5 { byte ^ 128 } else { byte },
                    delta,
                    symbols,
                );
                symbols = symbols.wrapping_add(1);
                ppm_mm6_predict(&mut mm6, symbols, &mut previous, &mut context);
                if class == 5 {
                    previous = previous.wrapping_add(128);
                    context -= 4;
                }
            }
        }
        Ok(cost)
    }
    pub fn initial(
        &mut self,
        raw: &[u8],
        first_size: usize,
        byte_class: bool,
    ) -> Result<(), CodecError> {
        if byte_class && self.enabled && first_size >= 0x3100 {
            self.class = self.flat.select(raw, raw.len().min(0x3100), 0)?.0;
        }
        Ok(())
    }
    pub fn frontier(
        &mut self,
        model: &PpmModel,
        raw: &[u8],
        position: usize,
        ends: &[u32],
    ) -> Result<(), CodecError> {
        if !self.enabled || model.byte_class == 0 || position >= raw.len() {
            return Ok(());
        }
        let mut remaining = raw.len() - position;
        for (i, &end) in ends.iter().enumerate() {
            let start = if i == 0 { 0 } else { ends[i - 1] as usize };
            if start == position {
                if end as usize > position {
                    remaining = end as usize - position;
                }
                break;
            }
        }
        if remaining <= 256 {
            return Ok(());
        }
        let size = extent(raw.len() - position);
        let mut provisional = self.length.clone();
        provisional.roll();
        let length = if size > 256 {
            provisional.scan(&raw[position + 256..position + size])
        } else {
            size
        };
        if position == 0 {
            self.length = provisional.clone();
            self.next = length;
        }
        let (class, cost) =
            self.flat
                .select(&raw[position..position + remaining.max(length)], length, 0)?;
        let mut selected = class;
        if let Some(alternative) = preferred_family(class, cost, length, &provisional.totals) {
            let candidate = family(alternative, &raw[position..position + length]);
            if cost == 0
                || length == 0
                || self.family_cost(model, raw, position, length, candidate, cost)? < cost
            {
                selected = candidate;
            }
        }
        self.class = selected;
        let mut remaining = extent(raw.len() - position);
        if self.bound > position {
            remaining = remaining.min(self.bound - position);
        }
        let length = if position > 0 {
            self.length.roll();
            if remaining > 256 {
                self.length.scan(&raw[position + 256..position + remaining])
            } else {
                remaining
            }
        } else {
            self.next
        };
        self.next = position + length;
        Ok(())
    }
    pub fn node(
        &mut self,
        model: &mut PpmModel,
        writer: &mut RangeEncoder,
        raw: &[u8],
        position: usize,
        context: Option<usize>,
    ) -> Result<(), CodecError> {
        if !self.enabled || position < self.next || position >= raw.len() {
            return Ok(());
        }
        let remaining = extent((raw.len() - position).min(if self.bound > position {
            self.bound - position
        } else {
            raw.len() - position
        }));
        let mapping = [0, 1, 2, 3, 4, 1, 1, 2, 2, 4];
        let initial = mapping[model.flag3934 as usize];
        if model.byte_class == 0 {
            self.next = position + remaining;
            if let Some(ctx) = context
                && initial != model.flag3934 as usize
            {
                model.class_escape(writer, ctx, initial as u8)?;
            }
            return Ok(());
        }
        self.length.roll();
        let length = if remaining > 256 {
            self.length.scan(&raw[position + 256..position + remaining])
        } else {
            remaining
        };
        self.next = position + length;
        let mut prior = 0;
        if position >= 4 {
            prior = u32::from_le_bytes([
                !raw[position - 1],
                !raw[position - 2],
                !raw[position - 3],
                !raw[position - 4],
            ]);
        }
        let mut best = initial;
        let mut budget = u64::from(u32::MAX);
        for class in std::iter::once(initial).chain((0..5).filter(|&c| c != initial)) {
            self.scorer.arena.load(model, class);
            let same = class == model.flag3934 as usize;
            let context = if same {
                model.cls_ctx.saturating_sub(CLS_CTXBASE[class])
            } else {
                0
            };
            let score = self.scorer.candidate(
                &super::scoring::ScoreInput {
                    raw,
                    start: position,
                    length,
                    payload: Some(writer.as_slice()),
                    initial_context: context,
                    previous_context: prior,
                    direction: same && model.cls_neg != 0,
                    model: Some(model),
                },
                class,
                budget,
                false,
            )?;
            if score < budget {
                best = class;
                budget = score;
            }
        }
        let family = preferred_family(best, budget, length, &self.length.totals)
            .map(|cl| family(cl, &raw[position..position + length]));
        let mut selected = family.unwrap_or(best);
        if let Some(ctx) = context
            && (selected != model.flag3934 as usize
                || family.is_some() && budget != 0 && best != model.flag3934 as usize)
        {
            if let Some(class) = family
                && budget != 0
                && self.family_cost(model, raw, position, length, class, budget)? >= budget
            {
                selected = best;
            }
            if selected != model.flag3934 as usize {
                model.class_escape(writer, ctx, selected as u8)?;
            }
        }
        Ok(())
    }
}
