//! Rolling model costs and deferred frequency updates for a literal.
use super::frequencies::Frequencies;
use crate::{decoders::legacy03::range::RangeDecoder, error::CodecError};
pub(super) fn blend(old: u32, cost: u32) -> u32 {
    (old.wrapping_mul(31) >> 5).wrapping_add(cost)
}
#[derive(Clone, Copy, Default)]
struct Update {
    context: usize,
    fallback: usize,
    symbol: u8,
}
pub(super) struct Prices {
    pub direct: [u32; 2],
    pub contextual: [u32; 2],
    pub predictor: u32,
    pub cascade: u32,
    pub fallback_cost: u32,
    recent: [u32; 256],
    total: u32,
    cursor: u8,
    pending: [Update; 4],
    count: usize,
}
impl Default for Prices {
    fn default() -> Self {
        Self {
            direct: [0; 2],
            contextual: [0; 2],
            predictor: 0,
            cascade: 0,
            fallback_cost: 0,
            recent: [0x9240; 256],
            total: 0x91adc0,
            cursor: 255,
            pending: [Update::default(); 4],
            count: 0,
        }
    }
}
impl Prices {
    pub fn begin(&mut self) {
        self.count = 0;
        self.fallback_cost = 0;
    }
    fn enqueue(&mut self, context: usize, fallback: usize, symbol: u8) -> Result<(), CodecError> {
        *self
            .pending
            .get_mut(self.count)
            .ok_or(CodecError::InvalidData)? = Update {
            context,
            fallback,
            symbol,
        };
        self.count += 1;
        Ok(())
    }
    pub fn apply(&mut self, frequencies: &mut Frequencies) -> Result<(), CodecError> {
        for update in self.pending[..self.count].iter().rev() {
            frequencies.update(update.context, update.fallback, update.symbol)?;
        }
        self.count = 0;
        Ok(())
    }
    pub fn record(
        &mut self,
        frequencies: &Frequencies,
        context: usize,
        fallback: usize,
        symbol: u8,
        excluded: &[u8],
    ) -> Result<(), CodecError> {
        let cost = frequencies.symbol_price(context, fallback, symbol, excluded)?;
        self.enqueue(context, fallback, symbol)?;
        let slot = usize::from(fallback == 0x2fd);
        self.direct[slot] = blend(self.direct[slot], cost);
        self.contextual[slot] = blend(self.contextual[slot], cost);
        Ok(())
    }
    pub fn decode(
        &mut self,
        frequencies: &Frequencies,
        reader: &mut RangeDecoder<'_>,
        context: usize,
        fallback: usize,
        excluded: &[u8],
        record_fallback: bool,
    ) -> Result<u8, CodecError> {
        let slot = usize::from(fallback == 0x2fd);
        self.cursor = self.cursor.wrapping_add(1);
        self.total = self.total.wrapping_sub(self.recent[self.cursor as usize]);
        let (symbol, contextual, direct, charged) = if !(0x6d4250..0xfeff01).contains(&self.total) {
            let (symbol, cost) = frequencies.decode_symbol(reader, context, fallback, excluded)?;
            (symbol, cost, cost, cost)
        } else if self.total < 0x91adc0 {
            let (symbol, contextual, direct) = if self.direct[slot] < self.contextual[slot] {
                let (symbol, direct) =
                    frequencies.decode_symbol(reader, 0x200, 0x2fe + slot, excluded)?;
                let contextual = frequencies.symbol_price(context, fallback, symbol, excluded)?;
                (symbol, contextual, direct)
            } else {
                let (symbol, contextual) =
                    frequencies.decode_symbol(reader, context, fallback, excluded)?;
                let direct = frequencies.symbol_price(0x200, 0x2fe + slot, symbol, excluded)?;
                (symbol, contextual, direct)
            };
            self.enqueue(0x200, 0x2fe + slot, symbol)?;
            let charged = if self.direct[slot] < self.contextual[slot] {
                direct
            } else {
                contextual
            };
            (symbol, contextual, direct, charged)
        } else {
            let symbol = reader.uniform(256)? as u8;
            let cost = frequencies.symbol_price(context, fallback, symbol, excluded)?;
            (symbol, cost, cost, 0x9240)
        };
        if record_fallback {
            self.fallback_cost = self.fallback_cost.wrapping_add(charged);
        }
        self.enqueue(context, fallback, symbol)?;
        self.recent[self.cursor as usize] = direct;
        self.total = self.total.wrapping_add(direct);
        self.direct[slot] = blend(self.direct[slot], direct);
        self.contextual[slot] = blend(self.contextual[slot], contextual);
        Ok(symbol)
    }
}
