use uharc_core::shared::{crypto, filter};
#[test]
fn transforms_match_pinned_reference_and_are_reversible() {
    for id in 0..7 {
        let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../tests/fixtures/rust-native");
        let input = std::fs::read(root.join(format!("filter-{id}.input"))).unwrap();
        let expected = std::fs::read(root.join(format!("filter-{id}.expected"))).unwrap();
        let mut actual = input.clone();
        match id {
            0 | 1 => {
                assert!(filter::forward_executable(&mut actual, false).unwrap());
            }
            2..=5 => {
                assert!(filter::forward_multimedia(&mut actual));
            }
            _ => filter::restore_fax(&mut actual).unwrap(),
        }
        assert_eq!(actual, expected, "forward {id}");
        match id {
            0 | 1 => {
                filter::restore_executable(&mut actual, false).unwrap();
            }
            2..=5 => {
                filter::restore_multimedia(&mut actual);
            }
            _ => continue,
        }
        assert_eq!(actual, input, "inverse {id}");
        if id < 2 {
            let mut actual = input.clone();
            filter::forward_executable(&mut actual, true).unwrap();
            assert_eq!(
                actual,
                std::fs::read(root.join(format!("filter-{id}-ppm.expected"))).unwrap()
            );
            filter::restore_executable(&mut actual, true).unwrap();
            assert_eq!(actual, input);
        }
        for len in [0, 1, 35, 1023] {
            let mut bytes = input[..len].to_vec();
            assert!(!filter::forward_executable(&mut bytes, false).unwrap());
            assert!(!filter::forward_multimedia(&mut bytes));
            assert_eq!(bytes, input[..len]);
        }
    }
}

#[test]
fn encryption_matches_sections_and_streams_can_be_interleaved() {
    let input = include_bytes!("../../../tests/fixtures/rust-native/crypto.input");
    let mut bytes = input.to_vec();
    let key = crypto::CryptoKey::new(&[b'p', 255, b'w']);
    let default = crypto::CryptoKey::new(crypto::DEFAULT_PASSWORD);
    key.apply_section(&mut bytes[..256]);
    for range in [256..384, 384..512, 512..640] {
        key.apply_section(&mut bytes[range.clone()]);
        default.apply_section(&mut bytes[range]);
    }
    assert_eq!(
        bytes,
        include_bytes!("../../../tests/fixtures/rust-native/crypto.expected")
    );
    let mut bytes = input.to_vec();
    crypto::metadata_crypt(&mut bytes, &[b'p', 255, b'w'], 0x1234abcd).unwrap();
    assert_eq!(
        bytes,
        include_bytes!("../../../tests/fixtures/rust-native/metadata-crypto.expected")
    );
    crypto::metadata_crypt(&mut bytes, &[b'p', 255, b'w'], 0x1234abcd).unwrap();
    assert_eq!(&bytes, input);
    let mut a = key.stream();
    let mut b = key.stream();
    let mut x = input.to_vec();
    let mut y = input.to_vec();
    a.apply(&mut x[..77]);
    b.apply(&mut y[..300]);
    a.apply(&mut x[77..]);
    b.apply(&mut y[300..]);
    assert_eq!(x, y);
    key.apply_section(&mut x);
    assert_eq!(&x, input);
}

