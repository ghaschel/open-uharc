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
    fn masked_mass_matches_independent_set_union_at_lane_boundaries() {
        for rotation in 0..32 {
            for density in [0, 1, 7, 8, 15, 16, 31, 32, 127, 128, 255, 256] {
                let context = std::array::from_fn(|i| {
                    if (i + rotation) % 256 < density {
                        [1, 255, 256, 32768, 65535][i % 5]
                    } else {
                        0
                    }
                });
                let fallback =
                    std::array::from_fn(|i| [0, 1, 32767, 32768, 65534, 65535][(i + rotation) % 6]);
                for length in [0, 1, 4, 7, 8, 15, 16, 17, 24, 31, 32, 33, 255, 256] {
                    let mut excluded = Vec::new();
                    for i in 0..length {
                        let symbol = ((i + rotation) % 256) as u8;
                        excluded.extend([symbol, symbol]);
                    }
                    // Set union is independent of the implementation's prefix
                    // duplicate checks and the row-building helper.
                    let mut removed = context.map(|count| count != 0);
                    for &symbol in &excluded {
                        removed[usize::from(symbol)] = true;
                    }
                    let expected: u64 = (0..256)
                        .filter(|&i| removed[i])
                        .map(|i| u64::from(fallback[i]))
                        .sum();
                    assert_eq!(
                        u64::from(novel_excluded_mass(&context, &fallback, &excluded)),
                        expected
                    );
                    excluded.reverse();
                    assert_eq!(
                        u64::from(novel_excluded_mass(&context, &fallback, &excluded)),
                        expected
                    );
                }
            }
        }
    }

    #[test]
    fn masked_mass_widens_each_lane_before_reduction() {
        for symbol in 0..256 {
            for present in [1, 255, 256, 32768, 65535] {
                let mut context = [0; 256];
                context[symbol] = present;
                let fallback = [u16::MAX; 256];
                let other = ((symbol + 1) % 256) as u8;
                assert_eq!(novel_excluded_mass(&context, &fallback, &[]), 65535);
                assert_eq!(
                    novel_excluded_mass(&context, &fallback, &[other, other, symbol as u8]),
                    131070
                );
            }
        }
        let all: Vec<_> = (0..=255).collect();
        assert_eq!(
            novel_excluded_mass(&[0; 256], &[65535; 256], &all),
            16776960
        );
    }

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
