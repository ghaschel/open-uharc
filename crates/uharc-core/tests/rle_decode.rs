use uharc_core::{decoders::rle as decoder, error::CodecError};

#[test]
fn rle_rejects_truncation_and_output_overflow() {
    for (input, length) in [
        (vec![], 1),
        (vec![0xed], 3),
        (vec![0xee], 1),
        (vec![0xee, 4], 4),
        (vec![0xee, 255, 1, 0], 1),
        (vec![0xed, 7], 2),
        (vec![0xee, 2], 1),
        (vec![0xee, 4, 7], 3),
        (vec![0xee, 255, 0xff, 0xff, 7], 5),
        (vec![7], 2),
    ] {
        assert_eq!(
            decoder::decode(&input, &mut vec![0; length]),
            Err(CodecError::InvalidData),
            "{input:?} -> {length}"
        );
    }
}

#[test]
fn rle_preserves_legacy_trailing_input_and_zero_output_behavior() {
    let mut output = [0];
    decoder::decode(&[7, 0xee], &mut output).unwrap();
    assert_eq!(output, [7]);
    decoder::decode(&[0xee], &mut []).unwrap();
    decoder::decode(&[0xee, 255, 0, 0, 42, 9], &mut output).unwrap();
    assert_eq!(output, [9]);
}

#[test]
fn rle_initialized_output_preserves_decoded_prefix_on_error() {
    let mut output = [0xa5; 4];
    assert_eq!(
        decoder::decode(&[7, 0xee, 4, 8], &mut output),
        Err(CodecError::InvalidData)
    );
    assert_eq!(output, [7, 0xa5, 0xa5, 0xa5]);
    decoder::decode(&[0xee, 4, 9], &mut output).unwrap();
    assert_eq!(output, [9; 4]);
}

#[test]
fn rle_literal_boundaries_escape_cycles_and_every_selector() {
    for prefix_length in 0..=40 {
        for rotations in 0..4 {
            let mut prefix = vec![b'a'; prefix_length];
            let mut expected = prefix.clone();
            let mut escape = 0xed_u8;
            for _ in 0..rotations {
                prefix.extend([escape.wrapping_add(1), 0]);
                expected.push(escape);
                escape = escape.wrapping_sub(0x40);
            }
            let tag = escape.wrapping_add(1);
            for selector in 0..=255_u8 {
                let mut packed = prefix.clone();
                packed.extend([tag, selector]);
                let (value, count) = match selector {
                    0..=3 => (
                        if selector & 1 == 0 { escape } else { tag },
                        if selector < 2 { 1 } else { 2 },
                    ),
                    255 => {
                        packed.extend([0, 1, 7]);
                        (7, 256)
                    }
                    _ => {
                        packed.push(7);
                        (7, usize::from(selector))
                    }
                };
                let mut plain = expected.clone();
                plain.resize(plain.len() + count, value);
                // A suffix also exercises resuming literal copies after a run.
                packed.extend([b'z'; 40]);
                plain.extend([b'z'; 40]);
                let mut output = vec![0xa5; plain.len() + 2];
                decoder::decode(&packed, &mut output[1..plain.len() + 1]).unwrap();
                assert_eq!(&output[1..plain.len() + 1], plain);
                assert_eq!((output[0], output[plain.len() + 1]), (0xa5, 0xa5));
            }
        }
    }
}

#[test]
fn rle_literal_boundaries_preserve_prefixes_and_stop_at_output_limit() {
    for prefix_length in 0..=64 {
        let prefix: Vec<_> = (0..prefix_length).map(|i| (i % 29) as u8).collect();
        for suffix in [
            &[][..],
            &[0xed][..],
            &[0xee][..],
            &[0xee, 4][..],
            &[0xee, 255][..],
            &[0xee, 255, 4][..],
            &[0xee, 255, 4, 0][..],
            &[0xed, 7][..],
            &[0xee, 2][..],
            &[0xee, 4, 7][..],
            &[0xee, 255, 4, 0, 7][..],
        ] {
            let mut packed = prefix.clone();
            packed.extend(suffix);
            let mut output = vec![0xa5; prefix_length + 3];
            assert_eq!(
                decoder::decode(&packed, &mut output[1..prefix_length + 2]),
                Err(CodecError::InvalidData)
            );
            assert_eq!(&output[1..prefix_length + 1], prefix);
            assert_eq!(output[0], 0xa5);
            assert_eq!(&output[prefix_length + 1..], &[0xa5; 2]);
            // Unused bytes, including incomplete tokens, must not be examined.
            for length in 0..=prefix_length {
                let mut short = vec![0; length];
                decoder::decode(&packed, &mut short).unwrap();
                assert_eq!(short, prefix[..length]);
            }
        }
    }
}

#[test]
fn rle_literal_words_handle_every_byte_at_each_alignment() {
    for rotations in 0..4 {
        let mut prefix = Vec::new();
        let mut expected_prefix = Vec::new();
        let mut escape = 0xed_u8;
        for _ in 0..rotations {
            prefix.extend([escape.wrapping_add(1), 0]);
            expected_prefix.push(escape);
            escape = escape.wrapping_sub(0x40);
        }
        for filler in [0, 1, 0x7f, 0x80, 0xff] {
            for alignment in 0..16 {
                for byte in 0..=255 {
                    let mut packed = prefix.clone();
                    let mut expected = expected_prefix.clone();
                    packed.resize(packed.len() + 16 + alignment, filler);
                    expected.resize(expected.len() + 16 + alignment, filler);
                    if byte == escape || byte == escape.wrapping_add(1) {
                        packed.extend([escape.wrapping_add(1), u8::from(byte != escape)]);
                    } else {
                        packed.push(byte);
                    }
                    expected.push(byte);
                    packed.extend([filler; 32]);
                    expected.extend([filler; 32]);
                    let mut output = vec![0xa5; expected.len()];
                    decoder::decode(&packed, &mut output).unwrap();
                    assert_eq!(output, expected);
                }
            }
        }
    }
}