#[test]
fn multimedia_all_strides_tails_and_direction_changes_match_scalar_model() {
    // Independent per-channel predictor: no packed shift register or block loop.
    fn model(bytes: &mut [u8], stride: usize, inverse: bool) {
        let mut previous = [0u8; 4];
        let mut negative = [false; 4];
        for (i, byte) in bytes.iter_mut().enumerate().skip(36) {
            let lane = i % stride;
            let raw = *byte;
            if inverse {
                let delta = if negative[lane] {
                    raw.wrapping_neg()
                } else {
                    raw
                };
                *byte = previous[lane].wrapping_add(delta);
                negative[lane] ^= raw & 128 != 0;
                previous[lane] = *byte;
            } else {
                let delta = raw.wrapping_sub(previous[lane]);
                *byte = if negative[lane] {
                    delta.wrapping_neg()
                } else {
                    delta
                };
                negative[lane] ^= *byte & 128 != 0;
                previous[lane] = raw;
            }
        }
    }
    let root =
        std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../../tests/fixtures/rust-native");
    for stride in 1..=4 {
        let fixture = if stride == 3 { 2 } else { 3 };
        let header = std::fs::read(root.join(format!("filter-{fixture}.input"))).unwrap();
        for length in (1024..1089).chain([4097, 65539]) {
            for alignment in 0..8 {
                let mut storage = vec![0; alignment + length];
                let input = &mut storage[alignment..];
                input[..36].copy_from_slice(&header[..36]);
                if stride != 3 {
                    input[22] = if stride == 1 { 1 } else { 2 };
                    input[34] = if stride == 4 { 16 } else { 8 };
                }
                let mut random = 0xcafe1234u32;
                for (i, byte) in input.iter_mut().enumerate().skip(36) {
                    random ^= random << 13;
                    random ^= random >> 17;
                    random ^= random << 5;
                    *byte = if i % 11 < 4 {
                        [0, 127, 128, 255][i % 4]
                    } else {
                        random as u8
                    };
                }
                let original = input.to_vec();
                let mut expected = original.clone();
                model(&mut expected, stride, false);
                assert!(filter::forward_multimedia(input));
                assert_eq!(
                    input, expected,
                    "stride {stride}, length {length}, alignment {alignment}"
                );
                assert!(filter::restore_multimedia(input));
                assert_eq!(input, original);
                // Arbitrary filtered bytes must also preserve inverse semantics.
                let mut expected = original.clone();
                model(&mut expected, stride, true);
                assert!(filter::restore_multimedia(input));
                assert_eq!(input, expected);
            }
        }
    }
}

#[test]
fn crypto_chunk_boundaries_preserve_wraps_and_section_resets() {
    for password in [
        b"".as_slice(),
        b"p",
        b"a longer password with wrapping indices",
    ] {
        let key = crypto::CryptoKey::new(password);
        let input: Vec<_> = (0..=255).cycle().take(4099).collect();
        let mut expected = input.clone();
        key.apply_section(&mut expected);
        for chunk in [1, 2, 3, 7, 15, 16, 17, 254, 255, 256, 257, 1024] {
            let mut actual = input.clone();
            let mut stream = key.stream();
            stream.apply(&mut []);
            for part in actual.chunks_mut(chunk) {
                stream.apply(part);
                stream.apply(&mut []);
            }
            assert_eq!(actual, expected, "chunk {chunk}");
            key.apply_section(&mut actual);
            assert_eq!(actual, input);
        }
    }
}

#[test]
fn executable_scans_preserve_frozen_tables_flags_and_tails() {
    // Frozen modern transforms from 545dd5a, independently of candidate scans.
    // Sparse edits store complete expected outputs compactly: all unlisted bytes
    // must remain equal to the input, including the final fifteen-byte tail.
    let mut records =
        &include_bytes!("../../../tests/fixtures/rust-native/executable-scan/cases.bin")[..];
    fn u32_le(records: &mut &[u8]) -> usize {
        let value = u32::from_le_bytes(records[..4].try_into().unwrap()) as usize;
        *records = &records[4..];
        value
    }
    let mut case = 0;
    while !records.is_empty() {
        let length = u32_le(&mut records);
        let input = &records[..length];
        records = &records[length..];
        for inverse in [false, true] {
            for ppm_swap in [false, true] {
                let applied = records[0] != 0;
                records = &records[1..];
                let mut expected = input.to_vec();
                for _ in 0..u32_le(&mut records) {
                    let at = u32_le(&mut records);
                    expected[at] = records[0];
                    records = &records[1..];
                }
                // Vary the allocation-relative start while preserving input.
                let offset = case % 16;
                let mut storage = vec![0; offset + length];
                let actual = &mut storage[offset..];
                actual.copy_from_slice(input);
                let result = if inverse {
                    filter::restore_executable(actual, ppm_swap)
                } else {
                    filter::forward_executable(actual, ppm_swap)
                };
                assert_eq!(
                    result.unwrap(),
                    applied,
                    "case {case}, {inverse}, {ppm_swap}"
                );
                assert_eq!(actual, expected, "case {case}, {inverse}, {ppm_swap}");
            }
        }
        case += 1;
    }
    assert!(case > 2000);
}

