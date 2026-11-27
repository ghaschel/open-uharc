//! Contracts pinned from the accepted CLI, dispatch, header writer and decoder.
//! These tests select settings only; they do not execute a compression model.
use uharc_core::{
    context::{DecodeContext, EncodeContext},
    error::CodecError,
    options::{
        CodecOrder, CompressionMode, DecoderOptions, DictionarySetting, DictionarySize,
        EncoderOptions, FilterFlags, FormatVersion,
    },
    progress::{NoProgress, ProgressEvent, ProgressSink, Stage},
};

use CompressionMode::{Alz1, Alz2, Alz3, Lz78, Lzp, Ppm, Rle, Store};

const MODES: [CompressionMode; 8] = [Store, Rle, Lz78, Lzp, Ppm, Alz1, Alz2, Alz3];

fn options(mode: CompressionMode, dictionary: DictionarySetting) -> EncoderOptions {
    EncoderOptions {
        mode,
        dictionary,
        ..EncoderOptions::default()
    }
}

fn explicit(kib: u32) -> DictionarySetting {
    DictionarySetting::Limit(DictionarySize::from_kib(kib).unwrap())
}

#[test]
fn default_is_m2_with_multimedia_and_a_four_mib_cap() {
    let options = EncoderOptions::default();
    assert_eq!(options.mode, Alz2);
    assert_eq!(options.dictionary, DictionarySetting::Default);
    assert!(options.multimedia);
    assert!(options.alz_matching_enabled());
    let order = options.codec_order(u64::from(u32::MAX)).unwrap();
    assert_eq!(order.value(), 68);
    assert_eq!(order.dictionary_size().unwrap().bytes(), 4_194_304);
}

#[test]
fn all_modes_keep_their_default_and_disabled_orders() {
    // Headers encode the class in the order range, not the CLI method integer.
    for (mode, default, disabled) in [
        (Store, 0, 0),
        (Rle, 1, 1),
        (Lz78, 7, 2),
        (Lzp, 20, 8),
        (Ppm, 36, 24),
        (Alz1, 52, 40),
        (Alz2, 68, 56),
        (Alz3, 84, 72),
    ] {
        for (dictionary, expected) in [
            (DictionarySetting::Default, default),
            (DictionarySetting::Disabled, disabled),
        ] {
            let order = options(mode, dictionary)
                .codec_order(u64::from(u32::MAX))
                .unwrap();
            assert_eq!(order.value(), expected, "{mode:?}, {dictionary:?}");
            assert_eq!(order.mode(), mode);
        }
    }
}

#[test]
fn explicit_dictionary_caps_cover_every_supported_power_of_two() {
    let caps = [
        1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768,
    ];
    for (exponent, kib) in caps.into_iter().enumerate() {
        for (mode, base, max_exponent) in [
            (Store, 0, 0),
            (Rle, 1, 0),
            (Lz78, 2, 5),
            (Lzp, 8, 15),
            (Ppm, 24, 15),
            (Alz1, 40, 15),
            (Alz2, 56, 15),
            (Alz3, 72, 15),
        ] {
            let order = options(mode, explicit(kib))
                .codec_order(u64::from(u32::MAX))
                .unwrap();
            assert_eq!(
                usize::from(order.value()),
                base + exponent.min(max_exponent)
            );
        }
    }
}

#[test]
fn dictionary_grows_at_exact_input_boundaries_until_the_cap() {
    // Equality advances to the next window; replacing <= with < changes bytes.
    let cases = [
        (0, 0),
        (1, 0),
        (1023, 0),
        (1024, 1),
        (1025, 1),
        (2047, 1),
        (2048, 2),
        (32767, 5),
        (32768, 6),
        (4_194_303, 12),
        (4_194_304, 12),
        (u64::from(u32::MAX), 12),
    ];
    for (mode, base, cap) in [
        (Lz78, 2, 5),
        (Lzp, 8, 12),
        (Ppm, 24, 12),
        (Alz1, 40, 12),
        (Alz2, 56, 12),
        (Alz3, 72, 12),
    ] {
        for (size, increment) in cases {
            let order = options(mode, DictionarySetting::Default)
                .codec_order(size)
                .unwrap();
            assert_eq!(order.value(), base + increment.min(cap), "{mode:?}, {size}");
        }
        assert_eq!(
            options(mode, explicit(2))
                .codec_order(2048)
                .unwrap()
                .value(),
            base + 1
        );
    }
    assert_eq!(
        options(Alz3, explicit(32768))
            .codec_order(16_777_216)
            .unwrap()
            .value(),
        87
    );
}

