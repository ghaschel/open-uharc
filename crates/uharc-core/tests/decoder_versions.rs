use uharc_core::{
    context::DecodeContext,
    decoders::{
        alz::AlzDecoder, legacy04::LegacyDecoder, lz78::Lz78Decoder, lzp::LzpDecoder,
        ppm::PpmDecoder,
    },
    error::CodecError,
    options::{DecoderOptions, FormatVersion},
    progress::NoProgress,
};

#[test]
fn rejected_decoder_versions_report_the_supplied_wire_number() {
    for version in [2, 3, 4, 6] {
        let options = DecoderOptions::from_header(version, 0, 0).unwrap();
        let mut context = DecodeContext {
            options: &options,
            progress: &mut NoProgress,
        };
        let expected = Err(CodecError::UnsupportedVersion(version));
        if version != 6 {
            assert_eq!(
                AlzDecoder::new().decode(&[], &mut [], &[], &mut context),
                expected,
                "ALZ version {version}"
            );
            assert_eq!(
                PpmDecoder::new().decode(&[], &mut [], &[], &mut context),
                expected,
                "PPM version {version}"
            );
            assert_eq!(
                LzpDecoder::new().decode(&[], &mut [], &[], &mut context),
                expected,
                "LZP version {version}"
            );
            assert_eq!(
                Lz78Decoder::new().decode(&[], &mut [], &mut context),
                expected,
                "LZ78 version {version}"
            );
        }
        if version != 4 {
            assert_eq!(
                LegacyDecoder::new().decode(&[], &mut [], &[], &mut context),
                expected,
                "legacy04 version {version}"
            );
        }
    }
    for version in [2, 3, 4, 6] {
        assert_eq!(FormatVersion::try_from(version).unwrap() as u8, version);
    }
}
