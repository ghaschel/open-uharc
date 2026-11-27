mod frozen;
use super::*;
use crate::shared::rangecoder::RangeEncoder;

fn same_model(actual: &Lzp, expected: &frozen::Lzp) {
    macro_rules! same {
        ($($field:ident),*) => {$(assert_eq!(actual.$field, expected.$field, stringify!($field));)*};
    }
    same!(
        lengths, pairs, dictionary, counts, escapes, decisions, state, position, context, excluded,
        matched, run, distance, threshold
    );
    assert_eq!(actual.hashes.len(), expected.hashes.len());
    for (a, b) in actual.hashes.iter().zip(&expected.hashes) {
        assert_eq!((a.position, a.context), (b.position, b.context));
    }
    assert_summaries(actual);
    for (a, b) in actual.frequencies.iter().zip(&expected.frequencies) {
        assert_eq!(a[0], b[0]);
    }
}

fn assert_summaries(model: &Lzp) {
    for (tree, row) in model.frequencies.iter().zip(&model.counts) {
        assert_eq!(tree[0], row.iter().copied().fold(0u16, u16::wrapping_add));
        for (group, &mass) in tree.iter().enumerate() {
            let sum = row[group * 16..]
                .iter()
                .copied()
                .fold(0u16, u16::wrapping_add);
            assert_eq!(mass, sum);
        }
    }
}

#[test]
fn every_group_update_preserves_neighbors_and_wrapping_counts() {
    // Catch masks covering the wrong group, missed tails, and saturating adds.
    for symbol in 0..256 {
        for amount in [0u16, 1, 16, 32, 128, 32768, 65535] {
            let counts = std::array::from_fn(|i| [0u16, 1, 32767, 65535][i % 4]);
            let groups = std::array::from_fn(|g| {
                (counts[g * 16..].iter().map(|&x| u32::from(x)).sum::<u32>() % 65536) as u16
            });
            let mut model = Lzp {
                counts: vec![counts; 3],
                frequencies: vec![groups; 3],
                ..Lzp::default()
            };
            let mut expected = counts;
            expected[symbol] = ((u32::from(expected[symbol]) + u32::from(amount)) % 65536) as u16;
            model.add(1, symbol, amount);
            assert_eq!(model.counts, [counts, expected, counts]);
            assert_eq!(model.frequencies[0], groups);
            assert_eq!(model.frequencies[2], groups);
            for group in 0..16 {
                assert_eq!(
                    u32::from(model.frequencies[1][group]),
                    expected[group * 16..]
                        .iter()
                        .map(|&x| u32::from(x))
                        .sum::<u32>()
                        % 65536
                );
            }
        }
    }
}

#[test]
fn updates_zero_counts_rescales_wrapping_and_resets_match_frozen_tree() {
    let mut actual = Lzp::default();
    let mut expected = frozen::Lzp::default();
    actual.prepare(8).unwrap();
    expected.prepare(8).unwrap();
    same_model(&actual, &expected);
    for context in 0..328 {
        for symbol in [0, 15, 16, 127, 128, 254, 255] {
            actual.update(context, symbol);
            expected.update(context, symbol);
        }
    }
    for phase in 0..8 {
        for i in 0..10_000 {
            let context = [0, 317, 318, 327][(i / 31) % 4];
            let symbol = if phase % 2 == 0 { 255 } else { (i * 73) as u8 };
            actual.update(context, symbol);
            expected.update(context, symbol);
        }
        same_model(&actual, &expected);
    }
    // Exercise the explicit wrapping semantics, including 65535 -> 0 on halve.
    for context in [0, 327, 328, 329] {
        actual.add(context, 255, 65535);
        expected.add(context, 255, 65535);
        actual.rescale(context);
        expected.rescale(context);
    }
    same_model(&actual, &expected);
    actual.reset_models();
    expected.reset_models();
    same_model(&actual, &expected);
    assert!(
        actual.counts[..328]
            .iter()
            .all(|row| row.iter().all(|&c| c == 0))
    );
    assert_eq!(actual.counts[328..], [[8; 256]; 2]);
}

fn interval_input(total: u32, point: u32) -> [u8; 24] {
    let mut bytes = [0; 24];
    bytes[1..5].copy_from_slice(&((u32::MAX / total) * point).to_be_bytes());
    bytes
}

