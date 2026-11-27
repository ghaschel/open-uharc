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

/// Fallback mass removed by the current context or exclusion list. Cost-only
/// queries need this sum, so avoid constructing and summing a masked row.
pub(crate) fn novel_excluded_mass(
    context: &[u16; 256],
    fallback: &[u16; 256],
    excluded: &[u8],
) -> u32 {
    let mut mass = context
        .iter()
        .zip(fallback)
        .map(|(&present, &weight)| if present != 0 { u32::from(weight) } else { 0 })
        .sum::<u32>();
    for (index, &symbol) in excluded.iter().enumerate() {
        if context[symbol as usize] == 0 && !excluded[..index].contains(&symbol) {
            mass += u32::from(fallback[symbol as usize]);
        }
    }
    mass
}

#[cfg(test)]
mod tests {
    use super::{novel_excluded_mass, novel_weights};

    #[test]
    fn excluded_mass_empty_dense_and_full_exclusion_extremes() {
        let empty = [0; 256];
        let dense = [1; 256];
        let fallback = [u16::MAX; 256];
        let all: Vec<u8> = (0..=255).collect();
        assert_eq!(novel_excluded_mass(&empty, &fallback, &[]), 0);
        assert_eq!(novel_excluded_mass(&dense, &fallback, &[]), 16_776_960);
        assert_eq!(novel_excluded_mass(&empty, &fallback, &all), 16_776_960);
        assert_eq!(novel_excluded_mass(&dense, &fallback, &all), 16_776_960);
        assert_eq!(
            novel_excluded_mass(&empty, &fallback, &[0, 0, 255, 255]),
            131_070
        );
        assert_eq!(novel_excluded_mass(&dense, &[0; 256], &all), 0);
    }

    #[test]
    fn excluded_mass_matches_materialized_weights_with_duplicates_and_large_totals() {
        let mut seed = 1u32;
        for case in 0..256 {
            let mut context = [0u16; 256];
            let mut fallback = [0u16; 256];
            for symbol in 0..256 {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                context[symbol] = if case == 0 || seed & 3 == 0 { 0 } else { 1 };
                fallback[symbol] = if case <= 1 {
                    u16::MAX
                } else {
                    (seed >> 16) as u16
                };
            }
            for excluded in [
                &[][..],
                &[0][..],
                &[255][..],
                &[0, 0, 255, 255, 3, 17, 3][..],
                &(0..24).collect::<Vec<u8>>(),
            ] {
                let (_, eligible, total) = novel_weights(&context, &fallback, excluded);
                assert_eq!(
                    novel_excluded_mass(&context, &fallback, excluded),
                    total - eligible
                );
            }
        }
    }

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
