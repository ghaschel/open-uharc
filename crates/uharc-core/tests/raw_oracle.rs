//! Independent frozen C outputs replace the linked CRC/RLE oracle, case for case.
use uharc_core::{decoders::rle as decoder, encoders::rle as encoder, shared::crc32};
struct Witness<'a>(&'a [u8]);
impl Witness<'_> {
    fn bytes(&mut self, n: usize) -> &[u8] {
        let (value, rest) = self.0.split_at(n);
        self.0 = rest;
        value
    }
    fn word(&mut self) -> u32 {
        u32::from_le_bytes(self.bytes(4).try_into().unwrap())
    }
}
#[test]
fn every_old_oracle_case_retains_encoded_crc_and_failure_prefix_checks() {
    let mut cases: Vec<Vec<u8>> = [
        0, 1, 2, 3, 4, 15, 16, 17, 254, 255, 256, 65534, 65535, 65536, 65537, 131070, 131071,
    ]
    .into_iter()
    .flat_map(|n| [0, 7, 0xed, 0xee].map(|b| vec![b; n]))
    .collect();
    cases.push((0..=255).cycle().take(8193).collect());
    cases.push([0xed, 0xad, 0x6d, 0x2d].repeat(100));
    let mut state = 0x1234_5678u32;
    for size in 0..512 {
        cases.push(
            (0..size)
                .map(|_| {
                    state ^= state << 13;
                    state ^= state >> 17;
                    state ^= state << 5;
                    state as u8
                })
                .collect(),
        );
    }
    let mut witness = Witness(include_bytes!(
        "../../../tests/fixtures/rust-native/raw-codecs/oracle.bin"
    ));
    assert_eq!(witness.bytes(8), b"UHRAW001");
    assert_eq!(witness.word() as usize, cases.len());
    for (index, input) in cases.iter().enumerate() {
        assert_eq!(witness.word() as usize, input.len());
        for initial in [0, u32::MAX, 0x1234_5678] {
            assert_eq!(
                crc32::update(initial, input),
                witness.word(),
                "CRC case {index}"
            );
        }
        let length = witness.word() as usize;
        let packed = witness.bytes(length);
        assert_eq!(
            encoder::encode(input).unwrap(),
            packed,
            "encode case {index}"
        );
        let mut output = vec![0; input.len()];
        decoder::decode(packed, &mut output).unwrap();
        assert_eq!(output, *input, "decode case {index}");
        if input.len() < 512 {
            for length in [0, 1, 2, 3, 16, 257] {
                let status = witness.word() as i32;
                let expected = witness.bytes(length);
                let mut output = vec![0xa5; length];
                let actual = decoder::decode(input, &mut output);
                assert_eq!(
                    actual.is_ok(),
                    status == 0,
                    "status case {index} length {length}"
                );
                assert_eq!(output, expected, "prefix case {index} length {length}");
            }
        }
    }
    assert!(witness.0.is_empty());
}
