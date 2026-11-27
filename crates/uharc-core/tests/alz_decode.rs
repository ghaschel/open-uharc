use uharc_core::{
    context::DecodeContext,
    decoders::alz::AlzDecoder,
    options::{DecoderOptions, FilterFlags},
    progress::NoProgress,
    shared::filter::{FilterOptions, inverse_filter},
};
fn fixture(name: &str, extension: &str) -> Vec<u8> {
    std::fs::read(format!(
        "{}/../../tests/fixtures/rust-native/alz/decode/{name}.{extension}",
        env!("CARGO_MANIFEST_DIR")
    ))
    .unwrap()
}
fn decode(
    decoder: &mut AlzDecoder,
    input: &[u8],
    output: &mut [u8],
    order: u8,
    ends: &[u32],
) -> Result<(), uharc_core::error::CodecError> {
    decoder.decode(
        input,
        output,
        ends,
        &mut DecodeContext {
            options: &DecoderOptions::from_header(6, 1, order).unwrap(),
            progress: &mut NoProgress,
        },
    )
}
#[test]
fn frozen_payloads_cover_levels_overlap_wrap_multimedia_and_rebuilds() {
    let mut decoder = AlzDecoder::new();
    let cases = include_str!("../../../tests/fixtures/rust-native/alz/decode/cases.tsv");
    for line in cases.lines() {
        let fields: Vec<_> = line.split('\t').collect();
        let name = fields[0];
        let order = fields[1].parse().unwrap();
        let flags = fields[2].parse().unwrap();
        let ends: Vec<u32> = fields[3].split(',').map(|s| s.parse().unwrap()).collect();
        let input = fixture(name, "input");
        let packed = fixture(name, "packed");
        let mut output = vec![0; input.len()];
        decode(&mut decoder, &packed, &mut output, order, &ends).unwrap_or_else(|e| {
            panic!(
                "{name}: {e:?}, first difference {:?}",
                output.iter().zip(&input).position(|(a, b)| a != b)
            )
        });
        let mut start = 0;
        for &end in &ends {
            inverse_filter(
                &mut output[start..end as usize],
                &FilterOptions {
                    flags: FilterFlags::from_bits(flags),
                    ppm_byte_swap: false,
                    legacy04: false,
                },
            )
            .unwrap();
            start = end as usize;
        }
        assert_eq!(output.len(), input.len());
        assert!(
            output == input,
            "{name}: first difference {:?}",
            output.iter().zip(&input).position(|(a, b)| a != b)
        );
    }
}
#[test]
fn truncation_malformed_input_and_reuse_are_bounded() {
    let mut decoder = AlzDecoder::new();
    let packed = fixture("pattern-noise-m3", "packed");
    let expected = fixture("pattern-noise-m3", "input");
    for n in [0, 1, 2, 3, 4, 5, 8, 16, 64, packed.len() / 2] {
        let mut output = vec![0xa5; expected.len() + 2];
        assert!(
            decode(
                &mut decoder,
                &packed[..n],
                &mut output[1..expected.len() + 1],
                72,
                &[]
            )
            .is_err(),
            "prefix {n}"
        );
        assert_eq!((output[0], *output.last().unwrap()), (0xa5, 0xa5));
    }
    let mut seed = 0x12345678u32;
    for n in 0..256 {
        let input: Vec<u8> = (0..n)
            .map(|_| {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                (seed >> 24) as u8
            })
            .collect();
        let mut output = [0xa5; 259];
        let _ = decode(&mut decoder, &input, &mut output[1..258], 40, &[]);
        assert_eq!((output[0], output[258]), (0xa5, 0xa5));
    }
    let mut output = vec![0; expected.len()];
    // The wire order comes from the reference, not the candidate encoder.
    let order = include_str!("../../../tests/fixtures/rust-native/alz/decode/cases.tsv")
        .lines()
        .find(|s| s.starts_with("pattern-noise-m3\t"))
        .unwrap()
        .split('\t')
        .nth(1)
        .unwrap()
        .parse()
        .unwrap();
    decode(&mut decoder, &packed, &mut output, order, &[]).unwrap();
    assert_eq!(output, expected);
    assert!(
        decode(
            &mut decoder,
            &packed,
            &mut output,
            order,
            &[9, 8, expected.len() as u32]
        )
        .is_err()
    );
}
#[test]
fn independent_decoders_can_run_concurrently() {
    let packed = fixture("pattern-one-m3", "packed");
    let expected = fixture("pattern-one-m3", "input");
    std::thread::scope(|scope| {
        for _ in 0..3 {
            scope.spawn(|| {
                let mut decoder = AlzDecoder::new();
                for _ in 0..2 {
                    let mut out = vec![0; expected.len()];
                    decode(&mut decoder, &packed, &mut out, 72, &[]).unwrap();
                    assert_eq!(out, expected);
                    decoder.reset();
                }
            });
        }
    });
}

#[test]
fn invalid_new_distance_and_unbounded_escape_runs_are_rejected() {
    use uharc_core::{error::CodecError, shared::rangecoder::RangeEncoder};
    let mut stream = RangeEncoder::new();
    stream.encode(0, 1, 11).unwrap(); // Initial plain selector.
    stream.encode(1, 33, 101).unwrap(); // First token: new-distance match.
    for _ in 0..4 {
        stream.encode_fixed12(2048, 2048).unwrap();
    }
    // Long-distance path 16 -> 32 -> 40 -> 44 -> terminal, before any output.
    let mut decoder = AlzDecoder::new();
    assert_eq!(
        decode(
            &mut decoder,
            &stream.finish().unwrap(),
            &mut [0; 8],
            40,
            &[]
        ),
        Err(CodecError::InvalidData)
    );
    let mut stream = RangeEncoder::new();
    stream.encode(0, 1, 11).unwrap();
    for _ in 0..65 {
        stream.encode(0, 1, 101).unwrap();
        stream.encode(0, 1, 11).unwrap();
    }
    assert_eq!(
        decode(
            &mut decoder,
            &stream.finish().unwrap(),
            &mut [0; 8],
            40,
            &[]
        ),
        Err(CodecError::InvalidData)
    );
}

#[test]
fn initial_zero_distance_expands_zeros_and_respects_the_output_limit() {
    use uharc_core::{error::CodecError, shared::rangecoder::RangeEncoder};
    let mut stream = RangeEncoder::new();
    stream.encode(0, 1, 11).unwrap(); // Plain selector.
    stream.encode(34, 11, 101).unwrap(); // Repeat the initial zero distance.
    // Length path 10 -> 18 -> 30 -> 62 -> 254 -> terminal: length 255.
    for _ in 0..5 {
        stream.encode_fixed12(2048, 2048).unwrap();
    }
    let packed = stream.finish().unwrap();
    let mut decoder = AlzDecoder::new();
    let mut guarded = [0xa5; 257];
    assert_eq!(
        decode(&mut decoder, &packed, &mut guarded[1..255], 40, &[]),
        Err(CodecError::InvalidData)
    );
    assert_eq!(guarded, [0xa5; 257]);
    decode(&mut decoder, &packed, &mut guarded[1..256], 40, &[]).unwrap();
    assert_eq!(&guarded[1..256], &[0; 255]);
    assert_eq!((guarded[0], guarded[256]), (0xa5, 0xa5));
}
