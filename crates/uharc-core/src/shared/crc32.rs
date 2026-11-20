//! CRC state and finalization for IEEE CRC32 and UHARC members.

const TABLE: [[u32; 256]; 16] = make_table();

const fn make_table() -> [[u32; 256]; 16] {
    let mut table = [[0; 256]; 16];
    let mut byte = 0;
    while byte < 256 {
        let mut crc = byte as u32;
        let mut bit = 0;
        while bit < 8 {
            crc = (crc >> 1) ^ if crc & 1 != 0 { 0xedb8_8320 } else { 0 };
            bit += 1;
        }
        table[0][byte] = crc;
        byte += 1;
    }
    let mut slice = 1;
    while slice < 16 {
        byte = 0;
        while byte < 256 {
            let previous = table[slice - 1][byte];
            table[slice][byte] = (previous >> 8) ^ table[0][(previous & 255) as usize];
            byte += 1;
        }
        slice += 1;
    }
    table
}

/// Update an unfinalized state. Callers select the initial state and final XOR.
pub fn update(mut state: u32, input: &[u8]) -> u32 {
    let mut chunks = input.chunks_exact(16);
    for bytes in &mut chunks {
        let first = u32::from_le_bytes([bytes[0], bytes[1], bytes[2], bytes[3]]) ^ state;
        let mut next = 0;
        for (index, byte) in first.to_le_bytes().into_iter().enumerate() {
            next ^= TABLE[15 - index][usize::from(byte)];
        }
        for index in 4..16 {
            next ^= TABLE[15 - index][usize::from(bytes[index])];
        }
        state = next;
    }
    for &byte in chunks.remainder() {
        state = (state >> 8) ^ TABLE[0][((state ^ u32::from(byte)) & 255) as usize];
    }
    state
}

/// Standard reflected IEEE CRC32.
pub fn ieee(input: &[u8]) -> u32 {
    update(u32::MAX, input) ^ u32::MAX
}

/// UHARC 0.6b member checksum, with the format's nonstandard final XOR.
pub fn uharc(input: &[u8]) -> u32 {
    update(u32::MAX, input) ^ 0x46be_298e
}
