use uharc_core::{
    context::{DecodeContext, EncodeContext},
    decoders::lz78::Lz78Decoder,
    encoders::lz78::Lz78Encoder,
    options::{CompressionMode, DecoderOptions, DictionarySetting, DictionarySize, EncoderOptions},
    progress::NoProgress,
};
fn options(order: u8) -> EncoderOptions {
    EncoderOptions {
        mode: CompressionMode::Lz78,
        dictionary: DictionarySetting::Limit(
            DictionarySize::from_kib(1u32 << (order - 2)).unwrap(),
        ),
        multimedia: false,
    }
}
fn encode(encoder: &mut Lz78Encoder, input: &[u8], options: &EncoderOptions) -> Vec<u8> {
    encoder
        .encode(
            input,
            &mut EncodeContext {
                options,
                progress: &mut NoProgress,
            },
        )
        .unwrap()
}
fn decode(
    decoder: &mut Lz78Decoder,
    input: &[u8],
    order: u8,
    len: usize,
) -> Result<Vec<u8>, uharc_core::error::CodecError> {
    let mut out = vec![0; len];
    decoder.decode(
        input,
        &mut out,
        &mut DecodeContext {
            options: &DecoderOptions::from_header(6, 1, order).unwrap(),
            progress: &mut NoProgress,
        },
    )?;
    Ok(out)
}
#[test]
fn original_special_code_and_extended_run_vectors() {
    let mut d = Lz78Decoder::new();
    assert_eq!(decode(&mut d, &[0x41, 0xfd, 0x80], 2, 3).unwrap(), b"AAA");
    let packed = [0xfe, 0x80, 0, 0, 0, 0x19, 0x19, 0x10];
    assert_eq!(
        decode(&mut d, &packed, 2, 70145).unwrap(),
        vec![0x91; 70145]
    );
    for end in 0..packed.len() {
        assert!(decode(&mut d, &packed[..end], 2, 70145).is_err());
    }
    assert!(decode(&mut d, &packed, 2, 256).is_err());
}
#[test]
fn all_dictionary_caps_patterns_and_boundaries_round_trip() {
    let mut e = Lz78Encoder::new();
    let mut d = Lz78Decoder::new();
    for order in 2..=7 {
        let opts = options(order);
        for pattern in 0..3 {
            for size in [
                0, 1, 2, 3, 255, 256, 257, 511, 512, 513, 1023, 1024, 2047, 8191, 32768, 65536,
            ] {
                let mut seed = 0x12345678u32;
                let input: Vec<u8> = (0..size)
                    .map(|i| {
                        seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                        match pattern {
                            0 => (seed >> 24) as u8,
                            1 => (seed >> 24) as u8 % 8,
                            _ => (i % 3) as u8,
                        }
                    })
                    .collect();
                let packed = encode(&mut e, &input, &opts);
                let actual = opts.codec_order(size as u64).unwrap().value();
                if size != 0 {
                    assert_eq!(
                        decode(&mut d, &packed, actual, size).unwrap(),
                        input,
                        "order {order} pattern {pattern} size {size}"
                    );
                } else {
                    assert!(packed.is_empty());
                }
            }
        }
    }
}
#[test]
fn independent_encoders_and_reuse_do_not_leak_dictionary_state() {
    let a = vec![0x91; 70145];
    let b: Vec<_> = (0..90000).map(|i| (i % 43) as u8).collect();
    let mut first = Lz78Encoder::new();
    let mut second = Lz78Encoder::new();
    let one = encode(&mut first, &a, &options(2));
    let two = encode(&mut second, &b, &options(7));
    encode(&mut first, &b, &options(7));
    first.reset();
    assert_eq!(one, encode(&mut first, &a, &options(2)));
    assert_eq!(two, encode(&mut second, &b, &options(7)));
    let threads: Vec<_> = (2..=7)
        .map(|order| {
            let input = b.clone();
            std::thread::spawn(move || {
                let mut e = Lz78Encoder::new();
                let bytes = encode(&mut e, &input, &options(order));
                assert_eq!(
                    decode(&mut Lz78Decoder::new(), &bytes, order, input.len()).unwrap(),
                    input
                );
            })
        })
        .collect();
    for t in threads {
        t.join().unwrap();
    }
}
#[test]
fn malformed_streams_never_touch_output_guards() {
    let mut seed = 1u32;
    let mut d = Lz78Decoder::new();
    for _ in 0..2000 {
        seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
        let n = (seed % 64) as usize;
        let bytes: Vec<_> = (0..n)
            .map(|_| {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                (seed >> 24) as u8
            })
            .collect();
        let mut output = [0xa5; 258];
        let _ = d.decode(
            &bytes,
            &mut output[1..257],
            &mut DecodeContext {
                options: &DecoderOptions::from_header(6, 1, 2).unwrap(),
                progress: &mut NoProgress,
            },
        );
        assert_eq!(output[0], 0xa5);
        assert_eq!(output[257], 0xa5);
    }
}

#[test]
fn decoder_requires_the_correct_format_and_order() {
    for (version, order) in [(4, 2), (6, 1), (6, 8)] {
        let options = DecoderOptions::from_header(version, 1, order).unwrap();
        let result = Lz78Decoder::new().decode(
            &[0x41, 0xfd, 0x80],
            &mut [0; 3],
            &mut DecodeContext {
                options: &options,
                progress: &mut NoProgress,
            },
        );
        assert!(result.is_err());
    }
}