#[test]
fn relocation_planes_match_independent_word_and_plane_oracles() {
    fn expected(input: &[u8], start: usize, count: usize, inverse: bool) -> Vec<u8> {
        let mut result = input.to_vec();
        let length = count * 4;
        if inverse {
            let mut previous = [0_u16; 2];
            for record in 0..count {
                for (channel, previous) in previous.iter_mut().enumerate() {
                    let delta = u16::from_le_bytes([
                        input[start + channel * 2 * count + record],
                        input[start + (channel * 2 + 1) * count + record],
                    ]);
                    let value = delta.wrapping_add(*previous);
                    *previous = value;
                    let at = start + record * 4 + channel * 2;
                    result[at..at + 2].copy_from_slice(&value.to_le_bytes());
                }
            }
        } else {
            let words: Vec<_> = input[start..start + length]
                .as_chunks::<2>()
                .0
                .iter()
                .copied()
                .map(u16::from_le_bytes)
                .collect();
            let deltas: Vec<_> = words
                .iter()
                .enumerate()
                .flat_map(|(i, &word)| {
                    word.wrapping_sub(if i < 2 { 0 } else { words[i - 2] })
                        .to_le_bytes()
                })
                .collect();
            for (plane, output) in result[start..start + length]
                .chunks_exact_mut(count)
                .enumerate()
            {
                for (record, byte) in output.iter_mut().enumerate() {
                    *byte = deltas[record * 4 + plane];
                }
            }
        }
        result
    }
    for count in (16_usize..48).chain([255, 256, 257, 8191, 8192]) {
        for start in 28..44 {
            let tail = 15 + (count + start) % 16;
            let length = 1024.max(start + count * 4 + tail);
            let mut input = vec![0x90_u8; length];
            input[..28].fill(0);
            input[..2].copy_from_slice([b"MZ", b"ZM", b"MQ"][count % 3]);
            input[6..8].copy_from_slice(&(count as u16).to_le_bytes());
            input[24..26].copy_from_slice(&(start as u16).to_le_bytes());
            for (i, byte) in input[start..start + count * 4].iter_mut().enumerate() {
                *byte = (i as u8).wrapping_mul(37).wrapping_add((i >> 8) as u8);
            }
            input[length - 1] = 0xe8;
            for inverse in [false, true] {
                let expected = expected(&input, start, count, inverse);
                for ppm_swap in [false, true] {
                    let offset = (count + start) % 16;
                    let mut storage = vec![0; offset + length];
                    let actual = &mut storage[offset..];
                    actual.copy_from_slice(&input);
                    let applied = if inverse {
                        filter::restore_executable(actual, ppm_swap)
                    } else {
                        filter::forward_executable(actual, ppm_swap)
                    }
                    .unwrap();
                    assert!(applied);
                    assert_eq!(
                        actual, expected,
                        "count={count} start={start} inverse={inverse} swap={ppm_swap}"
                    );
                }
            }
        }
    }
}

#[test]
fn relocation_rejections_preserve_bytes_and_applied_flags() {
    for (length, count, start, signature, applied) in [
        (1023, 16_u16, 28_u16, b"MZ", false),
        (1024, 16, 28, b"XX", false),
        (1024, 15, 28, b"MZ", true),
        (1024, 8193, 28, b"MZ", true),
        (1024, 16, 27, b"MZ", true),
        (1024, 257, 28, b"MZ", true),
        (1052, 256, 28, b"MZ", true),
        (1066, 256, 28, b"MZ", true),
        (65613, 16, 65535, b"MZ", true),
    ] {
        let mut input = vec![0x90_u8; length];
        input[..28].fill(0);
        input[..2].copy_from_slice(signature);
        input[6..8].copy_from_slice(&count.to_le_bytes());
        input[24..26].copy_from_slice(&start.to_le_bytes());
        for inverse in [false, true] {
            for ppm_swap in [false, true] {
                let mut actual = input.clone();
                let flag = if inverse {
                    filter::restore_executable(&mut actual, ppm_swap)
                } else {
                    filter::forward_executable(&mut actual, ppm_swap)
                }
                .unwrap();
                assert_eq!(flag, applied);
                assert_eq!(actual, input, "length={length} count={count} start={start}");
            }
        }
    }
}