fn check_symbol(
    actual: &mut Lzp,
    expected: &mut frozen::Lzp,
    context: usize,
    input: &[u8],
    symbol: u8,
) {
    let mut a = RangeDecoder::new(input).unwrap();
    let mut b = RangeDecoder::new(input).unwrap();
    assert_eq!(actual.symbol(&mut a, context), Ok(symbol));
    assert_eq!(expected.symbol(&mut b, context), Ok(symbol));
    assert_eq!(a.position(), b.position());
    for total in [2, 257, 65536] {
        assert_eq!(a.uniform(total), b.uniform(total));
        assert_eq!(a.position(), b.position());
    }
}

#[test]
fn every_interval_boundary_and_exclusion_matches_linear_and_tree_oracles() {
    let mut actual = Lzp::default();
    let mut expected = frozen::Lzp::default();
    actual.prepare(8).unwrap();
    expected.prepare(8).unwrap();
    for context in [0, 317, 318, 327] {
        for pattern in 0..5 {
            actual.reset_models();
            expected.reset_models();
            let row: [u16; 256] = std::array::from_fn(|i| match pattern {
                0 => (i % 7 + 1) as u16,
                1 if i % 17 == 0 || i == 255 => (i % 127 + 1) as u16,
                2 if [0, 15, 16, 127, 128, 255].contains(&i) => 31,
                4 if i == 128 => 31,
                _ => 0,
            });
            for (symbol, &frequency) in row.iter().enumerate() {
                actual.add(context, symbol, frequency);
                expected.add(context, symbol, frequency);
            }
            // Empty primary contexts select the correct one of fallback 328/329.

            for exclusion in 0..=256 {
                let excluded = (exclusion < 256).then_some(exclusion);
                actual.excluded = excluded.map(|_| 0);
                expected.excluded = excluded.map(|_| 0);
                actual.dictionary[0] = exclusion as u8;
                expected.dictionary[0] = exclusion as u8;
                let fallback = row
                    .iter()
                    .enumerate()
                    .all(|(i, &f)| f == 0 || Some(i) == excluded);
                let weights = if fallback { [8; 256] } else { row };
                let total: u32 = weights
                    .iter()
                    .enumerate()
                    .filter(|(s, _)| Some(*s) != excluded)
                    .map(|(_, &f)| u32::from(f))
                    .sum();
                let coder_total = total + if fallback { 0 } else { 1 };
                let mut low = 0;
                for symbol in (0..256).rev() {
                    let frequency = if Some(symbol) == excluded {
                        0
                    } else {
                        u32::from(weights[symbol])
                    };
                    if frequency != 0 {
                        for point in [low, low + frequency - 1] {
                            check_symbol(
                                &mut actual,
                                &mut expected,
                                context,
                                &interval_input(coder_total, point),
                                symbol as u8,
                            );
                        }
                    }
                    low += frequency;
                }
                assert_eq!(low, total);
            }
        }
    }
}

#[test]
fn escaped_novel_symbols_preserve_fallback_rows_and_coder_intervals() {
    let mut actual = Lzp::default();
    let mut expected = frozen::Lzp::default();
    actual.prepare(8).unwrap();
    expected.prepare(8).unwrap();
    for context in [0, 317, 318, 327] {
        actual.reset_models();
        expected.reset_models();
        let primary: [u16; 256] = std::array::from_fn(|i| if i % 3 == 0 { 32 } else { 0 });
        let weights: [u16; 256] = std::array::from_fn(|i| 8 + (i % 5) as u16);
        for symbol in 0..256 {
            actual.add(context, symbol, primary[symbol]);
            expected.add(context, symbol, primary[symbol]);
            let fallback = 328 + usize::from(context >= 318);
            actual.add(fallback, symbol, weights[symbol] - 8);
            expected.add(fallback, symbol, weights[symbol] - 8);
        }
        for exclusion in [None, Some(0), Some(15), Some(128), Some(255)] {
            actual.excluded = exclusion.map(|_| 0);
            expected.excluded = exclusion.map(|_| 0);
            actual.dictionary[0] = exclusion.unwrap_or(0) as u8;
            expected.dictionary[0] = exclusion.unwrap_or(0) as u8;
            let known: u32 = primary
                .iter()
                .enumerate()
                .filter(|(i, _)| Some(*i) != exclusion)
                .map(|(_, &x)| u32::from(x))
                .sum();
            let novel: [u16; 256] = std::array::from_fn(|i| {
                if primary[i] == 0 && Some(i) != exclusion {
                    weights[i]
                } else {
                    0
                }
            });
            let total: u32 = novel.iter().map(|&x| u32::from(x)).sum();
            let mut low = 0;
            for symbol in (0..256).rev() {
                let frequency = u32::from(novel[symbol]);
                if frequency != 0 {
                    let mut writer = RangeEncoder::new();
                    writer.encode(known, 1, known + 1).unwrap();
                    writer.encode(low, frequency, total).unwrap();
                    let mut input = writer.finish().unwrap();
                    input.extend_from_slice(&[0; 16]);
                    check_symbol(&mut actual, &mut expected, context, &input, symbol as u8);
                }
                low += frequency;
            }
        }
    }
}

