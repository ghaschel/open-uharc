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

fn binary_via_intervals(
    decoder: &mut RangeDecoder<'_>,
    split: u32,
    total: u32,
) -> Result<bool, CodecError> {
    let bit = decoder.threshold(total)? >= split;
    decoder.remove(
        if bit { split } else { 0 },
        if bit { total - split } else { split },
    )?;
    Ok(bit)
}

#[test]
fn binary_matches_general_intervals_at_boundaries_and_every_input_prefix() {
    for total in [2, 3, 257, 4096, 65535, 16777216, u32::MAX] {
        let unit = u32::MAX / total;
        for split in [1, total / 2, total - 1] {
            for code in [
                0,
                unit * split - 1,
                unit * split,
                unit * total - 1,
                unit * total,
                u32::MAX,
            ] {
                let mut input = vec![0];
                input.extend(code.to_be_bytes());
                input.extend([0, 255, 1, 254, 2, 253, 3, 252]);
                for end in 0..=input.len() {
                    let (Ok(mut fast), Ok(mut general)) = (
                        RangeDecoder::new(&input[..end]),
                        RangeDecoder::new(&input[..end]),
                    ) else {
                        assert!(end < 5);
                        continue;
                    };
                    for _ in 0..4 {
                        assert_eq!(
                            fast.binary(split, total),
                            binary_via_intervals(&mut general, split, total),
                            "total {total} split {split} code {code} end {end}"
                        );
                        assert_eq!(fast.position(), general.position());
                        // A succeeding ordinary operation exposes any state mismatch;
                        // a failing one checks that errors remain latched.
                        assert_eq!(fast.uniform(257), general.uniform(257));
                        assert_eq!(fast.position(), general.position());
                    }
                }
            }
        }
    }
}

#[test]
fn binary_general_and_adaptive_operations_can_alternate_without_pending_state() {
    let mut seed = 0x1234_5678u32;
    let mut operations = Vec::new();
    let mut encoder = RangeEncoder::new();
    for i in 0..32768 {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        let total = [2, 3, 257, 4096][i % 4];
        let split = 1 + seed % (total - 1);
        let bit = seed & 0x10000 != 0;
        encoder
            .encode(
                if bit { split } else { 0 },
                if bit { total - split } else { split },
                total,
            )
            .unwrap();
        operations.push((split, total, bit));
    }
    let bytes = encoder.finish().unwrap();
    let mut fast = RangeDecoder::new(&bytes).unwrap();
    let mut general = RangeDecoder::new(&bytes).unwrap();
    for (i, (split, total, bit)) in operations.into_iter().enumerate() {
        let decoded = if i % 7 == 0 {
            binary_via_intervals(&mut fast, split, total)
        } else if total == 4096 {
            fast.bit12(split)
        } else {
            fast.binary(split, total)
        };
        assert_eq!(decoded, Ok(bit));
        assert_eq!(decoded, binary_via_intervals(&mut general, split, total));
        assert_eq!(fast.position(), general.position());
    }
    for shift in [0, 1, 6, 12, 32, u32::MAX] {
        let mut a = RangeDecoder::new(&bytes).unwrap();
        let mut b = RangeDecoder::new(&bytes).unwrap();
        let mut probability = 2048u16;
        let mut reference = 2048u32;
        for _ in 0..1024 {
            let expected = binary_via_intervals(&mut b, reference, 4096);
            let actual = a.adaptive_bit12(&mut probability, shift);
            assert_eq!(actual, expected);
            if let Ok(bit) = expected {
                let shift = shift.clamp(1, 12);
                reference = if bit {
                    reference - (reference >> shift)
                } else {
                    reference + ((4096 - reference) >> shift)
                };
            }
            assert_eq!(u32::from(probability), reference);
            assert_eq!(a.position(), b.position());
        }
    }
}

#[test]
fn binary_rejects_pending_thresholds_and_preserves_error_precedence() {
    let mut decoder = RangeDecoder::new(&[0; 5]).unwrap();
    decoder.threshold(2).unwrap();
    assert_eq!(decoder.binary(1, 2), Err(CodecError::InvalidData));
    assert_eq!(decoder.remove(0, 1), Err(CodecError::InvalidData));
    for (split, total) in [(0, 0), (0, 2), (2, 2), (3, 2), (u32::MAX, u32::MAX)] {
        let mut decoder = RangeDecoder::new(&[0; 5]).unwrap();
        assert_eq!(
            decoder.binary(1, 4096),
            Err(CodecError::UnexpectedEndOfInput)
        );
        assert_eq!(decoder.binary(1, 2), Err(CodecError::UnexpectedEndOfInput));
        assert_eq!(decoder.binary(split, total), Err(CodecError::InvalidData));
        assert_eq!(decoder.uniform(2), Err(CodecError::InvalidData));
    }
}

#[test]
fn empty_finalization_and_long_pending_carries_survive_reset() {
    let mut encoder = RangeEncoder::new();
    encoder.flush().unwrap();
    assert_eq!(encoder.as_slice(), &[0; 5]);
    encoder.flush().unwrap();
    assert_eq!(encoder.as_slice(), &[0; 5]);
    assert_eq!(encoder.encode(0, 1, 1), Err(CodecError::InvalidData));
    encoder.reset();
    let mut max_pending = 0;
    for _ in 0..65536 {
        encoder.encode(255, 1, 256).unwrap();
        max_pending = max_pending.max(encoder.pending_bytes());
    }
    assert!(max_pending > 60000);
    encoder.flush().unwrap();
    let bytes = encoder.as_slice().to_vec();
    let mut decoder = RangeDecoder::new(&bytes).unwrap();
    for _ in 0..65536 {
        assert_eq!(decoder.uniform(256), Ok(255));
    }
    encoder.reset();
    assert_eq!(encoder.pending_bytes(), 0);
    assert!(encoder.is_empty());
    assert_eq!(encoder.finish().unwrap(), [0; 5]);
}
