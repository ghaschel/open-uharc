use uharc_core::{decoders::rle as decoder, encoders::rle as encoder};

#[test]
fn rle_literal_streams_match_format() {
    let cases: &[(&[u8], &[u8])] = &[
        (b"", b""),
        (b"a", b"a"),
        (b"aa", b"aa"),
        (b"aaa", &[0xed, b'a']),
        (b"aaaa", &[0xee, 4, b'a']),
        (&[0xed], &[0xee, 0]),
        (&[0xee], &[0xee, 1]),
        (&[0xed, 0xed], &[0xee, 2]),
        (&[0xee, 0xee], &[0xee, 3]),
        (&[0xed; 3], &[0xed, 0xed]),
        (&[0xee; 3], &[0xed, 0xee]),
        (
            &[0xed, 0xad, 0x6d, 0x2d, 0xed],
            &[0xee, 0, 0xae, 0, 0x6e, 0, 0x2e, 0, 0xee, 0],
        ),
    ];
    for (plain, packed) in cases {
        assert_eq!(encoder::encode(plain).unwrap(), *packed, "input {plain:?}");
        let mut output = vec![0; plain.len()];
        decoder::decode(packed, &mut output).unwrap();
        assert_eq!(output, *plain);
    }
}

#[test]
fn rle_run_lengths_use_exact_short_and_extended_forms() {
    for (length, expected) in [
        (254, vec![0xee, 254, 7]),
        (255, vec![0xee, 255, 255, 0, 7]),
        (256, vec![0xee, 255, 0, 1, 7]),
        (65535, vec![0xee, 255, 255, 255, 7]),
        (65536, vec![0xee, 255, 255, 255, 7, 7]),
        (131070, vec![0xee, 255, 255, 255, 7, 0xee, 255, 255, 255, 7]),
    ] {
        let input = vec![7; length];
        assert_eq!(encoder::encode(&input).unwrap(), expected);
        let mut output = vec![0; length];
        decoder::decode(&expected, &mut output).unwrap();
        assert_eq!(output, input);
    }
}

#[test]
fn rle_reports_progress_inside_a_single_long_run() {
    let mut updates = Vec::new();
    let input = vec![0xed; 200000];
    let packed =
        encoder::encode_with_progress(&input, |done, bytes| updates.push((done, bytes))).unwrap();
    assert_eq!(updates.first(), Some(&(0, 0)));
    assert_eq!(updates.last(), Some(&(input.len(), packed.len())));
    assert!(
        updates
            .iter()
            .any(|&(done, bytes)| done == 65536 && bytes == 0)
    );
    assert!(updates.windows(2).all(|pair| pair[0].0 <= pair[1].0));
}

#[test]
fn rle_runs_across_progress_boundaries_keep_exact_tokens_and_final_tails() {
    for start in 65527..65538 {
        let prefix: Vec<u8> = (0..start).map(|i| (i % 2) as u8).collect();
        for (length, token) in [
            (1, vec![7]),
            (2, vec![7, 7]),
            (3, vec![0xed, 7]),
            (7, vec![0xee, 7, 7]),
            (8, vec![0xee, 8, 7]),
            (9, vec![0xee, 9, 7]),
            (254, vec![0xee, 254, 7]),
            (255, vec![0xee, 255, 255, 0, 7]),
            (256, vec![0xee, 255, 0, 1, 7]),
            (65535, vec![0xee, 255, 255, 255, 7]),
            (65536, vec![0xee, 255, 255, 255, 7, 7]),
            (65537, vec![0xee, 255, 255, 255, 7, 7, 7]),
            (131070, vec![0xee, 255, 255, 255, 7, 0xee, 255, 255, 255, 7]),
            (
                131071,
                vec![0xee, 255, 255, 255, 7, 0xee, 255, 255, 255, 7, 7],
            ),
        ] {
            let mut input = prefix.clone();
            input.extend(std::iter::repeat_n(7, length));
            input.extend([8, 9]);
            let mut expected = prefix.clone();
            expected.extend(token);
            expected.extend([8, 9]);
            let mut updates = Vec::new();
            let actual = encoder::encode_with_progress(&input, |done, bytes| {
                updates.push((done, bytes));
            })
            .unwrap();
            assert_eq!(actual, expected, "start {start}, length {length}");
            assert_eq!(updates.first(), Some(&(0, 0)));
            assert_eq!(updates.last(), Some(&(input.len(), actual.len())));
            assert!(
                updates
                    .windows(2)
                    .all(|p| { p[0].0 <= p[1].0 && p[0].1 <= p[1].1 && p[1].0 - p[0].0 <= 65537 })
            );
        }
    }
}

