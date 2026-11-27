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
