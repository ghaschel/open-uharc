//! Literal scorer with per-instance Fenwick rows and escape seed banks.
//! The pre-update cost, 16-bit wrapping and commit order match `alz_arena_c4.c`.
use super::{storage::ArenaStorage, tables::PROBABILITY_COST};
use crate::error::CodecError;
pub const ROWS: usize = 1025;
#[derive(Clone, Copy)]
struct Row {
    freq: [u16; 256],
    bit: [u16; 256],
    escape: u16,
    budget: u32,
}
impl Row {
    const EMPTY: Self = Self {
        freq: [0; 256],
        bit: [0; 256],
        escape: 1,
        budget: 256,
    };
    fn seed() -> Self {
        let mut row = Self {
            freq: [4; 256],
            bit: [0; 256],
            escape: 0,
            budget: 0,
        };
        row.bit[0] = 1024;
        row
    }
    fn increase(&mut self, symbol: u8, increment: u16) {
        self.freq[symbol as usize] = self.freq[symbol as usize].wrapping_add(increment);
        let mut index = usize::from(symbol) + 1;
        while index < 256 {
            self.bit[index] = self.bit[index].wrapping_add(increment);
            index += index.isolate_lowest_one();
        }
        self.bit[0] = self.bit[0].wrapping_add(increment);
    }
    fn commit(&mut self) {
        let mut sum = 0u32;
        for frequency in &mut self.freq {
            *frequency = if *frequency > 16 { *frequency >> 1 } else { 0 };
            sum += u32::from(*frequency);
        }
        self.bit[1..].copy_from_slice(&self.freq[..255]);
        self.bit[0] = sum as u16;
        let mut stride = 1;
        while stride <= 64 {
            let mut index = 256 - 2 * stride;
            while index > 0 {
                self.bit[index] = self.bit[index].wrapping_add(self.bit[index - stride]);
                index -= 2 * stride;
            }
            stride *= 2;
        }
        self.escape = self.escape.wrapping_add(1) >> 1;
        self.budget = (u32::from(sum as u16) + u32::from(self.escape)) << 8;
    }
}
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct ArenaStats {
    pub cold: u32,
    pub hot: u32,
    pub commits: u32,
    pub seeds: u32,
    pub special_seeds: u32,
}
pub struct LiteralArena {
    rows: ArenaStorage<Row>,
    seed: Row,
    special_seed: Row,
    special_pending: bool,
    stats: ArenaStats,
}
impl LiteralArena {
    pub fn new() -> Result<Self, CodecError> {
        let mut rows = ArenaStorage::new();
        rows.try_grow_to(ROWS, || Ok(Row::EMPTY))?;
        Ok(Self {
            rows,
            seed: Row::seed(),
            special_seed: Row::seed(),
            special_pending: false,
            stats: ArenaStats::default(),
        })
    }
    pub fn reset(&mut self) {
        self.rows.as_mut_slice().fill(Row::EMPTY);
        self.seed = Row::seed();
        self.special_seed = Row::seed();
        self.special_pending = false;
        self.stats = ArenaStats::default();
    }
    pub fn mark_special(&mut self) {
        self.special_pending = true;
    }
    pub fn stats(&self) -> ArenaStats {
        self.stats
    }
    pub fn seed_total(&self) -> u16 {
        self.seed.bit[0]
    }
    pub fn score(&self, row: usize, symbol: u8, escape: Option<u8>) -> Result<u32, CodecError> {
        let row = self.rows.get(row).ok_or(CodecError::InvalidData)?;
        let cell = row.freq[symbol as usize];
        let excluded = escape.map_or(0, |s| u32::from(row.freq[s as usize]));
        if cell != 0 {
            return Ok(cost(
                u32::from(cell),
                (u32::from(row.bit[0]) + u32::from(row.escape)).wrapping_sub(excluded),
            ));
        }
        let remaining = u32::from((u32::from(row.bit[0]).wrapping_sub(excluded)) as u16);
        let first = if remaining != 0 {
            cost(u32::from(row.escape), remaining + u32::from(row.escape))
        } else {
            0
        };
        let mut present = u32::from(self.seed.bit[0]);
        if row.bit[0] != 0 {
            for (i, &value) in row.freq.iter().enumerate() {
                if value != 0 {
                    present = present.wrapping_sub(u32::from(self.seed.freq[i]));
                }
            }
        }
        let excluded_seed = escape
            .filter(|&s| row.freq[s as usize] == 0)
            .map_or(0, |s| u32::from(self.seed.freq[s as usize]));
        Ok(first.wrapping_add(cost(
            u32::from(self.seed.freq[symbol as usize]),
            u32::from(present.wrapping_sub(excluded_seed) as u16),
        )))
    }
    pub fn event(&mut self, row: usize, symbol: u8, escape: Option<u8>) -> Result<u32, CodecError> {
        let predicted = self.score(row, symbol, escape)?;
        let row = self.rows.get_mut(row).ok_or(CodecError::InvalidData)?;
        let cell = row.freq[symbol as usize];
        if cell == 0 {
            self.stats.cold = self.stats.cold.wrapping_add(1);
        } else {
            self.stats.hot = self.stats.hot.wrapping_add(1);
        }
        if cell == 0 && self.special_pending {
            self.special_pending = false;
            self.special_seed.increase(symbol, 6);
            self.stats.special_seeds = self.stats.special_seeds.wrapping_add(1);
        }
        row.budget = row
            .budget
            .wrapping_sub(u32::from(row.escape) + u32::from(cell));
        if cell == 0 {
            self.seed.increase(symbol, 16);
            self.stats.seeds = self.stats.seeds.wrapping_add(1);
            row.escape = row.escape.wrapping_add(32);
        }
        row.increase(symbol, 32);
        if u32::from(row.bit[0]) + u32::from(row.escape) >= 0x4000 || row.budget > i32::MAX as u32 {
            row.commit();
            self.stats.commits = self.stats.commits.wrapping_add(1);
        }
        Ok(predicted)
    }
    pub fn commit(&mut self, row: usize) {
        if let Some(row) = self.rows.get_mut(row) {
            row.commit();
        }
    }
}
fn cost(frequency: u32, total: u32) -> u32 {
    let index = (frequency << 14)
        .checked_div(total)
        .unwrap_or(16384)
        .min(16384);
    u32::from(PROBABILITY_COST[index as usize])
}
