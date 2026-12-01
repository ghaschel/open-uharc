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

/// Fuse masking, storing, and widened sums for the legacy LZP decoders.
/// This loop vectorizes inside their callers, where the separate row builder
/// becomes a scalar loop on the measured ARM64 toolchain. Other callers keep
/// `novel_weights`, since their archive measurements did not justify this path.
pub(crate) fn novel_weights_fused(
    context: &[u16; 256],
    fallback: &[u16; 256],
    excluded: &[u8],
) -> ([u16; 256], u32, u32) {
    let mut weights = [0u16; 256];
    let mut eligible = 0u32;
    let mut total = 0u32;
    for ((out, &present), &weight) in weights.iter_mut().zip(context).zip(fallback) {
        let selected = if present == 0 { weight } else { 0 };
        *out = selected;
        eligible += u32::from(selected);
        total += u32::from(weight);
    }
    // Sum removals positively, zeroing each lane so duplicates count once.
    // A subtraction recurrence was miscompiled by the measured toolchain.
    let mut removed = 0u32;
    for &symbol in excluded {
        let i = usize::from(symbol);
        removed += u32::from(weights[i]);
        weights[i] = 0;
    }
    eligible -= removed;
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

/// Find a fallback interval in descending order without changing wrap semantics.
pub(crate) fn descending_symbol<const WRAP: bool>(
    row: &[u16; 256],
    point: u32,
) -> Option<(usize, u32, u32)> {
    let mut low = 0;
    let mut limit = 0;
    // Keep block reductions separate from resolution so they vectorize.
    for (index, block) in row.as_chunks::<16>().0.iter().enumerate().rev() {
        let mass: u32 = block.iter().map(|&f| u32::from(f)).sum();
        let end = low + mass;
        if (!WRAP || end <= 65535) && point >= end {
            low = end;
        } else {
            limit = (index + 1) * 16;
            break;
        }
    }
    // A wrapping block can have no hit for an invalid point. Continue through
    // the remaining prefix to preserve the original scalar search in that case.
    for symbol in (0..limit).rev() {
        let width = u32::from(row[symbol]);
        if point < low + width {
            return Some((symbol, low, width));
        }
        low = if WRAP {
            (low + width) & 65535
        } else {
            low + width
        };
    }
    None
}

/// Keep block reduction and resolution together for callers whose archive
/// measurements favor scalar load reuse over the detached vector reduction.
pub(crate) fn descending_symbol_scalar_blocks<const WRAP: bool>(
    row: &[u16; 256],
    point: u32,
) -> Option<(usize, u32, u32)> {
    let mut low = 0;
    for (index, block) in row.as_chunks::<16>().0.iter().enumerate().rev() {
        let mass: u32 = block.iter().map(|&f| u32::from(f)).sum();
        let end = low + mass;
        if (!WRAP || end <= 65535) && point >= end {
            low = end;
            continue;
        }
        for (lane, &weight) in block.iter().enumerate().rev() {
            let f = u32::from(weight);
            if point < low + f {
                return Some((index * 16 + lane, low, f));
            }
            low = if WRAP { (low + f) & 65535 } else { low + f };
        }
    }
    None
}

#[cfg(test)]
mod tests {
    use super::{novel_excluded_mass, novel_weights, novel_weights_fused};

    fn search_for_test(row: &[u16; 256], point: u32, wrap: bool) -> Option<(usize, u32, u32)> {
        let vector = if wrap {
            super::descending_symbol::<true>(row, point)
        } else {
            super::descending_symbol::<false>(row, point)
        };
        let scalar = if wrap {
            super::descending_symbol_scalar_blocks::<true>(row, point)
        } else {
            super::descending_symbol_scalar_blocks::<false>(row, point)
        };
        assert_eq!(scalar, vector);
        vector
    }
    #[test]
    fn descending_search_matches_wide_intervals_at_every_block_edge() {
        for rotation in 0..16 {
            for density in [0, 1, 16, 127, 256] {
                let mut row = std::array::from_fn(|s| {
                    if (s + rotation) % 256 < density {
                        [0, 1, 255, 32768, 65535][s % 5]
                    } else {
                        0
                    }
                });
                for excluded in [0, 15, 16, 127, 128, 255, 15] {
                    row[excluded] = 0;
                }
                let total: u64 = row.iter().map(|&f| u64::from(f)).sum();
                let mut points = vec![0, 65535, 65536, u32::MAX, total as u32];
                for symbol in 0..256 {
                    let low: u64 = row[symbol + 1..].iter().map(|&f| u64::from(f)).sum();
                    for point in [
                        low,
                        (low + u64::from(row[symbol])).saturating_sub(1),
                        low + u64::from(row[symbol]),
                    ] {
                        points.push(point as u32);
                        points.push((point & 65535) as u32);
                    }
                }
                for wrap in [false, true] {
                    for &point in &points {
                        let expected = (0..256).rev().find_map(|symbol| {
                            let suffix: u64 = row[symbol + 1..].iter().map(|&f| u64::from(f)).sum();
                            let low = if wrap { suffix & 65535 } else { suffix };
                            let width = u64::from(row[symbol]);
                            (u64::from(point) < low + width).then_some((
                                symbol,
                                low as u32,
                                width as u32,
                            ))
                        });
                        assert_eq!(search_for_test(&row, point, wrap), expected);
                    }
                }
            }
        }
    }

    #[test]
    fn descending_search_does_not_skip_across_accumulator_wrap() {
        let mut row = [0u16; 256];
        row[255] = 32768;
        row[254] = 32768;
        row[0] = 1;
        assert_eq!(search_for_test(&row, 32767, true), Some((255, 0, 32768)));
        assert_eq!(
            search_for_test(&row, 32768, true),
            Some((254, 32768, 32768))
        );
        assert_eq!(
            search_for_test(&row, 65535, true),
            Some((254, 32768, 32768))
        );
        assert_eq!(search_for_test(&row, 65536, true), None);
        assert_eq!(search_for_test(&row, 65536, false), Some((0, 65536, 1)));
        assert_eq!(search_for_test(&row, 65537, false), None);
        assert_eq!(search_for_test(&[0; 256], 0, true), None);
    }
    #[test]
    fn fallback_row_matches_set_union_in_every_lane() {
        use std::collections::BTreeSet;

        for rotation in 0..16 {
            for density in [0, 1, 15, 16, 127, 255, 256] {
                let context = std::array::from_fn(|i| {
                    if (i + rotation) % 256 < density {
                        [1, 255, 256, 32768, 65535][i % 5]
                    } else {
                        0
                    }
                });
                let fallback =
                    std::array::from_fn(|i| [0, 1, 32767, 32768, 65534, 65535][(i + rotation) % 6]);
                for length in [0, 1, 4, 7, 8, 15, 16, 17, 31, 32, 33, 255, 256] {
                    let excluded: Vec<_> = (0..length)
                        .flat_map(|i| [((i + rotation) % 256) as u8; 2])
                        .collect();
                    let removed: BTreeSet<_> = context
                        .iter()
                        .enumerate()
                        .filter_map(|(i, &count)| (count != 0).then_some(i))
                        .chain(excluded.iter().map(|&s| usize::from(s)))
                        .collect();
                    let mut expected = fallback;
                    for &symbol in &removed {
                        expected[symbol] = 0;
                    }
                    let all: u64 = fallback.iter().map(|&f| u64::from(f)).sum();
                    let removed_mass: u64 = removed.iter().map(|&i| u64::from(fallback[i])).sum();
                    for exclusions in [excluded.clone(), excluded.iter().rev().copied().collect()] {
                        for build in [novel_weights, novel_weights_fused] {
                            let (row, eligible, total) = build(&context, &fallback, &exclusions);
                            assert_eq!(row, expected);
                            assert_eq!(u64::from(eligible), all - removed_mass);
                            assert_eq!(u64::from(total), all);
                        }
                    }
                }
            }
        }
    }

    #[test]
    fn fallback_row_extremes_keep_totals_wide_and_exclusions_idempotent() {
        let all: Vec<_> = (0..=255).flat_map(|s| [s, s]).collect();
        for build in [novel_weights, novel_weights_fused] {
            for context in [[0; 256], [1; 256], [32768; 256], [65535; 256]] {
                assert_eq!(build(&context, &[0; 256], &all), ([0; 256], 0, 0));
                assert_eq!(
                    build(&context, &[65535; 256], &all),
                    ([0; 256], 0, 16_776_960)
                );
            }
            assert_eq!(
                build(&[0; 256], &[65535; 256], &[]),
                ([65535; 256], 16_776_960, 16_776_960)
            );
            let (row, eligible, total) = build(&[0; 256], &[65535; 256], &[0, 0, 255, 255]);
            assert_eq!((row[0], row[1], row[254], row[255]), (0, 65535, 65535, 0));
            assert_eq!((eligible, total), (16_645_890, 16_776_960));
        }
    }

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
