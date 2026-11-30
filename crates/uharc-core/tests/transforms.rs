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