// Independent token-by-token format oracle; it does not batch or scan literals.
fn scalar_tokens(input: &[u8]) -> Vec<u8> {
    let mut output = Vec::new();
    let mut escape = 0xed_u8;
    let mut remaining = input;
    while let Some(&byte) = remaining.first() {
        let count = remaining.iter().take_while(|&&b| b == byte).count();
        remaining = &remaining[count..];
        let tag = escape.wrapping_add(1);
        let mut tail = count;
        while tail > 65535 {
            output.extend([tag, 255, 255, 255, byte]);
            tail -= 65535;
        }
        if tail <= 2 {
            if byte == escape || byte == tag {
                output.extend([tag, u8::from(byte == tag) + 2 * (tail as u8 - 1)]);
                escape = escape.wrapping_sub(0x40);
            } else {
                output.extend(std::iter::repeat_n(byte, tail));
            }
        } else if tail == 3 {
            output.extend([escape, byte]);
        } else if tail < 255 {
            output.extend([tag, tail as u8, byte]);
        } else {
            output.extend([tag, 255, tail as u8, (tail >> 8) as u8, byte]);
        }
    }
    output
}

#[test]
fn literal_scan_preserves_scalar_tokens_across_escape_and_split_boundaries() {
    for start in [0, 7, 8, 15, 16, 17, 31, 32, 33, 65534, 65535, 65536, 65537] {
        for length in [1, 2, 3, 4, 255, 65535, 65536, 65537] {
            let mut input: Vec<u8> = (0..start).map(|i| (i % 2) as u8).collect();
            input.extend(std::iter::repeat_n(7, length));
            for byte in 0..=255_u8 {
                input.extend(std::iter::repeat_n(byte, 1 + usize::from(byte % 4)));
                input.extend([0xed, 0xad, 0x6d, 0x2d]);
            }
            let expected = scalar_tokens(&input);
            let mut progress = Vec::new();
            let actual = encoder::encode_with_progress(&input, |done, packed| {
                progress.push((done, packed));
            })
            .unwrap();
            assert_eq!(actual, expected, "start={start} length={length}");
            assert_eq!(progress.first(), Some(&(0, 0)));
            assert_eq!(progress.last(), Some(&(input.len(), expected.len())));
            let mut decoded = vec![0; input.len()];
            decoder::decode(&actual, &mut decoded).unwrap();
            assert_eq!(decoded, input);
        }
    }
}

#[test]
fn run_count_mismatch_lanes_all_bytes_alignments_and_input_ends() {
    for byte in 0..=255_u8 {
        for offset in 0..16 {
            for length in 0..=65 {
                for tail in 0..=1 {
                    let mut input: Vec<u8> = (0..offset)
                        .map(|i| byte.wrapping_add(1 + (i % 2) as u8))
                        .collect();
                    input.extend(std::iter::repeat_n(byte, length));
                    if tail != 0 {
                        input.push(byte ^ 0x80);
                    }
                    assert_eq!(
                        encoder::encode(&input).unwrap(),
                        scalar_tokens(&input),
                        "byte={byte} offset={offset} length={length} tail={tail}"
                    );
                }
            }
        }
    }
}

#[test]
fn run_count_preserves_frozen_progress_and_scalar_tokens_at_split_boundaries() {
    // Frozen at 33a613a before changing the run counter. In particular, a
    // one-byte run at a reporting boundary must not report before emission.
    let mut trace = Vec::new();
    for start in [0, 1, 7, 8].into_iter().chain(65527..65539) {
        for length in [
            1, 2, 3, 7, 8, 9, 15, 16, 17, 254, 255, 256, 65534, 65535, 65536, 65537, 131070,
            131071, 131072,
        ] {
            for byte in [0_u8, 7, 0xed, 0xee] {
                for tail in 0..=1 {
                    let mut input: Vec<u8> = (0..start).map(|i| 42 + (i % 2) as u8).collect();
                    input.extend(std::iter::repeat_n(byte, length));
                    if tail != 0 {
                        input.push(byte ^ 0x80);
                    }
                    let mut updates = Vec::new();
                    let actual = encoder::encode_with_progress(&input, |done, packed| {
                        updates.push((done, packed));
                    })
                    .unwrap();
                    assert_eq!(
                        actual,
                        scalar_tokens(&input),
                        "start={start} length={length} byte={byte} tail={tail}"
                    );
                    trace.extend_from_slice(&(updates.len() as u32).to_le_bytes());
                    for (done, packed) in updates {
                        trace.extend_from_slice(&(done as u32).to_le_bytes());
                        trace.extend_from_slice(&(packed as u32).to_le_bytes());
                    }
                }
            }
        }
    }
    assert_eq!(
        trace.as_slice(),
        include_bytes!("../../../tests/fixtures/rust-native/rle/run-progress.bin")
    );
}
