use uharc_core::{
    context::EncodeContext,
    encoders::ppm::{PpmEncoder, PpmTextProfile},
    options::{CodecOrder, EncoderOptions, FilterFlags},
    progress::NoProgress,
    shared::filter::{FilterOptions, forward_filter},
};
fn fixture(name: &str, extension: &str) -> Vec<u8> {
    std::fs::read(format!(
        "{}/../../tests/fixtures/rust-native/ppm/{name}.{extension}",
        env!("CARGO_MANIFEST_DIR")
    ))
    .unwrap()
}
#[test]
fn encoder_matches_frozen_payloads() {
    let mut encoder = PpmEncoder::new();
    let cases = include_str!("../../../tests/fixtures/rust-native/ppm/cases.tsv");
    for line in cases.lines().skip(1).chain(cases.lines().take(1)) {
        let fields: Vec<_> = line.split('\t').collect();
        let name = fields[0];
        let order = CodecOrder::try_from(fields[1].parse::<u8>().unwrap()).unwrap();
        let ends: Vec<u32> = fields[3].split(',').map(|s| s.parse().unwrap()).collect();
        let mut input = fixture(name, "input");
        let expected = fixture(name, "packed");
        let profile = PpmTextProfile::from_members(&input, &ends).unwrap();
        let mut start = 0;
        for &end in &ends {
            forward_filter(
                &mut input[start..end as usize],
                &FilterOptions {
                    flags: FilterFlags::from_bits(fields[2].parse().unwrap()),
                    ppm_byte_swap: true,
                    legacy04: false,
                },
            )
            .unwrap();
            start = end as usize;
        }
        let options = EncoderOptions {
            mode: order.mode(),
            multimedia: fields[4] == "1",
            ..EncoderOptions::default()
        };
        let actual = encoder
            .encode_preclassified(
                &input,
                &ends,
                order,
                profile,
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
fn concurrent_encoders_preserve_frozen_bytes_after_errors_and_reset() {
    std::thread::scope(|scope| {
        for name in [
            "pattern-alphabet-mx",
            "media-wav16-mx-on",
            "pattern-mixed-mx",
        ] {
            scope.spawn(move || {
                let line = include_str!("../../../tests/fixtures/rust-native/ppm/cases.tsv")
                    .lines()
                    .find(|s| s.starts_with(&format!("{name}\t")))
                    .unwrap();
                let fields: Vec<_> = line.split('\t').collect();
                let order = CodecOrder::try_from(fields[1].parse::<u8>().unwrap()).unwrap();
                let mut input = fixture(name, "input");
                let expected = fixture(name, "packed");
                let profile = PpmTextProfile::from_members(&input, &[]).unwrap();
                forward_filter(
                    &mut input,
                    &FilterOptions {
                        flags: FilterFlags::from_bits(1),
                        ppm_byte_swap: true,
                        legacy04: false,
                    },
                )
                .unwrap();
                let options = EncoderOptions {
                    mode: order.mode(),
                    multimedia: fields[4] == "1",
                    ..Default::default()
                };
                let mut context = EncodeContext {
                    options: &options,
                    progress: &mut NoProgress,
                };
                let mut encoder = PpmEncoder::new();
                assert!(
                    encoder
                        .encode_with_order(&input, &[4097, 4096], order, &mut context)
                        .is_err()
                );
                for _ in 0..2 {
                    assert_eq!(
                        encoder
                            .encode_preclassified(&input, &[], order, profile, &mut context)
                            .unwrap(),
                        expected
                    );
                    encoder.reset();
                }
            });
        }
    });
}

#[test]
fn option_and_order_changes_are_local_to_each_operation() {
    use uharc_core::{
        context::DecodeContext,
        decoders::ppm::PpmDecoder,
        options::{CompressionMode, DecoderOptions, DictionarySetting},
    };
    let input = b"Text words repeat, but options and block boundaries must remain independent.\n"
        .repeat(90);
    let mut encoder = PpmEncoder::new();
    let mut baseline = None;
    for (order, dictionary, multimedia) in [
        (24, DictionarySetting::Default, true),
        (39, DictionarySetting::Disabled, false),
        (28, DictionarySetting::Default, false),
        (24, DictionarySetting::Default, true),
    ] {
        let options = EncoderOptions {
            mode: CompressionMode::Ppm,
            dictionary,
            multimedia,
        };
        let bytes = encoder
            .encode_with_order(
                &input,
                &[0, 2048, input.len() as u32],
                CodecOrder::try_from(order).unwrap(),
                &mut EncodeContext {
                    options: &options,
                    progress: &mut NoProgress,
                },
            )
            .unwrap();
        let mut decoded = vec![0; input.len()];
        PpmDecoder::new()
            .decode(
                &bytes,
                &mut decoded,
                &[0, 2048, input.len() as u32],
                &mut DecodeContext {
                    options: &DecoderOptions::from_header(6, 1, order).unwrap(),
                    progress: &mut NoProgress,
                },
            )
            .unwrap();
        assert_eq!(decoded, input);
        if order == 24 {
            if let Some(prior) = &baseline {
                assert_eq!(prior, &bytes);
            } else {
                baseline = Some(bytes);
            }
        }
    }
}
