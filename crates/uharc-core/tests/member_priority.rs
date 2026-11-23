use uharc_core::shared::ppm::frontier::member_priority;
#[test]
fn independent_c_frontier_priorities() {
    let text = b"the quick brown fox reads these sentences and writes them again.\n";
    let mut count = 0;
    for line in include_str!("../../../tests/fixtures/rust-native/cli/frontier.tsv")
        .lines()
        .filter(|line| !line.starts_with('#'))
    {
        let values: Vec<u32> = line
            .split_whitespace()
            .map(|v| v.parse().unwrap())
            .collect();
        let (kind, seed, length, expected) = (values[0], values[1], values[2], values[3]);
        let mut rng = seed;
        let mut input = Vec::new();
        for i in 0..length as usize {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            input.push(match kind {
                0 => rng as u8,
                1 => text[rng as usize % text.len()],
                2 => {
                    if rng & 127 == 0 {
                        rng as u8
                    } else {
                        text[i % text.len()]
                    }
                }
                _ => (b'a' as u32 + rng % 26) as u8,
            });
        }
        assert_eq!(
            member_priority(&input).unwrap(),
            expected,
            "{kind}/{seed}/{length}"
        );
        count += 1;
    }
    assert_eq!(count, 720);
}