#[test]
fn multimedia_forward_sign_prefix_matches_channel_oracle() {
    // Exhaustively derive the state transition from the original output rule.
    // Zero holds direction; 0x80 toggles it; other deltas reset it to their sign.
    for delta in 0_u8..=255 {
        for direction in [false, true] {
            let output = if direction {
                delta.wrapping_neg()
            } else {
                delta
            };
            let original_next = direction ^ (output >= 128);
            let affine_next = (delta >= 128) ^ ((delta & 127 == 0) && direction);
            assert_eq!(
                affine_next, original_next,
                "delta={delta} direction={direction}"
            );
        }
    }
    fn model(input: &[u8], stride: usize) -> Vec<u8> {
        let mut output = input.to_vec();
        let mut previous = [0_u8; 4];
        let mut direction = [false; 4];
        for (i, byte) in output.iter_mut().enumerate().skip(36) {
            let lane = i % stride;
            let raw = *byte;
            let delta = raw.wrapping_sub(previous[lane]);
            *byte = if direction[lane] {
                delta.wrapping_neg()
            } else {
                delta
            };
            direction[lane] ^= *byte >= 128;
            previous[lane] = raw;
        }
        output
    }
    let wav = include_bytes!("../../../tests/fixtures/rust-native/filter-3.input");
    let bmp = include_bytes!("../../../tests/fixtures/rust-native/filter-2.input");
    let voc = include_bytes!("../../../tests/fixtures/rust-native/filter-5.input");
    let mut cases = 0;
    for (header, stride, channels, bits) in [
        (wav, 1, 1, 8),
        (wav, 2, 2, 8),
        (wav, 2, 1, 16),
        (wav, 4, 2, 16),
        (bmp, 3, 0, 0),
        (voc, 1, 0, 0),
    ] {
        for base in [1024, 4096] {
            for tail in 0..16 {
                let length = base + tail;
                for pattern in 0..4 {
                    let mut input = vec![0_u8; length];
                    input[..36].copy_from_slice(&header[..36]);
                    if channels != 0 {
                        input[22] = channels;
                        input[34] = bits;
                    }
                    let mut previous = [0_u8; 4];
                    let mut random = 0x9746a31b_u32;
                    for (i, byte) in input.iter_mut().enumerate().skip(36) {
                        let lane = i % stride;
                        let frame = (i - 36) / stride;
                        random ^= random << 13;
                        random ^= random >> 17;
                        random ^= random << 5;
                        let delta = match pattern {
                            0 => {
                                if frame % 67 == 66 {
                                    255
                                } else {
                                    0
                                }
                            }
                            1 => {
                                if frame % 67 == 65 {
                                    1
                                } else {
                                    128
                                }
                            }
                            2 => [
                                0, 128, 128, 0, 128, 1, 0, 255, 128, 0, 127, 129, 0, 0, 128, 128,
                            ][(frame + lane) % 16],
                            _ => match frame % 11 {
                                0 | 7 => random as u8,
                                1..=3 | 8 => 128,
                                _ => 0,
                            },
                        };
                        previous[lane] = previous[lane].wrapping_add(delta);
                        *byte = previous[lane];
                    }
                    let expected = model(&input, stride);
                    for alignment in 0..16 {
                        let mut storage = vec![0xa5; alignment + length + 16];
                        let actual = &mut storage[alignment..alignment + length];
                        actual.copy_from_slice(&input);
                        assert!(filter::forward_multimedia(actual));
                        assert_eq!(
                            actual, expected,
                            "stride={stride} bits={bits} length={length} pattern={pattern} alignment={alignment}"
                        );
                        assert!(storage[..alignment].iter().all(|&byte| byte == 0xa5));
                        assert!(
                            storage[alignment + length..]
                                .iter()
                                .all(|&byte| byte == 0xa5)
                        );
                        cases += 1;
                    }
                }
            }
        }
    }
    assert_eq!(cases, 12288);
}

