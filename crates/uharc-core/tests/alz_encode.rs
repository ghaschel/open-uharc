use uharc_core::{
    context::EncodeContext,
    encoders::alz::AlzEncoder,
    options::{CodecOrder, EncoderOptions, FilterFlags},
    progress::NoProgress,
    shared::filter::{FilterOptions, forward_filter},
};
fn fixture(name: &str, extension: &str) -> Vec<u8> {
    std::fs::read(format!(
        "{}/../../tests/fixtures/rust-native/alz/decode/{name}.{extension}",
        env!("CARGO_MANIFEST_DIR")
    ))
    .unwrap()
}
#[test]
fn encoder_matches_frozen_payloads() {
    let mut encoder = AlzEncoder::new();
    let cases = include_str!("../../../tests/fixtures/rust-native/alz/decode/cases.tsv");
    for line in cases.lines().skip(1).chain(cases.lines().take(1)) {
        let fields: Vec<_> = line.split('\t').collect();
        let name = fields[0];
        let order = CodecOrder::try_from(fields[1].parse::<u8>().unwrap()).unwrap();
        let ends: Vec<u32> = fields[3].split(',').map(|s| s.parse().unwrap()).collect();
        let mut input = fixture(name, "input");
        let expected = fixture(name, "packed");
        let mut start = 0;
        for &end in &ends {
            forward_filter(
                &mut input[start..end as usize],
                &FilterOptions {
                    flags: FilterFlags::from_bits(fields[2].parse().unwrap()),
                    ppm_byte_swap: false,
                    legacy04: false,
                },
            )
            .unwrap();
            start = end as usize;
        }
        let options = EncoderOptions {
            mode: order.mode(),
            ..EncoderOptions::default()
        };
        let actual = encoder
            .encode_with_order(
                &input,
                &ends,
                order,
                &mut EncodeContext {
                    options: &options,
                    progress: &mut NoProgress,
                },
            )
            .unwrap_or_else(|e| panic!("{name}: {e:?}"));
        assert!(
            actual == expected,
            "{name}: length {} vs {}, first difference {:?}",
            actual.len(),
            expected.len(),
            actual.iter().zip(&expected).position(|(a, b)| a != b)
        );
    }
}

#[test]
fn independent_encoders_reuse_buffers_after_errors_and_reset() {
    let input = fixture("pattern-alphabet-m3", "input");
    let expected = fixture("pattern-alphabet-m3", "packed");
    std::thread::scope(|scope| {
        for _ in 0..3 {
            scope.spawn(|| {
                let mut encoder = AlzEncoder::new();
                let order = CodecOrder::try_from(75).unwrap();
                let options = EncoderOptions {
                    mode: order.mode(),
                    ..EncoderOptions::default()
                };
                let mut context = EncodeContext {
                    options: &options,
                    progress: &mut NoProgress,
                };
                assert!(
                    encoder
                        .encode_with_order(&input, &[4097, 4096], order, &mut context)
                        .is_err()
                );
                for _ in 0..2 {
                    assert_eq!(
                        encoder
                            .encode_with_order(&input, &[], order, &mut context)
                            .unwrap(),
                        expected
                    );
                    encoder.reset();
                }
            });
        }
    });
}