#[test]
fn disabled_matching_is_not_an_explicit_one_kib_dictionary() {
    for mode in [Alz1, Alz2, Alz3] {
        let disabled = options(mode, DictionarySetting::Disabled);
        let one_kib = options(mode, explicit(1));
        assert_eq!(disabled.codec_order(8192), one_kib.codec_order(8192));
        assert!(!disabled.alz_matching_enabled());
        assert!(one_kib.alz_matching_enabled());
        assert_ne!(disabled.dictionary, one_kib.dictionary);
    }
}

#[test]
fn invalid_dictionary_sizes_and_oversized_inputs_are_rejected_without_allocation() {
    for kib in [0, 3, 1023, 32767, 32769, 65536, u32::MAX] {
        assert_eq!(
            DictionarySize::from_kib(kib),
            Err(CodecError::InvalidDictionarySize { kib })
        );
    }
    for mode in MODES {
        for size in [u64::from(u32::MAX) + 1, u64::MAX] {
            let error = CodecError::SizeLimitExceeded {
                size,
                limit: u64::from(u32::MAX),
            };
            let opts = options(mode, DictionarySetting::Default);
            assert_eq!(opts.codec_order(size), Err(error));
            assert_eq!(opts.decoder_options(size), Err(error));
        }
    }
}

#[test]
fn all_wire_orders_decode_to_the_right_mode_and_dictionary() {
    for (mode, first, last) in [
        (Store, 0, 0),
        (Rle, 1, 1),
        (Lz78, 2, 7),
        (Lzp, 8, 23),
        (Ppm, 24, 39),
        (Alz1, 40, 55),
        (Alz2, 56, 71),
        (Alz3, 72, 87),
    ] {
        for value in first..=last {
            let order = CodecOrder::try_from(value).unwrap();
            assert_eq!(order.value(), value);
            assert_eq!(order.mode(), mode);
            match mode {
                Store | Rle => assert_eq!(order.dictionary_size(), None),
                _ => assert_eq!(order.dictionary_size().unwrap().kib(), 1 << (value - first)),
            }
        }
    }
    for value in 88..=u8::MAX {
        assert_eq!(
            CodecOrder::try_from(value),
            Err(CodecError::UnsupportedOrder(value))
        );
    }
}

#[test]
fn filter_families_keep_mode_specific_multimedia_behavior() {
    for (mode, enabled, disabled) in [
        (Store, 0, 0),
        (Rle, 0, 0),
        (Lz78, 3, 1),
        (Lzp, 3, 1),
        (Ppm, 1, 1),
        (Alz1, 1, 1),
        (Alz2, 1, 1),
        (Alz3, 1, 1),
    ] {
        for (multimedia, expected) in [(true, enabled), (false, disabled)] {
            let opts = EncoderOptions {
                mode,
                multimedia,
                ..EncoderOptions::default()
            };
            let decoded = opts.decoder_options(1024).unwrap();
            assert_eq!(
                decoded.filters.bits(),
                expected,
                "{mode:?}, mm={multimedia}"
            );
            assert_eq!(decoded.order, opts.codec_order(1024).unwrap());
            assert_eq!(decoded.version, FormatVersion::Uha06);
        }
    }
}

#[test]
fn header_writer_canonicalizes_every_empty_mode_to_store_family_one() {
    // archive/writer.rs overrides the preliminary descriptor from dispatch.
    for mode in MODES {
        for dictionary in [
            DictionarySetting::Default,
            DictionarySetting::Disabled,
            explicit(32768),
        ] {
            for multimedia in [true, false] {
                let opts = EncoderOptions {
                    mode,
                    dictionary,
                    multimedia,
                };
                let decoder = opts.decoder_options(0).unwrap();
                assert_eq!(decoder.order.value(), 0);
                assert_eq!(decoder.order.mode(), Store);
                assert_eq!(decoder.filters.bits(), 1);
            }
        }
    }
}

