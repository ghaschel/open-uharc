use crate::error::CodecError;
/// Restore the legacy 1728-by-2376 monochrome fax layout.
pub fn restore_fax(bytes: &mut [u8]) -> Result<(), CodecError> {
    if bytes.len() != 513216 {
        return Ok(());
    }
    let mut output = super::zeroed(bytes.len())?;
    for (group, source) in bytes.as_chunks::<1728>().0.iter().enumerate() {
        let mut column = 0;
        let (chunks, tail) = source.as_chunks::<128>();
        for chunk in chunks {
            let mut words = std::array::from_fn::<_, 16, _>(|i| {
                u64::from_be_bytes(chunk[i * 8..i * 8 + 8].try_into().unwrap())
            });
            for word in &mut words {
                *word = transpose_word(*word);
            }
            for row in 0..8 {
                let offset = (group * 8 + row) * 216 + column;
                for (out, word) in output[offset..offset + 16].iter_mut().zip(words) {
                    *out = (word >> (56 - row * 8)) as u8;
                }
            }
            column += 16;
        }
        for tile in tail.as_chunks::<8>().0 {
            let rows = transpose_word(u64::from_be_bytes(*tile)).to_be_bytes();
            for (row, byte) in rows.into_iter().enumerate() {
                output[(group * 8 + row) * 216 + column] = byte;
            }
            column += 1;
        }
    }
    bytes.copy_from_slice(&output);
    Ok(())
}

#[inline]
fn transpose_word(mut word: u64) -> u64 {
    // Exchange off-diagonal fields in an MSB-first 8x8 bit matrix.
    let swap = (word ^ (word >> 7)) & 0x00aa_00aa_00aa_00aa;
    word ^= swap ^ (swap << 7);
    let swap = (word ^ (word >> 14)) & 0x0000_cccc_0000_cccc;
    word ^= swap ^ (swap << 14);
    let swap = (word ^ (word >> 28)) & 0x0000_0000_f0f0_f0f0;
    word ^ swap ^ (swap << 28)
}

#[cfg(test)]
mod tests {
    use super::restore_fax;

    const WIDTH: usize = 1728;
    const HEIGHT: usize = 2376;
    const STRIDE: usize = WIDTH / 8;
    const SIZE: usize = WIDTH * HEIGHT / 8;

    // Scatter each source bit by its image coordinates. This does not share the
    // row gather or packed-transpose implementation used by the filter.
    fn coordinates(input: &[u8]) -> Vec<u8> {
        if input.len() != SIZE {
            return input.to_vec();
        }
        let mut output = vec![0; SIZE];
        for (position, &byte) in input.iter().enumerate() {
            let x = position % WIDTH;
            let first_y = (position / WIDTH) * 8;
            for bit in 0..8 {
                if byte & (1 << bit) != 0 {
                    let y = first_y + 7 - bit;
                    output[y * STRIDE + x / 8] |= 0x80 >> (x % 8);
                }
            }
        }
        output
    }

    #[test]
    fn every_tile_bit_and_image_row_boundary_preserves_coordinates() {
        // Across these 64 images, every bit of every 8x8 tile is exercised.
        for row_bit in 0..8 {
            for column_bit in 0..8 {
                let mut input = vec![0; SIZE];
                let mut expected = vec![0; SIZE];
                for group in 0..HEIGHT / 8 {
                    for column in 0..STRIDE {
                        input[group * WIDTH + column * 8 + column_bit] = 0x80 >> row_bit;
                        expected[(group * 8 + row_bit) * STRIDE + column] = 0x80 >> column_bit;
                    }
                }
                restore_fax(&mut input).unwrap();
                assert_eq!(input, expected, "tile row {row_bit}, column {column_bit}");
            }
        }
        // Distinguish spatial edges as well as bit positions within a tile.
        for y in [0, 1, 7, 8, 15, 16, HEIGHT - 2, HEIGHT - 1] {
            let mut input = vec![0; SIZE];
            let mut expected = vec![0; SIZE];
            for x in [
                0,
                1,
                7,
                8,
                15,
                16,
                127,
                128,
                WIDTH - 9,
                WIDTH - 8,
                WIDTH - 1,
            ] {
                input[(y / 8) * WIDTH + x] |= 0x80 >> (y % 8);
                expected[y * STRIDE + x / 8] |= 0x80 >> (x % 8);
            }
            restore_fax(&mut input).unwrap();
            assert_eq!(input, expected, "image row {y}");
        }
    }

    #[test]
    fn complete_fax_patterns_size_guards_and_slice_edges_match_independent_model() {
        let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../tests/fixtures/rust-native");
        let frozen = std::fs::read(root.join("filter-6.input")).unwrap();
        let frozen_expected = std::fs::read(root.join("filter-6.expected")).unwrap();
        assert_eq!(coordinates(&frozen), frozen_expected);
        let mut seed = 0xd614_793b_u32;
        let noise: Vec<u8> = (0..SIZE)
            .map(|_| {
                seed ^= seed << 13;
                seed ^= seed >> 17;
                seed ^= seed << 5;
                seed as u8
            })
            .collect();
        let ramp: Vec<u8> = (0..SIZE)
            .map(|i| ((i / WIDTH).wrapping_mul(37) ^ (i % WIDTH).wrapping_mul(13)) as u8)
            .collect();
        for (case, input) in [frozen, noise, ramp, vec![0; SIZE], vec![255; SIZE]]
            .into_iter()
            .enumerate()
        {
            let expected = coordinates(&input);
            let mut guarded = vec![0xa7; SIZE + 19];
            guarded[7..7 + SIZE].copy_from_slice(&input);
            restore_fax(&mut guarded[7..7 + SIZE]).unwrap();
            assert_eq!(&guarded[7..7 + SIZE], expected, "complete case {case}");
            assert_eq!(&guarded[..7], [0xa7; 7]);
            assert_eq!(&guarded[7 + SIZE..], [0xa7; 12]);
        }
        for len in [0, 1, 7, 8, WIDTH, SIZE - 1, SIZE + 1, SIZE * 2] {
            let mut input: Vec<u8> = (0..len).map(|i| i.wrapping_mul(29) as u8).collect();
            let expected = input.clone();
            restore_fax(&mut input).unwrap();
            assert_eq!(input, expected, "size guard {len}");
        }
    }
}
