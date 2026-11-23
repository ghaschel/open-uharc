use uharc_core::{
    context::{DecodeContext, EncodeContext},
    decoders::lzp::LzpDecoder,
    encoders::lzp::LzpEncoder,
    options::{CompressionMode, DecoderOptions, DictionarySetting, DictionarySize, EncoderOptions},
    progress::NoProgress,
};
fn options(order: u8) -> EncoderOptions {
    EncoderOptions {
        mode: CompressionMode::Lzp,
        dictionary: DictionarySetting::Limit(DictionarySize::from_kib(1 << (order - 8)).unwrap()),
        multimedia: false,
    }
}
fn encode(e: &mut LzpEncoder, input: &[u8], ends: &[u32], o: &EncoderOptions) -> Vec<u8> {
    e.encode(
        input,
        ends,
        &mut EncodeContext {
            options: o,
            progress: &mut NoProgress,
        },
    )
    .unwrap()
}
fn decode(
    d: &mut LzpDecoder,
    packed: &[u8],
    output: &mut [u8],
    ends: &[u32],
    order: u8,
) -> Result<(), uharc_core::error::CodecError> {
    d.decode(
        packed,
        output,
        ends,
        &mut DecodeContext {
            options: &DecoderOptions::from_header(6, 1, order).unwrap(),
            progress: &mut NoProgress,
        },
    )
}
fn fixture(name: &str, suffix: &str) -> Vec<u8> {
    std::fs::read(format!(
        "{}/../../tests/fixtures/rust-native/lzp/{name}.{suffix}",
        env!("CARGO_MANIFEST_DIR")
    ))
    .unwrap()
}
#[test]
fn pinned_payloads_cover_wrap_runs_and_solid_resets() {
    let mut e = LzpEncoder::new();
    let mut d = LzpDecoder::new();
    for (name, order, ends) in [
        ("run", 8, vec![]),
        ("wrap", 8, vec![]),
        ("noise", 12, vec![]),
        ("solid", 16, vec![70000, 77000, 80000, 82000, 150003]),
        ("partial", 8, vec![]),
        ("full-run", 8, vec![]),
        ("tail", 8, vec![]),
    ] {
        let input = fixture(name, "input");
        let expected = fixture(name, "packed");
        assert_eq!(
            encode(&mut e, &input, &ends, &options(order)),
            expected,
            "{name} encode"
        );
        let mut out = vec![0; input.len()];
        decode(&mut d, &expected, &mut out, &ends, order).unwrap();
        assert_eq!(out, input, "{name} decode");
    }
}
#[test]
fn independent_instances_reset_and_reuse() {
    let input = fixture("solid", "input");
    let expected = fixture("solid", "packed");
    let ends = [70000, 77000, 80000, 82000, 150003];
    std::thread::scope(|s| {
        for _ in 0..3 {
            s.spawn(|| {
                let mut e = LzpEncoder::new();
                let mut d = LzpDecoder::new();
                for _ in 0..2 {
                    assert_eq!(encode(&mut e, &input, &ends, &options(16)), expected);
                    let mut out = vec![0; input.len()];
                    decode(&mut d, &expected, &mut out, &ends, 16).unwrap();
                    assert_eq!(out, input);
                    e.reset();
                    d.reset();
                }
            });
        }
    });
}
#[test]
fn malformed_and_truncated_streams_are_bounded() {
    let packed = fixture("noise", "packed");
    let input = fixture("noise", "input");
    let mut d = LzpDecoder::new();
    for n in [0, 1, 2, 3, 4, 5, 8, 16, 64, packed.len() / 2] {
        let mut output = vec![0xa5; input.len() + 2];
        assert!(
            decode(
                &mut d,
                &packed[..n],
                &mut output[1..input.len() + 1],
                &[],
                12
            )
            .is_err()
        );
        assert_eq!(output[0], 0xa5);
        assert_eq!(*output.last().unwrap(), 0xa5);
    }
    let mut seed = 1u32;
    for n in 0..256 {
        let data: Vec<u8> = (0..n)
            .map(|_| {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                (seed >> 24) as u8
            })
            .collect();
        let mut out = [0xa5; 259];
        let _ = decode(&mut d, &data, &mut out[1..258], &[], 8);
        assert_eq!(out[0], 0xa5);
        assert_eq!(out[258], 0xa5);
    }
    let mut out = [0; 10];
    assert!(decode(&mut d, &packed, &mut out, &[9, 8, 10], 8).is_err());
    assert!(decode(&mut d, &packed, &mut out, &[11], 8).is_err());
    // Reuse after failure must have the same result as a fresh decoder.
    let mut out = vec![0; input.len()];
    decode(&mut d, &packed, &mut out, &[], 12).unwrap();
    assert_eq!(out, input);
}
