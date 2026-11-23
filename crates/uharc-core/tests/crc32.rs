use uharc_core::shared::crc32;

#[test]
fn crc_known_vectors_and_raw_state() {
    assert_eq!(crc32::ieee(b"123456789"), 0xcbf4_3926);
    assert_eq!(crc32::uharc(b"123456789"), 0x72b5_ef57);
    assert_eq!(crc32::update(u32::MAX, b"123456789"), 0x340b_c6d9);
    assert_eq!(crc32::update(0x1234_5678, b""), 0x1234_5678);
    assert_eq!(crc32::ieee(b""), 0);
    assert_eq!(crc32::uharc(b""), 0xb941_d671);
}

#[test]
fn crc_streaming_across_slice_boundaries() {
    let input: Vec<u8> = (0..=255).cycle().take(4097).collect();
    // Python zlib.crc32 over this deterministic input, independent of Rust.
    assert_eq!(crc32::ieee(&input), 0xd116_9ca1);
    for chunk_size in [1, 3, 15, 16, 17, 31, 64, 4096] {
        let state = input.chunks(chunk_size).fold(u32::MAX, crc32::update);
        assert_eq!(state ^ u32::MAX, 0xd116_9ca1, "chunk {chunk_size}");
    }
}