#[test]
fn decoder_preserves_legacy_version_and_all_family_bits() {
    for (version, expected) in [(4, FormatVersion::Uha04), (6, FormatVersion::Uha06)] {
        for family in 0..=u8::MAX {
            let opts = DecoderOptions::from_header(version, family, 24).unwrap();
            assert_eq!(opts.version, expected);
            assert_eq!(opts.filters.bits(), family);
            assert_eq!(opts.filters.executable(), family & 1 != 0);
            assert_eq!(opts.filters.multimedia(), family & 2 != 0);
            assert_eq!(opts.filters.fax(), family & 0x80 != 0);
            assert_eq!(opts.order.mode(), Ppm);
        }
    }
    for version in [0, 1, 5, 7, 255] {
        assert_eq!(
            DecoderOptions::from_header(version, 0, 0),
            Err(CodecError::UnsupportedVersion(version))
        );
    }
    assert_eq!(
        DecoderOptions::from_header(6, 0, 88),
        Err(CodecError::UnsupportedOrder(88))
    );
    assert_eq!(FilterFlags::from_bits(0x83).bits(), 0x83);
}

#[test]
fn contexts_borrow_independent_options_and_progress_sinks() {
    struct Events(Vec<ProgressEvent>);
    impl ProgressSink for Events {
        fn update(&mut self, event: ProgressEvent) {
            self.0.push(event);
        }
    }
    let encoder_options = options(Alz3, DictionarySetting::Disabled);
    let decoder_options = DecoderOptions::from_header(4, 0x83, 24).unwrap();
    let mut encoded = Events(Vec::new());
    let mut decoded = Events(Vec::new());
    let encode_event = ProgressEvent {
        stage: Stage::Compressing(Alz3),
        completed: 7,
        total: None,
        packed: 3,
    };
    let decode_event = ProgressEvent {
        stage: Stage::Decompressing,
        completed: 0,
        total: Some(0),
        packed: 0,
    };
    {
        let encode = EncodeContext {
            options: &encoder_options,
            progress: &mut encoded,
        };
        let decode = DecodeContext {
            options: &decoder_options,
            progress: &mut decoded,
        };
        assert!(!encode.options.alz_matching_enabled());
        assert_eq!(decode.options.version, FormatVersion::Uha04);
        encode.progress.update(encode_event);
        decode.progress.update(decode_event);
    }
    assert_eq!(encoded.0, [encode_event]);
    assert_eq!(decoded.0, [decode_event]);
    NoProgress.update(encode_event);
}

#[test]
fn early_versions_keep_their_own_order_ranges_names_and_windows() {
    for (version, limit) in [(2, 43), (3, 80), (4, 87), (6, 87)] {
        for order in 0..=limit {
            assert!(DecoderOptions::from_header(version, 0, order).is_ok());
        }
        assert_eq!(
            DecoderOptions::from_header(version, 0, limit + 1),
            Err(CodecError::UnsupportedOrder(limit + 1))
        );
    }
    for (version, order, name, kib) in [
        (2, 0, "STORE", None),
        (2, 1, "RLE", None),
        (2, 7, "LZ78", Some(32)),
        (2, 8, "PPM/LZ", Some(1)),
        (2, 19, "PPM/LZ", Some(2048)),
        (2, 20, "PPM/LZ", Some(1)),
        (2, 43, "PPM/LZ", Some(2048)),
        (3, 21, "LZP", Some(8192)),
        (3, 22, "PPM", Some(1)),
        (3, 35, "PPM", Some(8192)),
        (3, 36, "ALZ", Some(1)),
        (3, 77, "ALZ", Some(8192)),
        (3, 78, "ALZ", Some(1)),
        (3, 79, "ALZ", Some(1)),
        (3, 80, "STORE", None),
        (4, 22, "LZP", Some(16384)),
        (6, 36, "PPM", Some(4096)),
    ] {
        let options = DecoderOptions::from_header(version, 0xff, order).unwrap();
        assert_eq!(options.codec_name(), name);
        assert_eq!(options.dictionary_size().map(DictionarySize::kib), kib);
        assert_eq!(options.filters.bits(), 0xff);
    }
}
