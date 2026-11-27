//! UHA03 channel prediction, mapped to its PPM frequency contexts.
use super::channels::Predictor as MultimediaPredictor;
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
