use uharc_core::{
    decoders::rle as decoder, encoders::rle as encoder, error::CodecError, shared::crc32,
};

#[test]
fn crc_known_vectors_and_raw_state() {
    assert_eq!(crc32::ieee(b"123456789"), 0xcbf4_3926);
    assert_eq!(crc32::uharc(b"123456789"), 0x72b5_ef57);
    assert_eq!(crc32::update(u32::MAX, b"123456789"), 0x340b_c6d9);
    assert_eq!(crc32::update(0x1234_5678, b""), 0x1234_5678);
    assert_eq!(crc32::ieee(b""), 0);
    assert_eq!(crc32::uharc(b""), 0xb941_d671);
}

#[test]
fn crc_streaming_across_slice_boundaries() {
    let input: Vec<u8> = (0..=255).cycle().take(4097).collect();
    // Python zlib.crc32 over this deterministic input, independent of Rust.
    assert_eq!(crc32::ieee(&input), 0xd116_9ca1);
    for chunk_size in [1, 3, 15, 16, 17, 31, 64, 4096] {
        let state = input.chunks(chunk_size).fold(u32::MAX, crc32::update);
        assert_eq!(state ^ u32::MAX, 0xd116_9ca1, "chunk {chunk_size}");
    }
}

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
fn rle_uninitialized_buffer_interface_preserves_decoded_prefix_on_error() {
    use std::mem::MaybeUninit;
    let mut output = [MaybeUninit::new(0xa5); 4];
    assert_eq!(
        decoder::decode_uninit(&[7, 0xee, 4, 8], &mut output),
        Err(CodecError::InvalidData)
    );
    // Storage starts initialized so even a broken decoder can be inspected safely.
    // Failed runs must preserve the untouched suffix, rather than zero-filling it.
    let bytes = output.map(|byte| unsafe { byte.assume_init() });
    assert_eq!(bytes, [7, 0xa5, 0xa5, 0xa5]);
    decoder::decode_uninit(&[0xee, 4, 9], &mut output).unwrap();
    assert_eq!(output.map(|byte| unsafe { byte.assume_init() }), [9; 4]);
}