fn fixture(name: &str, kind: &str) -> Vec<u8> {
    std::fs::read(format!(
        "{}/../../tests/fixtures/rust-native/legacy04/{name}.{kind}",
        env!("CARGO_MANIFEST_DIR")
    ))
    .unwrap()
}

#[test]
fn original_streams_match_full_tree_state_across_members_wrap_and_reuse() {
    let mut actual = Lzp::default();
    let mut expected = frozen::Lzp::default();
    for name in [
        "single_random_mz",
        "lzp_small_md1",
        "full_mz_mmoff",
        "lzp_md1",
        "lzp_small",
    ] {
        let line = include_str!("../../../../../../tests/fixtures/rust-native/legacy04/basic.tsv")
            .lines()
            .find(|l| l.starts_with(&format!("{name}\t")))
            .unwrap();
        let fields: Vec<_> = line.split('\t').collect();
        let order = fields[1].parse().unwrap();
        let ends: Vec<u32> = fields[3].split(',').map(|s| s.parse().unwrap()).collect();
        let input = fixture(name, "packed");
        let size = fixture(name, "plain").len();
        let mut a = vec![0xa5; size + 2];
        let mut b = a.clone();
        assert_eq!(
            actual.decode(&input, &mut a[1..size + 1], order, &ends),
            expected.decode(&input, &mut b[1..size + 1], order, &ends)
        );
        assert_eq!(a, b, "{name}");
        assert_eq!((a[0], a[size + 1]), (0xa5, 0xa5));
        same_model(&actual, &expected);
    }
}

#[test]
fn truncated_and_malformed_streams_match_errors_partial_state_and_canaries() {
    let mut actual = Lzp::default();
    let mut expected = frozen::Lzp::default();
    let input = fixture("single_random_mz", "packed");
    for length in (0..32).chain([64, input.len() / 2]) {
        let mut a = [0xa5; 259];
        let mut b = a;
        assert_eq!(
            actual.decode(&input[..length], &mut a[1..258], 8, &[]),
            expected.decode(&input[..length], &mut b[1..258], 8, &[])
        );
        assert_eq!(a, b);
        assert_eq!((a[0], a[258]), (0xa5, 0xa5));
        same_model(&actual, &expected);
    }
    for byte in [0, 1, 127, 128, 255] {
        let mut a = [0xa5; 259];
        let mut b = a;
        assert_eq!(
            actual.decode(&[byte; 64], &mut a[1..258], 8, &[0, 1, 257]),
            expected.decode(&[byte; 64], &mut b[1..258], 8, &[0, 1, 257])
        );
        assert_eq!(a, b);
        same_model(&actual, &expected);
    }
    assert_eq!(
        actual.decode(&[], &mut [], 8, &[]),
        expected.decode(&[], &mut [], 8, &[])
    );
    same_model(&actual, &expected);
}

