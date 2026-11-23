//! The legacy multimedia models share their algorithm and immutable tables.
//! PPM contexts precede the ALZ context numbers by 254.
use super::super::alz::predictor::Predictor as MultimediaPredictor;
use crate::error::CodecError;
#[derive(Default)]
pub(super) struct Predictor(MultimediaPredictor);
impl Predictor {
    pub fn reset(&mut self) -> Result<(), CodecError> {
        self.0.reset()
    }
    pub fn train(
        &mut self,
        group: usize,
        phase: usize,
        position: u32,
        symbol: u8,
        delta: u8,
        negative: bool,
    ) {
        self.0
            .train(group, phase, position, symbol, delta, negative);
    }
    pub fn predict(
        &mut self,
        group: usize,
        phase: usize,
        position: u32,
    ) -> (u8, usize, Option<bool>) {
        let (symbol, context, direction) = self.0.predict(group, phase, position);
        (symbol, context - 254, direction)
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn multimedia_training_predictions_contexts_and_directions_match_frozen_c() {
        let mut expected =
            include_str!("../../../../../../tests/fixtures/rust-native/legacy04/ppm-predictor.tsv")
                .lines();
        for group in 5..=9 {
            let width = super::super::tables::T43429C[group] as usize;
            let mut model = Predictor::default();
            model.reset().unwrap();
            let mut seed = 0x539df2u32;
            let mut prediction = 0u8;
            let mut negative = false;
            for n in 0u32..8192 {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                let symbol = if n % 8 == 0 {
                    (seed >> 24) as u8
                } else {
                    (n * 13 + (n / 97) * 17) as u8
                };
                let mut delta = symbol.wrapping_sub(prediction);
                if negative {
                    delta = delta.wrapping_neg();
                }
                if delta >= 128 {
                    negative = !negative;
                }
                model.train(group, n as usize % width, n, symbol, delta, negative);
                let (byte, context, direction) =
                    model.predict(group, (n as usize + 1) % width, n + 1);
                prediction = byte;
                if let Some(value) = direction {
                    negative = value;
                }
                let row: Vec<usize> = expected
                    .next()
                    .unwrap()
                    .split('\t')
                    .map(|s| s.parse().unwrap())
                    .collect();
                assert_eq!(
                    (prediction as usize, context, usize::from(negative)),
                    (row[2], row[3], row[4]),
                    "group {group} step {n}"
                );
            }
        }
        assert!(expected.next().is_none());
    }
}
