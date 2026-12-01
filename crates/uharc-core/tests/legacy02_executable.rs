use uharc_core::decoders::legacy02::inverse_executable;

#[test]
fn relocation_signed_limits_and_final_tail_keep_exact_bytes() {
    // At offset eight in a 64-byte member: positive targets become relative,
    // a self target becomes -8, and valid negative targets wrap from the end.
    for (value, expected) in [
        (0_i32, 0_i32),
        (1, -7),
        (8, -8),
        (63, 55),
        (64, 64),
        (-1, 63),
        (-8, 56),
        (-9, -9),
        (i32::MIN, i32::MIN),
        (i32::MAX, i32::MAX),
    ] {
        for signature in [b"MZ", b"ZM"] {
            for marker in [0xe8, 0xe9] {
                let mut input = vec![0x90; 64];
                input[..2].copy_from_slice(signature);
                input[8] = marker;
                input[9..13].copy_from_slice(&value.to_le_bytes());
                // This candidate is in the final fifteen bytes and is ignored.
                input[49] = marker;
                input[50..54].copy_from_slice(&1_i32.to_le_bytes());
                let mut wanted = input.clone();
                wanted[9..13].copy_from_slice(&expected.to_le_bytes());
                inverse_executable(&mut input);
                assert_eq!(input, wanted, "value={value}, marker={marker}");
            }
        }
    }
}

#[test]
fn candidate_scanning_matches_preoptimization_transform_fixtures() {
    // Frozen from 7db591d before changing candidate discovery. Includes adjacent
    // markers, operand markers, dense/random input, all lanes, both signatures,
    // invalid signatures, tiny buffers, relocation skips and final tails.
    let mut records =
        &include_bytes!("../../../tests/fixtures/rust-native/legacy02/executable/cases.bin")[..];
    let mut case = 0;
    while !records.is_empty() {
        let length = u32::from_le_bytes(records[..4].try_into().unwrap()) as usize;
        let mut actual = records[4..4 + length].to_vec();
        let expected = &records[4 + length..4 + 2 * length];
        inverse_executable(&mut actual);
        assert_eq!(actual, expected, "case {case}, length {length}");
        records = &records[4 + 2 * length..];
        case += 1;
    }
    assert!(case > 10000);
}