#[test]
fn multimedia_inverse_arbitrary_bytes_match_channel_oracle() {
    // Catch lost exclusive sign state, wrapping-prefix errors and stride-three
    // phase/carry mistakes without generating expectations through forward filtering.
    fn model(input: &[u8], stride: usize) -> Vec<u8> {
        let mut output = input.to_vec();
        let mut history = [0_u8; 4];
        let mut direction = [false; 4];
        for (i, byte) in output.iter_mut().enumerate().skip(36) {
            let lane = i % stride;
            let encoded = *byte;
            let delta = if direction[lane] {
                encoded.wrapping_neg()
            } else {
                encoded
            };
            direction[lane] ^= encoded >= 128;
            *byte = history[lane].wrapping_add(delta);
            history[lane] = *byte;
        }
        output
    }
    let wav = include_bytes!("../../../tests/fixtures/rust-native/filter-3.input");
    let bmp = include_bytes!("../../../tests/fixtures/rust-native/filter-2.input");
    let voc = include_bytes!("../../../tests/fixtures/rust-native/filter-5.input");
    let mut cases = 0;
    for (header, stride, channels, bits) in [
        (wav, 1, 1, 8),
        (wav, 2, 2, 8),
        (wav, 2, 1, 16),
        (wav, 4, 2, 16),
        (bmp, 3, 0, 0),
        (voc, 1, 0, 0),
    ] {
        for base in [1024, 4096] {
            for tail in 0..16 {
                let length = base + tail;
                for pattern in 0..6 {
                    let mut input = vec![0_u8; length];
                    input[..36].copy_from_slice(&header[..36]);
                    if channels != 0 {
                        input[22] = channels;
                        input[34] = bits;
                    }
                    let mut random = 0xd8b12f63_u32;
                    for (i, byte) in input.iter_mut().enumerate().skip(36) {
                        let lane = i % stride;
                        let frame = (i - 36) / stride;
                        random ^= random << 13;
                        random ^= random >> 17;
                        random ^= random << 5;
                        *byte = match pattern {
                            0 => 0,
                            1 => {
                                if frame % 67 == 65 {
                                    1
                                } else {
                                    128
                                }
                            }
                            2 => 255,
                            3 => [
                                127, 128, 0, 255, 129, 1, 0, 128, 128, 0, 0, 0, 255, 128, 1, 127,
                            ][(frame + lane) % 16],
                            4 => (frame + lane * 71) as u8,
                            _ => random as u8,
                        };
                    }
                    let expected = model(&input, stride);
                    if stride == 1 && pattern == 1 {
                        assert_eq!(&expected[36..44], &[128, 0, 128, 0, 128, 0, 128, 0]);
                    }
                    if stride == 1 && pattern == 2 {
                        assert_eq!(&expected[36..44], &[255, 0, 255, 0, 255, 0, 255, 0]);
                    }
                    for alignment in 0..16 {
                        let mut storage = vec![0xa5; alignment + length + 16];
                        let actual = &mut storage[alignment..alignment + length];
                        actual.copy_from_slice(&input);
                        assert!(filter::restore_multimedia(actual));
                        assert_eq!(
                            actual, expected,
                            "stride={stride} bits={bits} length={length} pattern={pattern} alignment={alignment}"
                        );
                        assert!(storage[..alignment].iter().all(|&byte| byte == 0xa5));
                        assert!(
                            storage[alignment + length..]
                                .iter()
                                .all(|&byte| byte == 0xa5)
                        );
                        cases += 1;
                    }
                }
            }
        }
    }
    assert_eq!(cases, 18432);
}
