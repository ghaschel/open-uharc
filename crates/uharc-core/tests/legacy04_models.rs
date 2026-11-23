use uharc_core::{
    context::DecodeContext, decoders::legacy04::LegacyDecoder, options::DecoderOptions,
    progress::NoProgress,
};

fn verify(decoder: &mut LegacyDecoder, line: &str) {
    let f: Vec<_> = line.split('\t').collect();
    let name = f[0];
    let order = f[1].parse().unwrap();
    let flags = f[2].parse().unwrap();
    let ends: Vec<u32> = f[3].split(',').map(|s| s.parse().unwrap()).collect();
    let fixture = |kind: &str| {
        std::fs::read(format!(
            "{}/../../tests/fixtures/rust-native/legacy04/{name}.{kind}",
            env!("CARGO_MANIFEST_DIR")
        ))
        .unwrap()
    };
    let packed = fixture("packed");
    let plain = fixture("plain");
    let mut output = vec![0; plain.len()];
    decoder
        .decode(
            &packed,
            &mut output,
            &ends,
            &mut DecodeContext {
                options: &DecoderOptions::from_header(4, flags, order).unwrap(),
                progress: &mut NoProgress,
            },
        )
        .unwrap_or_else(|e| panic!("{name}: {e:?}"));
    assert!(
        output == plain,
        "{name}: first difference {:?}",
        output.iter().zip(&plain).position(|(a, b)| a != b)
    );
}

#[test]
fn independent_alz_payloads_across_levels_multimedia_and_boundaries() {
    let mut decoder = LegacyDecoder::new();
    for line in include_str!("../../../tests/fixtures/rust-native/legacy04/models.tsv").lines() {
        if line.split('\t').nth(1).unwrap().parse::<u8>().unwrap() >= 40 {
            verify(&mut decoder, line);
        }
    }
}

#[test]
fn independent_ppm_payloads_across_dictionaries_text_and_multimedia() {
    let mut decoder = LegacyDecoder::new();
    for line in include_str!("../../../tests/fixtures/rust-native/legacy04/models.tsv").lines() {
        if line.split('\t').nth(1).unwrap().parse::<u8>().unwrap() < 40 {
            verify(&mut decoder, line);
        }
    }
}

#[test]
fn ppm_malformed_truncated_reset_and_reuse() {
    let mut decoder = LegacyDecoder::new();
    let mut seed = 0x74391bu32;
    for order in [24, 28, 32] {
        for length in 0..64 {
            let bytes: Vec<_> = (0..length)
                .map(|_| {
                    seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                    (seed >> 24) as u8
                })
                .collect();
            let mut output = [0xa5; 259];
            let _ = decoder.decode(
                &bytes,
                &mut output[1..258],
                &[],
                &mut DecodeContext {
                    options: &DecoderOptions::from_header(4, 1, order).unwrap(),
                    progress: &mut NoProgress,
                },
            );
            assert_eq!((output[0], output[258]), (0xa5, 0xa5));
        }
    }
    let input =
        include_bytes!("../../../tests/fixtures/rust-native/legacy04/single_text_mx.packed");
    for length in [0, 1, 2, 3, 4, 8, 32, input.len() / 2] {
        let mut output = vec![0xa5; 246461];
        assert!(
            decoder
                .decode(
                    &input[..length],
                    &mut output,
                    &[],
                    &mut DecodeContext {
                        options: &DecoderOptions::from_header(4, 1, 32).unwrap(),
                        progress: &mut NoProgress
                    }
                )
                .is_err()
        );
        assert!(output.iter().all(|&byte| byte == 0xa5));
    }
    let line = include_str!("../../../tests/fixtures/rust-native/legacy04/models.tsv")
        .lines()
        .find(|line| line.starts_with("single_text_mx\t"))
        .unwrap();
    verify(&mut decoder, line);
    decoder.reset();
    verify(&mut decoder, line);
}

#[test]
fn independent_concurrent_ppm_instances_with_different_options() {
    std::thread::scope(|scope| {
        for name in ["ppm_md1", "single_image_mx", "single_text_mx"] {
            scope.spawn(move || {
                let line = include_str!("../../../tests/fixtures/rust-native/legacy04/models.tsv")
                    .lines()
                    .find(|line| line.starts_with(&format!("{name}\t")))
                    .unwrap();
                let mut decoder = LegacyDecoder::new();
                for _ in 0..2 {
                    verify(&mut decoder, line);
                }
            });
        }
    });
}

#[test]
fn alz_truncated_and_malformed_inputs_preserve_output_and_reuse() {
    let mut decoder = LegacyDecoder::new();
    let input = std::fs::read(format!(
        "{}/../../tests/fixtures/rust-native/legacy04/single_text_m1.packed",
        env!("CARGO_MANIFEST_DIR")
    ))
    .unwrap();
    let mut seed = 0x539df2u32;
    for order in [40, 56, 72] {
        for size in 0..64 {
            let mut output = [0xa5; 259];
            let bytes: Vec<_> = (0..size)
                .map(|_| {
                    seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                    (seed >> 24) as u8
                })
                .collect();
            let _ = decoder.decode(
                &bytes,
                &mut output[1..258],
                &[],
                &mut DecodeContext {
                    options: &DecoderOptions::from_header(4, 1, order).unwrap(),
                    progress: &mut NoProgress,
                },
            );
            assert_eq!((output[0], output[258]), (0xa5, 0xa5));
        }
    }
    for size in [0, 1, 2, 3, 4, 8, 32, input.len() / 2] {
        let mut output = vec![0xa5; 246463];
        assert!(
            decoder
                .decode(
                    &input[..size],
                    &mut output[1..246462],
                    &[],
                    &mut DecodeContext {
                        options: &DecoderOptions::from_header(4, 1, 48).unwrap(),
                        progress: &mut NoProgress,
                    }
                )
                .is_err()
        );
        assert_eq!((output[0], output[246462]), (0xa5, 0xa5));
    }
    let line = include_str!("../../../tests/fixtures/rust-native/legacy04/models.tsv")
        .lines()
        .find(|l| l.starts_with("single_text_m1\t"))
        .unwrap();
    verify(&mut decoder, line);
    decoder.reset();
    verify(&mut decoder, line);
}

#[test]
fn concurrent_alz_levels_and_multimedia_models_are_independent() {
    std::thread::scope(|scope| {
        for name in ["alz_mm_all", "md1_m1", "single_image_m2"] {
            scope.spawn(move || {
                let line = include_str!("../../../tests/fixtures/rust-native/legacy04/models.tsv")
                    .lines()
                    .find(|l| l.starts_with(&format!("{name}\t")))
                    .unwrap();
                let mut decoder = LegacyDecoder::new();
                for _ in 0..2 {
                    verify(&mut decoder, line);
                }
            });
        }
    });
}
