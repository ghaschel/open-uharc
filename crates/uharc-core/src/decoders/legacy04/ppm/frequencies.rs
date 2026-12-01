//! Owned legacy PPM frequency planes and Fenwick updates.
use super::tables::T436ED8;
use crate::error::CodecError;

#[derive(Clone)]
pub(super) struct Plane {
    pub counts: [u16; 256],
    pub cumulative: [u16; 256],
    pub escape: u16,
    pub step: u16,
    pub novel_step: u16,
}
impl Default for Plane {
    fn default() -> Self {
        Self {
            counts: [0; 256],
            cumulative: [0; 256],
            escape: 0,
            step: 32,
            novel_step: 16,
        }
    }
}
impl Plane {
    fn add(&mut self, symbol: u8, count: u16) {
        self.counts[symbol as usize] = self.counts[symbol as usize].wrapping_add(count);
        let mut at = symbol.wrapping_add(1);
        while at != 0 {
            self.cumulative[at as usize] = self.cumulative[at as usize].wrapping_add(count);
            at = at.wrapping_add(at.isolate_lowest_one());
        }
        self.cumulative[0] = self.cumulative[0].wrapping_add(count);
    }
    fn rescale(&mut self, context: usize) {
        let mut total = 0u32;
        for frequency in &mut self.counts {
            *frequency = ((u32::from(*frequency) + 1) >> 1) as u16;
            total += u32::from(*frequency);
        }
        self.cumulative[1..].copy_from_slice(&self.counts[..255]);
        self.cumulative[0] = total as u16;
        let mut step = 2;
        while step <= 128 {
            let mut at = 512 - 2 * step;
            while at != 0 {
                self.cumulative[at >> 1] =
                    self.cumulative[at >> 1].wrapping_add(self.cumulative[(at - step) >> 1]);
                at -= 2 * step;
            }
            step *= 2;
        }
        if context < 0x2ff {
            self.escape = (self.escape >> 2) + 1;
        }
    }
}
#[derive(Default)]
pub(super) struct Frequencies {
    pub planes: Vec<Plane>,
}
impl Frequencies {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        self.planes
            .try_reserve(0x30dusize.saturating_sub(self.planes.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.planes.resize(0x30d, Plane::default());
        self.planes.fill(Plane::default());
        for plane in &mut self.planes[0x203..0x2ff] {
            plane.escape = 1;
        }
        for plane in &mut self.planes[0x2f3..0x2fb] {
            plane.step = 10;
        }
        for plane in &mut self.planes[0x2e3..0x2fb] {
            plane.novel_step = 8;
        }
        self.planes[0x200].novel_step = 6;
        self.reset_block();
        Ok(())
    }
    pub fn reset_block(&mut self) {
        for plane in &mut self.planes[..0x203] {
            plane.counts.fill(0);
            plane.cumulative.fill(0);
            plane.escape = 1;
        }
        for plane in &mut self.planes[0x2ff..] {
            plane.counts.fill(8);
            for (sum, pair) in plane.cumulative.iter_mut().zip(T436ED8.as_chunks::<2>().0) {
                *sum = u16::from_le_bytes(*pair) << 3;
            }
        }
        for context in 0x203..0x2ff {
            self.planes[context].rescale(context);
        }
    }
    pub fn update(
        &mut self,
        context: usize,
        fallback: usize,
        symbol: u8,
    ) -> Result<(), CodecError> {
        if context >= 0x2ff || fallback >= self.planes.len() {
            return Err(CodecError::InvalidData);
        }
        let step = self.planes[context].step;
        if self.planes[context].counts[symbol as usize] == 0 {
            let novel_step = self.planes[context].novel_step;
            self.planes[context].escape = self.planes[context].escape.wrapping_add(step);
            self.planes[fallback].add(symbol, novel_step);
            if self.planes[fallback].cumulative[0] >= 0x4000 {
                self.planes[fallback].rescale(fallback);
            }
        }
        if context == 0x200 {
            return Ok(());
        }
        self.planes[context].add(symbol, step);
        if u32::from(self.planes[context].cumulative[0]) + u32::from(self.planes[context].escape)
            >= 0x4000
        {
            self.planes[context].rescale(context);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn fingerprint(model: &Frequencies) -> u64 {
        let mut hash = 14695981039346656037u64;
        let mut fold = |word: u16| {
            for byte in word.to_le_bytes() {
                hash = (hash ^ u64::from(byte)).wrapping_mul(1099511628211);
            }
        };
        for plane in &model.planes {
            for &value in &plane.cumulative {
                fold(value);
            }
        }
        for plane in &model.planes {
            for &value in &plane.counts {
                fold(value);
            }
        }
        for plane in &model.planes[..0x2ff] {
            fold(plane.escape);
        }
        hash
    }
    #[test]
    fn initialization_updates_rescaling_and_special_order_match_frozen_c() {
        let mut model = Frequencies::default();
        for line in include_str!(
            "../../../../../../tests/fixtures/rust-native/legacy04/ppm-frequencies.tsv"
        )
        .lines()
        {
            let fields: Vec<_> = line.split('\t').collect();
            let context: usize = fields[0].parse().unwrap();
            let fallback = fields[1].parse().unwrap();
            let expected: Vec<_> = fields[2..]
                .iter()
                .map(|s| u64::from_str_radix(s, 16).unwrap())
                .collect();
            model.prepare().unwrap();
            assert_eq!(
                fingerprint(&model),
                expected[0],
                "initial context {context}"
            );
            let mut seed = 0x539df2u32;
            let mut step = 1;
            for n in 0..8192 {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                let symbol = if n % 4 == 0 { seed >> 24 } else { n % 13 } as u8;
                model.update(context, fallback, symbol).unwrap();
                if [255, 2047, 8191].contains(&n) {
                    assert_eq!(
                        fingerprint(&model),
                        expected[step],
                        "context {context} after {} symbols",
                        n + 1
                    );
                    step += 1;
                }
            }
        }
    }
    #[test]
    fn rescale_rounding_wrapped_trees_and_escape_match_linear_oracle() {
        let values = [0u16, 1, 2, 3, 15, 16, 17, 32767, 32768, 65534, 65535];
        for context in [0, 0x2ff] {
            let mut expected = std::array::from_fn(|i| values[i % values.len()]);
            let mut plane = Plane {
                counts: expected,
                escape: 65535,
                ..Plane::default()
            };
            let mut escape = 65535u16;
            for _ in 0..17 {
                expected = expected.map(|x| x / 2 + x % 2);
                if context < 0x2ff {
                    escape = escape / 4 + 1;
                }
                plane.rescale(context);
                assert_eq!(plane.counts, expected);
                assert_eq!(plane.escape, escape);
                for i in 0usize..256 {
                    let span = if i == 0 {
                        &expected[..]
                    } else {
                        &expected[i - i.isolate_lowest_one()..i]
                    };
                    assert_eq!(
                        plane.cumulative[i],
                        (span.iter().map(|&x| u32::from(x)).sum::<u32>() % 65536) as u16
                    );
                }
            }
        }
    }
}
