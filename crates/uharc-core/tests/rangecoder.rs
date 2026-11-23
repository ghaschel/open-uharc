use uharc_core::{
    error::CodecError,
    shared::{
        bytes::ByteReader,
        rangecoder::{RangeDecoder, RangeEncoder},
    },
};
#[test]
fn byte_reader_rejects_short_fields_without_advancing() {
    let mut r = ByteReader::new(&[1, 2, 3]);
    assert_eq!(r.le_u16(), Ok(513));
    assert_eq!(r.le_u32(), Err(CodecError::UnexpectedEndOfInput));
    assert_eq!(r.position(), 2);
    assert_eq!(r.byte(), Ok(3));
    assert!(r.byte().is_err());
}

#[test]
fn range_coder_matches_reference_including_carry_and_fixed12() {
    let pinned: [&[u8]; 3] = [
        include_bytes!("../../../tests/fixtures/rust-native/range-0.bin"),
        include_bytes!("../../../tests/fixtures/rust-native/range-1.bin"),
        include_bytes!("../../../tests/fixtures/rust-native/range-2.bin"),
    ];
    for (kind, expected) in pinned.into_iter().enumerate() {
        let mut encoder = RangeEncoder::new();
        for i in 0..8192 {
            let (low, total) = match kind {
                0 => ((i * 73) % 257, 257),
                1 => (255, 256),
                _ => (i * 19 % 4096, 4096),
            };
            encoder.encode(low, 1, total).unwrap();
        }
        assert_eq!(encoder.finish().unwrap(), expected, "kind {kind}");
        let mut decoder = RangeDecoder::new(expected).unwrap();
        for i in 0..8192 {
            let (low, total) = match kind {
                0 => ((i * 73) % 257, 257),
                1 => (255, 256),
                _ => (i * 19 % 4096, 4096),
            };
            assert_eq!(decoder.uniform(total).unwrap(), low);
        }
        for end in [0, 1, 4, expected.len() / 2, expected.len() - 1] {
            let result = (|| {
                let mut d = RangeDecoder::new(&expected[..end])?;
                for _ in 0..8192 {
                    d.uniform(match kind {
                        0 => 257,
                        1 => 256,
                        _ => 4096,
                    })?;
                }
                Ok::<_, CodecError>(())
            })();
            assert!(result.is_err());
        }
    }
}

#[test]
fn range_coder_rejects_invalid_intervals_and_reuses_storage() {
    let mut e = RangeEncoder::new();
    assert!(e.reserve_capacity(usize::MAX).is_err());
    assert!(e.encode(4, 1, 4).is_err());
    assert!(e.flush().is_err());
    e.reset();
    assert!(e.encode(0, 1, 2).is_ok());
    e.flush().unwrap();
    let bytes = e.as_slice().to_vec();
    e.flush().unwrap();
    assert_eq!(e.as_slice(), bytes);
    let mut d = RangeDecoder::new(&bytes).unwrap();
    assert!(d.remove(0, 1).is_err());
}

#[test]
fn cached_threshold_still_rejects_wrong_intervals_and_double_thresholds() {
    let mut encoder = RangeEncoder::new();
    encoder.encode(7, 1, 16).unwrap();
    let bytes = encoder.finish().unwrap();
    let mut decoder = RangeDecoder::new(&bytes).unwrap();
    assert_eq!(decoder.threshold(16), Ok(7));
    assert_eq!(decoder.remove(8, 1), Err(CodecError::InvalidData));
    assert!(decoder.remove(7, 1).is_err());
    let mut decoder = RangeDecoder::new(&bytes).unwrap();
    assert_eq!(decoder.threshold(16), Ok(7));
    assert_eq!(decoder.threshold(16), Err(CodecError::InvalidData));
}

#[test]
fn binary_fixed_and_adaptive_primitives_match_reference() {
    let bytes = include_bytes!("../../../tests/fixtures/rust-native/range-binary.bin");
    let mut d = RangeDecoder::new(bytes).unwrap();
    let mut probability = 2048u16;
    for i in 0..8192u32 {
        let expected = ((i * 73) % 101) < 37;
        let bit = match i % 3 {
            0 => d.binary(113, 257),
            1 => d.bit12(3001),
            _ => d.adaptive_bit12(&mut probability, 1 + i % 12),
        }
        .unwrap();
        assert_eq!(bit, expected, "symbol {i}");
    }
}
