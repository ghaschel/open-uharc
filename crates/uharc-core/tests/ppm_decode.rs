use uharc_core::{
    context::DecodeContext,
    decoders::ppm::PpmDecoder,
    options::{DecoderOptions, FilterFlags},
    progress::NoProgress,
    shared::filter::{FilterOptions, inverse_filter},
};
fn fixture(name: &str, extension: &str) -> Vec<u8> {
    std::fs::read(format!(
        "{}/../../tests/fixtures/rust-native/ppm/{name}.{extension}",
        env!("CARGO_MANIFEST_DIR")
    ))
    .unwrap()
}
fn decode(
    decoder: &mut PpmDecoder,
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
    let mut decoder = PpmDecoder::new();
    let cases = include_str!("../../../tests/fixtures/rust-native/ppm/cases.tsv");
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
                    ppm_byte_swap: true,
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
fn truncated_and_malformed_payloads_are_bounded_and_reusable() {
    let mut decoder = PpmDecoder::new();
    let packed = fixture("pattern-noise-mx", "packed");
    let expected = fixture("pattern-noise-mx", "input");
    for n in [0, 1, 2, 3, 4, 5, 8, 16, 64, packed.len() / 2] {
        let mut out = vec![0xa5; expected.len() + 2];
        assert!(
            decode(
                &mut decoder,
                &packed[..n],
                &mut out[1..expected.len() + 1],
                30,
                &[]
            )
            .is_err(),
            "prefix {n}"
        );
        assert_eq!((out[0], *out.last().unwrap()), (0xa5, 0xa5));
    }
    let mut seed = 0x12345678u32;
    for n in 0..256 {
        let input: Vec<u8> = (0..n)
            .map(|_| {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                (seed >> 24) as u8
            })
            .collect();
        let mut out = [0xa5; 259];
        let _ = decode(&mut decoder, &input, &mut out[1..258], 24, &[]);
        assert_eq!((out[0], out[258]), (0xa5, 0xa5));
    }
    let mut out = vec![0; expected.len()];
    assert!(
        decode(
            &mut decoder,
            &packed,
            &mut out,
            30,
            &[9, 8, expected.len() as u32]
        )
        .is_err()
    );
    decode(&mut decoder, &packed, &mut out, 30, &[]).unwrap();
    inverse_filter(
        &mut out,
        &FilterOptions {
            flags: FilterFlags::from_bits(1),
            ppm_byte_swap: true,
            legacy04: false,
        },
    )
    .unwrap();
    assert_eq!(out, expected);
}

#[test]
fn concurrent_decoders_reset_without_shared_prediction_state() {
    std::thread::scope(|scope| {
        let mut handles = Vec::new();
        for name in [
            "pattern-mixed-mx",
            "media-wav16-mx-on",
            "mozilla-prefix-630000",
        ] {
            handles.push(scope.spawn(move || {
                let line = include_str!("../../../tests/fixtures/rust-native/ppm/cases.tsv")
                    .lines()
                    .find(|line| line.starts_with(&format!("{name}\t")))
                    .unwrap();
                let order = line.split('\t').nth(1).unwrap().parse().unwrap();
                let packed = fixture(name, "packed");
                let expected = fixture(name, "input");
                let mut decoder = PpmDecoder::new();
                for _ in 0..2 {
                    let mut out = vec![0; expected.len()];
                    decode(&mut decoder, &packed, &mut out, order, &[]).unwrap();
                    inverse_filter(
                        &mut out,
                        &FilterOptions {
                            flags: FilterFlags::from_bits(1),
                            ppm_byte_swap: true,
                            legacy04: false,
                        },
                    )
                    .unwrap();
                    assert_eq!(out, expected);
                    decoder.reset();
                }
            }));
        }
        for handle in handles {
            handle.join().unwrap();
        }
    });
}
