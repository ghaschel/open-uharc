use uharc_core::{
    context::DecodeContext, decoders::legacy04::LegacyDecoder, error::CodecError,
    options::DecoderOptions, progress::NoProgress,
};
fn fixture(name: &str, kind: &str) -> Vec<u8> {
    std::fs::read(format!(
        "{}/../../tests/fixtures/rust-native/legacy04/{name}.{kind}",
        env!("CARGO_MANIFEST_DIR")
    ))
    .unwrap()
}
fn decode(
    decoder: &mut LegacyDecoder,
    input: &[u8],
    output: &mut [u8],
    order: u8,
    ends: &[u32],
) -> Result<(), CodecError> {
    decoder.decode(
        input,
        output,
        ends,
        &mut DecodeContext {
            options: &DecoderOptions::from_header(4, 3, order).unwrap(),
            progress: &mut NoProgress,
        },
    )
}
#[test]
fn independent_original_04_payloads_and_successive_different_modes() {
    let mut decoder = LegacyDecoder::new();
    for line in include_str!("../../../tests/fixtures/rust-native/legacy04/basic.tsv").lines() {
        let f: Vec<_> = line.split('\t').collect();
        let name = f[0];
        let order = f[1].parse().unwrap();
        let ends: Vec<u32> = f[3].split(',').map(|s| s.parse().unwrap()).collect();
        let packed = fixture(name, "packed");
        let plain = fixture(name, "plain");
        let mut output = vec![0; plain.len()];
        decode(&mut decoder, &packed, &mut output, order, &ends)
            .unwrap_or_else(|e| panic!("{name}: {e:?}"));
        assert!(
            output == plain,
            "{name}: first difference {:?}",
            output.iter().zip(&plain).position(|(a, b)| a != b)
        );
    }
}
#[test]
fn errors_truncation_and_reset_leave_instances_reusable() {
    let mut decoder = LegacyDecoder::new();
    let bytes = fixture("single_random_mz", "packed");
    let plain = fixture("single_random_mz", "plain");
    for length in [0, 1, 2, 3, 4, 5, 8, 32, bytes.len() / 2] {
        let mut output = vec![0xa5; plain.len() + 2];
        assert!(
            decode(
                &mut decoder,
                &bytes[..length],
                &mut output[1..plain.len() + 1],
                14,
                &[]
            )
            .is_err()
        );
        assert_eq!((output[0], *output.last().unwrap()), (0xa5, 0xa5));
    }
    assert!(decode(&mut decoder, &bytes, &mut [0; 5], 14, &[5, 4]).is_err());
    assert_eq!(
        decoder.decode(
            &bytes,
            &mut [0; 5],
            &[],
            &mut DecodeContext {
                options: &DecoderOptions::from_header(6, 3, 14).unwrap(),
                progress: &mut NoProgress
            }
        ),
        Err(CodecError::UnsupportedVersion(6))
    );
    for _ in 0..2 {
        let mut output = vec![0; plain.len()];
        decode(&mut decoder, &bytes, &mut output, 14, &[]).unwrap();
        assert_eq!(output, plain);
        decoder.reset();
    }
    let mut seed = 0x539df2u32;
    for order in [1, 2, 7, 8, 23] {
        for size in 0..64 {
            let bytes: Vec<_> = (0..size)
                .map(|_| {
                    seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                    (seed >> 24) as u8
                })
                .collect();
            let _ = decode(&mut decoder, &bytes, &mut [0; 257], order, &[]);
        }
    }
}
#[test]
fn concurrent_dictionaries_and_file_boundaries_are_independent() {
    std::thread::scope(|scope| {
        for (name, order) in [
            ("lz78_md1", 2),
            ("lzp_small_md1", 8),
            ("single_sound_mz", 16),
        ] {
            scope.spawn(move || {
                let packed = fixture(name, "packed");
                let plain = fixture(name, "plain");
                let line = include_str!("../../../tests/fixtures/rust-native/legacy04/basic.tsv")
                    .lines()
                    .find(|l| l.starts_with(&format!("{name}\t")))
                    .unwrap();
                let ends: Vec<u32> = line
                    .split('\t')
                    .nth(3)
                    .unwrap()
                    .split(',')
                    .map(|s| s.parse().unwrap())
                    .collect();
                let mut decoder = LegacyDecoder::new();
                for _ in 0..2 {
                    let mut output = vec![0; plain.len()];
                    decode(&mut decoder, &packed, &mut output, order, &ends).unwrap();
                    assert_eq!(output, plain);
                }
            });
        }
    });
}
