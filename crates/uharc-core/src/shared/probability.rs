//! Integer probability kernels shared by the legacy entropy decoders.

/// Keep fallback weights only for symbols absent from the current context and
/// exclusion list. Return the masked row and exact totals, before 16-bit coding.
pub fn novel_weights(
    context: &[u16; 256],
    fallback: &[u16; 256],
    excluded: &[u8],
) -> ([u16; 256], u32, u32) {
    let mut weights = std::array::from_fn(|i| if context[i] == 0 { fallback[i] } else { 0 });
    for &symbol in excluded {
        weights[usize::from(symbol)] = 0;
    }
    let eligible = weights.iter().map(|&weight| u32::from(weight)).sum();
    let total = fallback.iter().map(|&weight| u32::from(weight)).sum();
    (weights, eligible, total)
}

#[cfg(test)]
mod tests {
    use super::novel_weights;

    #[test]
    fn excludes_duplicates_once_and_sums_without_sixteen_bit_wrapping() {
        let mut context = [0; 256];
        context[3] = 1;
        let fallback = [u16::MAX; 256];
        let (row, eligible, total) = novel_weights(&context, &fallback, &[2, 2, 3, 255]);
        assert_eq!((row[2], row[3], row[255]), (0, 0, 0));
        assert_eq!(row[4], u16::MAX);
        assert_eq!(eligible, 253 * 65_535);
        assert_eq!(total, 256 * 65_535);
    }
}