#[test]
fn search_all_points_in_dense_sparse_singleton_and_rescaled_rows() {
    let mut actual = Lzp::default();
    let mut expected = frozen::Lzp::default();
    actual.prepare(8).unwrap();
    expected.prepare(8).unwrap();
    for context in [0, 317, 318, 327] {
        for pattern in 0..5 {
            actual.reset_models();
            expected.reset_models();
            for symbol in 0..256 {
                let frequency = match pattern {
                    0 => 1,
                    1 if [0, 15, 16, 127, 128, 240, 255].contains(&symbol) => 3,
                    2 if symbol == 128 => 7,
                    4 => (symbol % 11 + 1) as u16,
                    _ => 0,
                };
                actual.add(context, symbol, frequency);
                expected.add(context, symbol, frequency);
            }
            if pattern == 4 {
                actual.rescale(context);
                expected.rescale(context);
            }
            for excluded in [
                None,
                Some(0),
                Some(15),
                Some(16),
                Some(127),
                Some(128),
                Some(240),
                Some(255),
            ] {
                actual.excluded = excluded.map(|_| 0);
                expected.excluded = excluded.map(|_| 0);
                actual.dictionary[0] = excluded.unwrap_or(0);
                expected.dictionary[0] = excluded.unwrap_or(0);
                let row = actual.counts[context];
                let fallback = row
                    .iter()
                    .enumerate()
                    .all(|(s, &f)| f == 0 || excluded == Some(s as u8));
                let weights = if fallback { [8; 256] } else { row };
                let total: u32 = weights
                    .iter()
                    .enumerate()
                    .filter(|(s, _)| excluded != Some(*s as u8))
                    .map(|(_, &f)| u32::from(f))
                    .sum();
                let coder_total = total
                    + if fallback {
                        0
                    } else {
                        u32::from(actual.escapes[context])
                    };
                // Enumerating symbols in wire order provides an independent point-to-symbol oracle.
                let mut point = 0;
                for symbol in (0..256).rev() {
                    let frequency = if excluded == Some(symbol as u8) {
                        0
                    } else {
                        weights[symbol]
                    };
                    for _ in 0..frequency {
                        check_symbol(
                            &mut actual,
                            &mut expected,
                            context,
                            &interval_input(coder_total, point),
                            symbol as u8,
                        );
                        point += 1;
                    }
                }
                assert_eq!(point, total);
                same_model(&actual, &expected);
            }
        }
    }
}

#[test]
fn invalid_search_points_preserve_errors_and_range_state() {
    let mut actual = Lzp::default();
    let mut expected = frozen::Lzp::default();
    actual.prepare(8).unwrap();
    expected.prepare(8).unwrap();
    for context in [0, 317, 318, 327] {
        for populated in [false, true] {
            actual.reset_models();
            expected.reset_models();
            if populated {
                for (symbol, count) in [(0, 5), (15, 3), (16, 9), (128, 1), (255, 7)] {
                    actual.add(context, symbol, count);
                    expected.add(context, symbol, count);
                }
            }
            for excluded in [None, Some(0), Some(16), Some(255)] {
                actual.excluded = excluded.map(|_| 0);
                expected.excluded = excluded.map(|_| 0);
                actual.dictionary[0] = excluded.unwrap_or(0);
                expected.dictionary[0] = excluded.unwrap_or(0);
                let index = if populated {
                    context
                } else {
                    328 + usize::from(context >= 318)
                };
                let total = u32::from(actual.frequencies[index][0])
                    - excluded.map_or(0, |s| u32::from(actual.counts[index][s as usize]))
                    + if populated { 1 } else { 0 };
                for input in [interval_input(total, total), {
                    let mut input = [0; 24];
                    input[1..5].fill(255);
                    input
                }] {
                    let mut a = RangeDecoder::new(&input).unwrap();
                    let mut b = RangeDecoder::new(&input).unwrap();
                    assert_eq!(actual.symbol(&mut a, context), Err(CodecError::InvalidData));
                    assert_eq!(
                        expected.symbol(&mut b, context),
                        Err(CodecError::InvalidData)
                    );
                    assert_eq!(a.position(), b.position());
                    for total in [2, 257, 65536] {
                        assert_eq!(a.uniform(total), b.uniform(total));
                    }
                    same_model(&actual, &expected);
                }
            }
        }
    }
}

#[test]
fn rescale_wrap_before_halving_and_suffixes_match_linear_oracle() {
    let values = [0u16, 1, 2, 3, 15, 16, 17, 32767, 32768, 65534, 65535];
    for context in [0, 328] {
        let mut expected = std::array::from_fn(|i| values[i % values.len()]);
        let mut model = Lzp {
            counts: vec![expected; context + 1],
            frequencies: vec![[0; 16]; context + 1],
            escapes: vec![65535; context + 1],
            ..Lzp::default()
        };
        let mut escape = 65535u16;
        for _ in 0..17 {
            expected = expected.map(|x| (((u32::from(x) + 1) % 65536) / 2) as u16);
            if context < 328 {
                escape = escape / 4 + 1;
            }
            model.rescale(context);
            assert_eq!(model.counts[context], expected);
            assert_eq!(model.escapes[context], escape);
            for group in 0..16 {
                assert_eq!(
                    model.frequencies[context][group],
                    (expected[group * 16..]
                        .iter()
                        .map(|&x| u32::from(x))
                        .sum::<u32>()
                        % 65536) as u16
                );
            }
        }
    }
}
