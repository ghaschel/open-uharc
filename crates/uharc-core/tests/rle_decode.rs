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
