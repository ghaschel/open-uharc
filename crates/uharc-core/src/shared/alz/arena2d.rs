//! Delta scorer model. WORD counters and wrapping budgets match UHARC 0.6b.
//! Based on the reconstructed `alz_arena2d.c`; reference vectors cover both
//! pre-update probabilities and the rescale sequence.
use super::tables::PROBABILITY_COST;
pub const ROWS: usize = 512;
const RESCALE: u32 = 0x4000;

/// Inline, independently owned tables. Encoder snapshots copy values, never
/// shared allocations. Large collections belong in `ArenaStorage`.
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct DeltaArena {
    pub freq: [u16; 131072],
    pub total: [u16; 512],
    pub counter: [u16; 512],
    pub promo: [u16; 512],
    pub aging: [u32; 512],
    pub mtot: [u32; 512],
    /// Historical modes: 0 = threshold, 1 = budget, 2 = root plus master total.
    pub aging_on: i32,
}
impl DeltaArena {
    pub fn new(increment: u16) -> Self {
        Self {
            freq: [0; 131072],
            total: [1; 512],
            counter: [1; 512],
            promo: [increment; 512],
            aging: [256; 512],
            mtot: [1; 512],
            aging_on: 0,
        }
    }
    pub fn reset(&mut self, increment: u16) {
        self.freq.fill(0);
        self.total.fill(1);
        self.counter.fill(1);
        self.promo.fill(increment);
        self.aging.fill(256);
        self.mtot.fill(1);
        self.aging_on = 0;
    }
    pub fn set_increment(&mut self, row: u32, increment: u16) {
        if let Some(value) = self.promo.get_mut(row as usize) {
            *value = increment;
        }
    }
    pub fn frequency(&self, row: u32, delta: u32) -> u32 {
        u32::from(self.freq[(row.min(511) as usize) * 256 + (delta & 255) as usize])
    }
    pub fn rescale(&mut self, row: u32) {
        if row >= ROWS as u32 {
            return;
        }
        let row = row as usize;
        let mut sum = 0u32;
        for value in &mut self.freq[row * 256..(row + 1) * 256] {
            *value >>= 1;
            sum += u32::from(*value);
        }
        self.counter[row] = (self.counter[row] >> 2) + 1;
        self.total[row] = sum.wrapping_add(u32::from(self.counter[row])) as u16;
    }
    pub fn rescale_master(&mut self, row: u32) {
        if row >= ROWS as u32 {
            return;
        }
        self.decay_master_row(row as usize);
    }
    fn decay_master_row(&mut self, row: usize) -> u32 {
        let mut sum = 0u32;
        for value in &mut self.freq[row * 256..(row + 1) * 256] {
            *value = if *value > 16 { *value >> 1 } else { 0 };
            sum += u32::from(*value);
        }
        self.total[row] = sum as u16;
        sum
    }
    /// Returns probability and total from BEFORE learning this symbol.
    pub fn score(&mut self, row: u32, delta: u32) -> (u32, u32) {
        let row = row.min(511) as usize;
        let index = row * 256 + (delta & 255) as usize;
        let total = u32::from(self.total[row]);
        let frequency = self.freq[index];
        let increment = self.promo[row];
        let numerator = if frequency == 0 {
            self.counter[row]
        } else {
            frequency
        };
        self.freq[index] = frequency.wrapping_add(increment);
        if frequency == 0 {
            self.counter[row] = self.counter[row].wrapping_add(increment);
            self.total[row] = self.total[row].wrapping_add(increment);
        }
        self.total[row] = self.total[row].wrapping_add(increment);
        let probability = (u32::from(numerator) << 14)
            .checked_div(total)
            .unwrap_or(16384)
            .min(16384);
        if u32::from(self.total[row]) >= RESCALE {
            self.rescale(row as u32);
        }
        (probability, total)
    }
    pub fn cost(&mut self, row: u32, delta: u32) -> u32 {
        u32::from(PROBABILITY_COST[self.score(row, delta).0 as usize])
    }
    /// Returns whether budget-mode halving occurred (for the legacy diagnostic
    /// adapter). Diagnostic counters are not shared by core model instances.
    pub fn learn_master(&mut self, row: u32, delta: u32) -> bool {
        let row = row.min(511) as usize;
        let index = row * 256 + (delta & 255) as usize;
        let frequency = self.freq[index];
        let increment = self.promo[row];
        if self.aging_on != 0 {
            self.aging[row] =
                self.aging[row].wrapping_sub(self.mtot[row].wrapping_add(u32::from(frequency)));
        }
        self.freq[index] = frequency.wrapping_add(increment);
        if frequency == 0 {
            self.counter[row] = self.counter[row].wrapping_add(increment);
            self.total[row] = self.total[row].wrapping_add(increment);
            if self.aging_on != 0 {
                self.mtot[row] = self.mtot[row].wrapping_add(u32::from(increment));
            }
        }
        self.total[row] = self.total[row].wrapping_add(increment);
        if self.aging_on != 0 {
            let sum: u32 = self.freq[row * 256..(row + 1) * 256]
                .iter()
                .map(|&v| u32::from(v))
                .sum();
            if sum.wrapping_add(self.mtot[row]) >= RESCALE
                || (self.aging_on != 2 && (self.aging[row] as i32) < 0)
            {
                let residual_sum = self.decay_master_row(row);
                self.mtot[row] = self.mtot[row].wrapping_add(1) >> 1;
                if self.aging_on != 2 {
                    self.aging[row] = self.mtot[row].wrapping_add(residual_sum) << 8;
                    return true;
                }
            }
        } else if u32::from(self.total[row]) >= RESCALE {
            self.rescale_master(row as u32);
        }
        false
    }
}
