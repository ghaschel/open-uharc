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
