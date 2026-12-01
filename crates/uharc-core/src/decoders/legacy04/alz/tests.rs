use super::{Alz, Side};

fn decoder(capacity: usize, window: usize, distance: usize, position: u32) -> Alz {
    Alz {
        dictionary: (0..capacity).map(|i| (i * 73 + i / 3) as u8).collect(),
        window,
        distance: distance as u32,
        position,
        history: 0x11223344,
        ..Alz::default()
    }
}

// Preserve the original forward byte expansion as a differential oracle.
fn scalar_copy(alz: &mut Alz, length: usize, output: &mut [u8], written: &mut usize) {
    for _ in 0..length {
        let source = alz.window.wrapping_sub(alz.distance as usize) & (alz.dictionary.len() - 1);
        let byte = alz.dictionary[source];
        alz.emit(byte, output, written).unwrap();
    }
}

fn assert_side(a: &Side, b: &Side) {
    assert_eq!(
        (a.context, a.rate, a.shift, a.negative, a.predicted, a.phase),
        (b.context, b.rate, b.shift, b.negative, b.predicted, b.phase)
    );
    assert_eq!(
        (
            a.crossover,
            a.slot,
            a.saved_negative,
            a.candidates,
            a.repeats,
            a.cross_count
        ),
        (
            b.crossover,
            b.slot,
            b.saved_negative,
            b.candidates,
            b.repeats,
            b.cross_count
        )
    );
}

fn assert_state(a: &Alz, b: &Alz) {
    assert_eq!(a.dictionary, b.dictionary);
    assert_eq!(
        (a.history, a.position, a.window),
        (b.history, b.position, b.window)
    );
    assert_side(&a.side, &b.side);
}

#[test]
fn short_plain_matches_keep_older_history_bytes() {
    for (length, expected) in [0x11223344, 0x2233447e, 0x33447e7e, 0x447e7e7e, 0x7e7e7e7e]
        .into_iter()
        .enumerate()
    {
        let mut alz = decoder(16, 0, 1, 16);
        alz.dictionary[15] = 0x7e;
        let mut written = 0;
        alz.copy_match(15, length, &mut [], &mut written).unwrap();
        assert_eq!(alz.history, expected);
        assert_eq!(written, length);
    }
}

#[test]
fn plain_matches_expand_periods_wrap_and_advance_beyond_partial_output() {
    // Small synthetic rings also exercise repeated wraps; real ALZ rings start at 1024.
    for capacity in [8, 16, 1024] {
        for window in [0, 1, capacity / 2, capacity - 2, capacity - 1] {
            for distance in [1, 2, 3, 4, capacity / 2, capacity - 1, capacity] {
                for length in [0, 1, 2, 3, 4, 7, 15, 16, 17, 31, 32, 33, 254, 255] {
                    for visible in [0, 1, 3, length, length + 2] {
                        for position in [2048, u32::MAX - 1] {
                            let mut alz = decoder(capacity, window, distance, position);
                            let source = window.wrapping_sub(distance) & (capacity - 1);
                            // Expected bytes come from the immutable initial period, not a copy kernel.
                            let period: Vec<_> = (0..distance)
                                .map(|i| alz.dictionary[(source + i) % capacity])
                                .collect();
                            let bytes: Vec<_> = (0..length).map(|i| period[i % distance]).collect();
                            let mut expected_dictionary = alz.dictionary.clone();
                            let mut expected_history = alz.history;
                            for (i, &byte) in bytes.iter().enumerate() {
                                expected_dictionary[(window + i) % capacity] = byte;
                                expected_history = (expected_history << 8) | u32::from(byte);
                            }
                            let mut output = vec![0xa5; 3 + visible];
                            let mut expected_output = output.clone();
                            let count = visible.min(length);
                            expected_output[3..3 + count].copy_from_slice(&bytes[..count]);
                            let mut written = 3;
                            alz.copy_match(source, length, &mut output, &mut written)
                                .unwrap();
                            assert_eq!(
                                output, expected_output,
                                "capacity={capacity},window={window},distance={distance},length={length},visible={visible}"
                            );
                            assert_eq!(written, 3 + length);
                            assert_eq!(alz.dictionary, expected_dictionary);
                            assert_eq!(alz.history, expected_history);
                            assert_eq!(alz.position, position.wrapping_add(length as u32));
                            assert_eq!(alz.window, (window + length) % capacity);
                            assert_side(&alz.side, &Side::default());
                        }
                    }
                }
            }
        }
    }
}

#[test]
fn plain_match_state_drives_following_literals_and_matches() {
    let mut actual = decoder(1024, 1021, 1, u32::MAX - 1);
    let mut expected = decoder(1024, 1021, 1, u32::MAX - 1);
    for (distance, length) in [(1, 2), (2, 255), (3, 254), (1024, 255), (7, 1), (511, 3)] {
        actual.distance = distance;
        expected.distance = distance;
        let source = actual.window.wrapping_sub(distance as usize) & 1023;
        let (mut a, mut b) = (vec![0x98; length / 2], vec![0x98; length / 2]);
        let (mut aw, mut bw) = (0, 0);
        actual.copy_match(source, length, &mut a, &mut aw).unwrap();
        scalar_copy(&mut expected, length, &mut b, &mut bw);
        assert_eq!((a, aw), (b, bw));
        assert_state(&actual, &expected);
        for byte in [0, 255, 73, 127, 128] {
            actual.emit(byte, &mut [], &mut aw).unwrap();
            expected.emit(byte, &mut [], &mut bw).unwrap();
            assert_state(&actual, &expected);
        }
    }
}

#[test]
fn multimedia_matches_preserve_predictor_updates_and_future_state() {
    for group in 1..=9 {
        for distance in [1, 2, 7, 16] {
            for length in [1, 2, 3, 4, 255] {
                let mut actual = decoder(16, 14, distance, 2048);
                let mut expected = decoder(16, 14, distance, 2048);
                actual.switch_group(group).unwrap();
                expected.switch_group(group).unwrap();
                let source = actual.window.wrapping_sub(distance) & 15;
                let (mut a, mut b) = (vec![0x98; length / 2], vec![0x98; length / 2]);
                let (mut aw, mut bw) = (0, 0);
                actual.copy_match(source, length, &mut a, &mut aw).unwrap();
                scalar_copy(&mut expected, length, &mut b, &mut bw);
                assert_eq!((a, aw), (b, bw));
                assert_state(&actual, &expected);
                // Check the next predictions as the hidden adaptive predictor is trained again.
                for i in 0..64 {
                    let byte = (i * 43) as u8;
                    actual.emit(byte, &mut [], &mut aw).unwrap();
                    expected.emit(byte, &mut [], &mut bw).unwrap();
                    assert_state(&actual, &expected);
                }
            }
        }
    }
}
