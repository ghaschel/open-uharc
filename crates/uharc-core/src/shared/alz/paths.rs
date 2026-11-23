//! Immutable first-DFS wire paths from the frozen distance/length transitions.
#[derive(Clone, Copy)]
pub(super) struct Path {
    pub bits: u16,
    pub len: u8,
}
pub(super) const SHORT_PATH: [Option<Path>; 16] = [
    None,
    Some(Path { bits: 0, len: 1 }),
    Some(Path { bits: 1, len: 2 }),
    Some(Path { bits: 3, len: 4 }),
    Some(Path { bits: 11, len: 4 }),
    Some(Path { bits: 7, len: 6 }),
    Some(Path { bits: 39, len: 6 }),
    Some(Path { bits: 23, len: 6 }),
    Some(Path { bits: 55, len: 6 }),
    Some(Path { bits: 15, len: 6 }),
    Some(Path { bits: 47, len: 6 }),
    Some(Path { bits: 31, len: 5 }),
    None,
    None,
    None,
    None,
];
pub(super) const FULL_PATH: [Option<Path>; 64] = [
    None,
    Some(Path { bits: 0, len: 5 }),
    Some(Path { bits: 16, len: 5 }),
    Some(Path { bits: 8, len: 5 }),
    Some(Path { bits: 24, len: 5 }),
    Some(Path { bits: 4, len: 5 }),
    Some(Path { bits: 20, len: 5 }),
    Some(Path { bits: 12, len: 5 }),
    Some(Path { bits: 28, len: 5 }),
    Some(Path { bits: 2, len: 5 }),
    Some(Path { bits: 18, len: 5 }),
    Some(Path { bits: 10, len: 5 }),
    Some(Path { bits: 26, len: 5 }),
    Some(Path { bits: 6, len: 5 }),
    Some(Path { bits: 22, len: 5 }),
    Some(Path { bits: 14, len: 5 }),
    Some(Path { bits: 30, len: 5 }),
    Some(Path { bits: 1, len: 6 }),
    Some(Path { bits: 33, len: 6 }),
    Some(Path { bits: 17, len: 6 }),
    Some(Path { bits: 49, len: 6 }),
    Some(Path { bits: 9, len: 6 }),
    Some(Path { bits: 41, len: 6 }),
    Some(Path { bits: 25, len: 6 }),
    Some(Path { bits: 57, len: 6 }),
    Some(Path { bits: 5, len: 6 }),
    Some(Path { bits: 37, len: 6 }),
    Some(Path { bits: 21, len: 6 }),
    Some(Path { bits: 53, len: 6 }),
    Some(Path { bits: 13, len: 6 }),
    Some(Path { bits: 45, len: 6 }),
    Some(Path { bits: 29, len: 6 }),
    Some(Path { bits: 61, len: 6 }),
    Some(Path { bits: 3, len: 6 }),
    Some(Path { bits: 35, len: 6 }),
    Some(Path { bits: 19, len: 6 }),
    Some(Path { bits: 51, len: 6 }),
    Some(Path { bits: 11, len: 6 }),
    Some(Path { bits: 43, len: 6 }),
    Some(Path { bits: 27, len: 6 }),
    Some(Path { bits: 59, len: 6 }),
    Some(Path { bits: 7, len: 6 }),
    Some(Path { bits: 39, len: 6 }),
    Some(Path { bits: 23, len: 6 }),
    Some(Path { bits: 55, len: 6 }),
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
    None,
];
pub(super) const LENGTH_PATH: [[Option<Path>; 256]; 8] = [
    [
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None,
    ],
    [
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None, None, None, None, None, None, None, None, None, None, None, None, None, None, None,
        None,
    ],
    [
        None,
        None,
        Some(Path { bits: 0, len: 3 }),
        Some(Path { bits: 4, len: 5 }),
        Some(Path { bits: 20, len: 5 }),
        Some(Path { bits: 12, len: 5 }),
        Some(Path { bits: 28, len: 5 }),
        Some(Path { bits: 2, len: 4 }),
        Some(Path { bits: 10, len: 4 }),
        Some(Path { bits: 6, len: 4 }),
        Some(Path { bits: 14, len: 4 }),
        Some(Path { bits: 1, len: 5 }),
        Some(Path { bits: 17, len: 5 }),
        Some(Path { bits: 9, len: 5 }),
        Some(Path { bits: 25, len: 5 }),
        Some(Path { bits: 5, len: 5 }),
        Some(Path { bits: 21, len: 5 }),
        Some(Path { bits: 13, len: 5 }),
        Some(Path { bits: 29, len: 5 }),
        Some(Path { bits: 3, len: 6 }),
        Some(Path { bits: 35, len: 6 }),
        Some(Path { bits: 19, len: 6 }),
        Some(Path { bits: 51, len: 6 }),
        Some(Path { bits: 11, len: 7 }),
        Some(Path { bits: 75, len: 7 }),
        Some(Path { bits: 43, len: 7 }),
        Some(Path { bits: 107, len: 7 }),
        Some(Path { bits: 27, len: 7 }),
        Some(Path { bits: 91, len: 7 }),
        Some(Path { bits: 59, len: 7 }),
        Some(Path { bits: 123, len: 7 }),
        Some(Path { bits: 7, len: 9 }),
        Some(Path { bits: 263, len: 9 }),
        Some(Path { bits: 135, len: 9 }),
        Some(Path { bits: 391, len: 9 }),
        Some(Path { bits: 71, len: 9 }),
        Some(Path { bits: 327, len: 9 }),
        Some(Path { bits: 199, len: 9 }),
        Some(Path { bits: 455, len: 9 }),
        Some(Path { bits: 39, len: 9 }),
        Some(Path { bits: 295, len: 9 }),
        Some(Path { bits: 167, len: 9 }),
        Some(Path { bits: 423, len: 9 }),
        Some(Path { bits: 103, len: 9 }),
        Some(Path { bits: 359, len: 9 }),
        Some(Path { bits: 231, len: 9 }),
        Some(Path { bits: 487, len: 9 }),
        Some(Path { bits: 23, len: 9 }),
        Some(Path { bits: 279, len: 9 }),
        Some(Path { bits: 151, len: 9 }),
        Some(Path { bits: 407, len: 9 }),
        Some(Path { bits: 87, len: 9 }),
        Some(Path { bits: 343, len: 9 }),
        Some(Path { bits: 215, len: 9 }),
        Some(Path { bits: 471, len: 9 }),
        Some(Path { bits: 55, len: 9 }),
        Some(Path { bits: 311, len: 9 }),
        Some(Path { bits: 183, len: 9 }),
        Some(Path { bits: 439, len: 9 }),
        Some(Path { bits: 119, len: 9 }),
        Some(Path { bits: 375, len: 9 }),
        Some(Path { bits: 247, len: 9 }),
        Some(Path { bits: 503, len: 9 }),
        Some(Path { bits: 15, len: 12 }),
        Some(Path {
            bits: 2063,
            len: 12,
        }),
        Some(Path {
            bits: 1039,
            len: 12,
        }),
        Some(Path {
            bits: 3087,
            len: 12,
        }),
        Some(Path { bits: 527, len: 12 }),
        Some(Path {
            bits: 2575,
            len: 12,
        }),
        Some(Path {
            bits: 1551,
            len: 12,
        }),
        Some(Path {
            bits: 3599,
            len: 12,
        }),
        Some(Path { bits: 271, len: 12 }),
        Some(Path {
            bits: 2319,
            len: 12,
        }),
        Some(Path {
            bits: 1295,
            len: 12,
        }),
        Some(Path {
            bits: 3343,
            len: 12,
        }),
        Some(Path { bits: 783, len: 12 }),
        Some(Path {
            bits: 2831,
            len: 12,
        }),
        Some(Path {
            bits: 1807,
            len: 12,
        }),
        Some(Path {
            bits: 3855,
            len: 12,
        }),
        Some(Path { bits: 143, len: 12 }),
        Some(Path {
            bits: 2191,
            len: 12,
        }),
        Some(Path {
            bits: 1167,
            len: 12,
        }),
        Some(Path {
            bits: 3215,
            len: 12,
        }),
        Some(Path { bits: 655, len: 12 }),
        Some(Path {
            bits: 2703,
            len: 12,
        }),
        Some(Path {
            bits: 1679,
            len: 12,
        }),
        Some(Path {
            bits: 3727,
            len: 12,
        }),
        Some(Path { bits: 399, len: 12 }),
        Some(Path {
            bits: 2447,
            len: 12,
        }),
        Some(Path {
            bits: 1423,
            len: 12,
        }),
        Some(Path {
            bits: 3471,
            len: 12,
        }),
        Some(Path { bits: 911, len: 12 }),
        Some(Path {
            bits: 2959,
            len: 12,
        }),
        Some(Path {
            bits: 1935,
            len: 12,
        }),
        Some(Path {
            bits: 3983,
            len: 12,
        }),
        Some(Path { bits: 79, len: 12 }),
        Some(Path {
            bits: 2127,
            len: 12,
        }),
        Some(Path {
            bits: 1103,
            len: 12,
        }),
        Some(Path {
            bits: 3151,
            len: 12,
        }),
        Some(Path { bits: 591, len: 12 }),
        Some(Path {
            bits: 2639,
            len: 12,
        }),
        Some(Path {
            bits: 1615,
            len: 12,
        }),
        Some(Path {
            bits: 3663,
            len: 12,
        }),
        Some(Path { bits: 335, len: 12 }),
        Some(Path {
            bits: 2383,
            len: 12,
        }),
        Some(Path {
            bits: 1359,
            len: 12,
        }),
        Some(Path {
            bits: 3407,
            len: 12,
        }),
        Some(Path { bits: 847, len: 12 }),
        Some(Path {
            bits: 2895,
            len: 12,
        }),
        Some(Path {
            bits: 1871,
            len: 12,
        }),
        Some(Path {
            bits: 3919,
            len: 12,
        }),
        Some(Path { bits: 207, len: 12 }),
        Some(Path {
            bits: 2255,
            len: 12,
        }),
        Some(Path {
            bits: 1231,
            len: 12,
        }),
        Some(Path {
            bits: 3279,
            len: 12,
        }),
        Some(Path { bits: 719, len: 12 }),
        Some(Path {
            bits: 2767,
            len: 12,
        }),
        Some(Path {
            bits: 1743,
            len: 12,
        }),
        Some(Path {
            bits: 3791,
            len: 12,
        }),
        Some(Path { bits: 463, len: 12 }),
        Some(Path {
            bits: 2511,
            len: 12,
        }),
        Some(Path {
            bits: 1487,
            len: 12,
        }),
        Some(Path {
            bits: 3535,
            len: 12,
        }),
        Some(Path { bits: 975, len: 12 }),
        Some(Path {
            bits: 3023,
            len: 12,
        }),
        Some(Path {
            bits: 1999,
            len: 12,
        }),
        Some(Path {
            bits: 4047,
            len: 12,
        }),
        Some(Path { bits: 47, len: 13 }),
        Some(Path {
            bits: 4143,
            len: 13,
        }),
        Some(Path {
            bits: 2095,
            len: 13,
        }),
        Some(Path {
            bits: 6191,
            len: 13,
        }),
        Some(Path {
            bits: 1071,
            len: 13,
        }),
        Some(Path {
            bits: 5167,
            len: 13,
        }),
        Some(Path {
            bits: 3119,
            len: 13,
        }),
        Some(Path {
            bits: 7215,
            len: 13,
        }),
        Some(Path { bits: 559, len: 13 }),
        Some(Path {
            bits: 4655,
            len: 13,
        }),
        Some(Path {
            bits: 2607,
            len: 13,
        }),
        Some(Path {
            bits: 6703,
            len: 13,
        }),
        Some(Path {
            bits: 1583,
            len: 13,
        }),
        Some(Path {
            bits: 5679,
            len: 13,
        }),
        Some(Path {
            bits: 3631,
            len: 13,
        }),
        Some(Path {
            bits: 7727,
            len: 13,
        }),
        Some(Path { bits: 303, len: 13 }),
        Some(Path {
            bits: 4399,
            len: 13,
        }),
        Some(Path {
            bits: 2351,
            len: 13,
        }),
        Some(Path {
            bits: 6447,
            len: 13,
        }),
        Some(Path {
            bits: 1327,
            len: 13,
        }),
        Some(Path {
            bits: 5423,
            len: 13,
        }),
        Some(Path {
            bits: 3375,
            len: 13,
        }),
        Some(Path {
            bits: 7471,
            len: 13,
        }),
        Some(Path { bits: 815, len: 13 }),
        Some(Path {
            bits: 4911,
            len: 13,
        }),
        Some(Path {
            bits: 2863,
            len: 13,
        }),
        Some(Path {
            bits: 6959,
            len: 13,
        }),
        Some(Path {
            bits: 1839,
            len: 13,
        }),
        Some(Path {
            bits: 5935,
            len: 13,
        }),
        Some(Path {
            bits: 3887,
            len: 13,
        }),
        Some(Path {
            bits: 7983,
            len: 13,
        }),
        Some(Path { bits: 175, len: 13 }),
        Some(Path {
            bits: 4271,
            len: 13,
        }),
        Some(Path {
            bits: 2223,
            len: 13,
        }),
        Some(Path {
            bits: 6319,
            len: 13,
        }),
        Some(Path {
            bits: 1199,
            len: 13,
        }),
        Some(Path {
            bits: 5295,
            len: 13,
        }),
        Some(Path {
            bits: 3247,
            len: 13,
        }),
        Some(Path {
            bits: 7343,
            len: 13,
        }),
        Some(Path { bits: 687, len: 13 }),
        Some(Path {
            bits: 4783,
            len: 13,
        }),
        Some(Path {
            bits: 2735,
            len: 13,
        }),
        Some(Path {
            bits: 6831,
            len: 13,
        }),
        Some(Path {
            bits: 1711,
            len: 13,
        }),
        Some(Path {
            bits: 5807,
            len: 13,
        }),
        Some(Path {
            bits: 3759,
            len: 13,
        }),
        Some(Path {
            bits: 7855,
            len: 13,
        }),
        Some(Path { bits: 431, len: 13 }),
        Some(Path {
            bits: 4527,
            len: 13,
        }),
        Some(Path {
            bits: 2479,
            len: 13,
        }),
        Some(Path {
            bits: 6575,
            len: 13,
        }),
        Some(Path {
            bits: 1455,
            len: 13,
        }),
        Some(Path {
            bits: 5551,
            len: 13,
        }),
        Some(Path {
            bits: 3503,
            len: 13,
        }),
        Some(Path {
            bits: 7599,
            len: 13,
        }),
        Some(Path { bits: 943, len: 13 }),
        Some(Path {
            bits: 5039,
            len: 13,
        }),
        Some(Path {
            bits: 2991,
            len: 13,
        }),
        Some(Path {
            bits: 7087,
            len: 13,
        }),
        Some(Path {
            bits: 1967,
            len: 13,
        }),
        Some(Path {
            bits: 6063,
            len: 13,
        }),
        Some(Path {
            bits: 4015,
            len: 13,
        }),
        Some(Path {
            bits: 8111,
            len: 13,
        }),
        Some(Path { bits: 111, len: 13 }),
        Some(Path {
            bits: 4207,
            len: 13,
        }),
        Some(Path {
            bits: 2159,
            len: 13,
        }),
        Some(Path {
            bits: 6255,
            len: 13,
        }),
        Some(Path {
            bits: 1135,
            len: 13,
        }),
        Some(Path {
            bits: 5231,
            len: 13,
        }),
        Some(Path {
            bits: 3183,
            len: 13,
        }),
        Some(Path {
            bits: 7279,
            len: 13,
        }),
        Some(Path { bits: 623, len: 13 }),
        Some(Path {
            bits: 4719,
            len: 13,
        }),
        Some(Path {
            bits: 2671,
            len: 13,
        }),
        Some(Path {
            bits: 6767,
            len: 13,
        }),
        Some(Path {
            bits: 1647,
            len: 13,
        }),
        Some(Path {
            bits: 5743,
            len: 13,
        }),
        Some(Path {
            bits: 3695,
            len: 13,
        }),
        Some(Path {
            bits: 7791,
            len: 13,
        }),
        Some(Path { bits: 367, len: 13 }),
        Some(Path {
            bits: 4463,
            len: 13,
        }),
        Some(Path {
            bits: 2415,
            len: 13,
        }),
        Some(Path {
            bits: 6511,
            len: 13,
        }),
        Some(Path {
            bits: 1391,
            len: 13,
        }),
        Some(Path {
            bits: 5487,
            len: 13,
        }),
        Some(Path {
            bits: 3439,
            len: 13,
        }),
        Some(Path {
            bits: 7535,
            len: 13,
        }),
        Some(Path { bits: 879, len: 13 }),
        Some(Path {
            bits: 4975,
            len: 13,
        }),
        Some(Path {
            bits: 2927,
            len: 13,
        }),
        Some(Path {
            bits: 7023,
            len: 13,
        }),
        Some(Path {
            bits: 1903,
            len: 13,
        }),
        Some(Path {
            bits: 5999,
            len: 13,
        }),
        Some(Path {
            bits: 3951,
            len: 13,
        }),
        Some(Path {
            bits: 8047,
            len: 13,
        }),
        Some(Path { bits: 239, len: 13 }),
        Some(Path {
            bits: 4335,
            len: 13,
        }),
        Some(Path {
            bits: 2287,
            len: 13,
        }),
        Some(Path {
            bits: 6383,
            len: 13,
        }),
        Some(Path {
            bits: 1263,
            len: 13,
        }),
        Some(Path {
            bits: 5359,
            len: 13,
        }),
        Some(Path {
            bits: 3311,
            len: 13,
        }),
        Some(Path {
            bits: 7407,
            len: 13,
        }),
        Some(Path { bits: 751, len: 13 }),
        Some(Path {
            bits: 4847,
            len: 13,
        }),
        Some(Path {
            bits: 2799,
            len: 13,
        }),
        Some(Path {
            bits: 6895,
            len: 13,
        }),
        Some(Path {
            bits: 1775,
            len: 13,
        }),
        Some(Path {
            bits: 5871,
            len: 13,
        }),
        Some(Path {
            bits: 3823,
            len: 13,
        }),
        Some(Path {
            bits: 7919,
            len: 13,
        }),
        Some(Path { bits: 495, len: 13 }),
        Some(Path {
            bits: 4591,
            len: 13,
        }),
        Some(Path {
            bits: 2543,
            len: 13,
        }),
        Some(Path {
            bits: 6639,
            len: 13,
        }),
        Some(Path {
            bits: 1519,
            len: 13,
        }),
        Some(Path {
            bits: 5615,
            len: 13,
        }),
        Some(Path {
            bits: 3567,
            len: 13,
        }),
        Some(Path {
            bits: 7663,
            len: 13,
        }),
        Some(Path {
            bits: 1007,
            len: 13,
        }),
        Some(Path {
            bits: 5103,
            len: 13,
        }),
        Some(Path {
            bits: 3055,
            len: 13,
        }),
        Some(Path {
            bits: 7151,
            len: 13,
        }),
        Some(Path {
            bits: 2031,
            len: 13,
        }),
        Some(Path {
            bits: 6127,
            len: 13,
        }),
        Some(Path {
            bits: 4079,
            len: 13,
        }),
        Some(Path {
            bits: 8175,
            len: 13,
        }),
        Some(Path { bits: 31, len: 5 }),
    ],
    [
        None,
        None,
        None,
        Some(Path { bits: 0, len: 4 }),
        Some(Path { bits: 8, len: 4 }),
        Some(Path { bits: 4, len: 4 }),
        Some(Path { bits: 12, len: 4 }),
        Some(Path { bits: 2, len: 4 }),
        Some(Path { bits: 10, len: 4 }),
        Some(Path { bits: 6, len: 4 }),
        Some(Path { bits: 14, len: 4 }),
        Some(Path { bits: 1, len: 5 }),
        Some(Path { bits: 17, len: 5 }),
        Some(Path { bits: 9, len: 5 }),
        Some(Path { bits: 25, len: 5 }),
        Some(Path { bits: 5, len: 5 }),
        Some(Path { bits: 21, len: 5 }),
        Some(Path { bits: 13, len: 5 }),
        Some(Path { bits: 29, len: 5 }),
        Some(Path { bits: 3, len: 6 }),
        Some(Path { bits: 35, len: 6 }),
        Some(Path { bits: 19, len: 6 }),
        Some(Path { bits: 51, len: 6 }),
        Some(Path { bits: 11, len: 7 }),
        Some(Path { bits: 75, len: 7 }),
        Some(Path { bits: 43, len: 7 }),
        Some(Path { bits: 107, len: 7 }),
        Some(Path { bits: 27, len: 7 }),
        Some(Path { bits: 91, len: 7 }),
        Some(Path { bits: 59, len: 7 }),
        Some(Path { bits: 123, len: 7 }),
        Some(Path { bits: 7, len: 9 }),
        Some(Path { bits: 263, len: 9 }),
        Some(Path { bits: 135, len: 9 }),
        Some(Path { bits: 391, len: 9 }),
        Some(Path { bits: 71, len: 9 }),
        Some(Path { bits: 327, len: 9 }),
        Some(Path { bits: 199, len: 9 }),
        Some(Path { bits: 455, len: 9 }),
        Some(Path { bits: 39, len: 9 }),
        Some(Path { bits: 295, len: 9 }),
        Some(Path { bits: 167, len: 9 }),
        Some(Path { bits: 423, len: 9 }),
        Some(Path { bits: 103, len: 9 }),
        Some(Path { bits: 359, len: 9 }),
        Some(Path { bits: 231, len: 9 }),
        Some(Path { bits: 487, len: 9 }),
        Some(Path { bits: 23, len: 9 }),
        Some(Path { bits: 279, len: 9 }),
        Some(Path { bits: 151, len: 9 }),
        Some(Path { bits: 407, len: 9 }),
        Some(Path { bits: 87, len: 9 }),
        Some(Path { bits: 343, len: 9 }),
        Some(Path { bits: 215, len: 9 }),
        Some(Path { bits: 471, len: 9 }),
        Some(Path { bits: 55, len: 9 }),
        Some(Path { bits: 311, len: 9 }),
        Some(Path { bits: 183, len: 9 }),
        Some(Path { bits: 439, len: 9 }),
        Some(Path { bits: 119, len: 9 }),
        Some(Path { bits: 375, len: 9 }),
        Some(Path { bits: 247, len: 9 }),
        Some(Path { bits: 503, len: 9 }),
        Some(Path { bits: 15, len: 12 }),
        Some(Path {
            bits: 2063,
            len: 12,
        }),
        Some(Path {
            bits: 1039,
            len: 12,
        }),
        Some(Path {
            bits: 3087,
            len: 12,
        }),
        Some(Path { bits: 527, len: 12 }),
        Some(Path {
            bits: 2575,
            len: 12,
        }),
        Some(Path {
            bits: 1551,
            len: 12,
        }),
        Some(Path {
            bits: 3599,
            len: 12,
        }),
        Some(Path { bits: 271, len: 12 }),
        Some(Path {
            bits: 2319,
            len: 12,
        }),
        Some(Path {
            bits: 1295,
            len: 12,
        }),
        Some(Path {
            bits: 3343,
            len: 12,
        }),
        Some(Path { bits: 783, len: 12 }),
        Some(Path {
            bits: 2831,
            len: 12,
        }),
        Some(Path {
            bits: 1807,
            len: 12,
        }),
        Some(Path {
            bits: 3855,
            len: 12,
        }),
        Some(Path { bits: 143, len: 12 }),
        Some(Path {
            bits: 2191,
            len: 12,
        }),
        Some(Path {
            bits: 1167,
            len: 12,
        }),
        Some(Path {
            bits: 3215,
            len: 12,
        }),
        Some(Path { bits: 655, len: 12 }),
        Some(Path {
            bits: 2703,
            len: 12,
        }),
        Some(Path {
            bits: 1679,
            len: 12,
        }),
        Some(Path {
            bits: 3727,
            len: 12,
        }),
        Some(Path { bits: 399, len: 12 }),
        Some(Path {
            bits: 2447,
            len: 12,
        }),
        Some(Path {
            bits: 1423,
            len: 12,
        }),
        Some(Path {
            bits: 3471,
            len: 12,
        }),
        Some(Path { bits: 911, len: 12 }),
        Some(Path {
            bits: 2959,
            len: 12,
        }),
        Some(Path {
            bits: 1935,
            len: 12,
        }),
        Some(Path {
            bits: 3983,
            len: 12,
        }),
        Some(Path { bits: 79, len: 12 }),
        Some(Path {
            bits: 2127,
            len: 12,
        }),
        Some(Path {
            bits: 1103,
            len: 12,
        }),
        Some(Path {
            bits: 3151,
            len: 12,
        }),
        Some(Path { bits: 591, len: 12 }),
        Some(Path {
            bits: 2639,
            len: 12,
        }),
        Some(Path {
            bits: 1615,
            len: 12,
        }),
        Some(Path {
            bits: 3663,
            len: 12,
        }),
        Some(Path { bits: 335, len: 12 }),
        Some(Path {
            bits: 2383,
            len: 12,
        }),
        Some(Path {
            bits: 1359,
            len: 12,
        }),
        Some(Path {
            bits: 3407,
            len: 12,
        }),
        Some(Path { bits: 847, len: 12 }),
        Some(Path {
            bits: 2895,
            len: 12,
        }),
        Some(Path {
            bits: 1871,
            len: 12,
        }),
        Some(Path {
            bits: 3919,
            len: 12,
        }),
        Some(Path { bits: 207, len: 12 }),
        Some(Path {
            bits: 2255,
            len: 12,
        }),
        Some(Path {
            bits: 1231,
            len: 12,
        }),
        Some(Path {
            bits: 3279,
            len: 12,
        }),
        Some(Path { bits: 719, len: 12 }),
        Some(Path {
            bits: 2767,
            len: 12,
        }),
        Some(Path {
            bits: 1743,
            len: 12,
        }),
        Some(Path {
            bits: 3791,
            len: 12,
        }),
        Some(Path { bits: 463, len: 12 }),
        Some(Path {
            bits: 2511,
            len: 12,
        }),
        Some(Path {
            bits: 1487,
            len: 12,
        }),
        Some(Path {
            bits: 3535,
            len: 12,
        }),
        Some(Path { bits: 975, len: 12 }),
        Some(Path {
            bits: 3023,
            len: 12,
        }),
        Some(Path {
            bits: 1999,
            len: 12,
        }),
        Some(Path {
            bits: 4047,
            len: 12,
        }),
        Some(Path { bits: 47, len: 13 }),
        Some(Path {
            bits: 4143,
            len: 13,
        }),
        Some(Path {
            bits: 2095,
            len: 13,
        }),
        Some(Path {
            bits: 6191,
            len: 13,
        }),
        Some(Path {
            bits: 1071,
            len: 13,
        }),
        Some(Path {
            bits: 5167,
            len: 13,
        }),
        Some(Path {
            bits: 3119,
            len: 13,
        }),
        Some(Path {
            bits: 7215,
            len: 13,
        }),
        Some(Path { bits: 559, len: 13 }),
        Some(Path {
            bits: 4655,
            len: 13,
        }),
        Some(Path {
            bits: 2607,
            len: 13,
        }),
        Some(Path {
            bits: 6703,
            len: 13,
        }),
        Some(Path {
            bits: 1583,
            len: 13,
        }),
        Some(Path {
            bits: 5679,
            len: 13,
        }),
        Some(Path {
            bits: 3631,
            len: 13,
        }),
        Some(Path {
            bits: 7727,
            len: 13,
        }),
        Some(Path { bits: 303, len: 13 }),
        Some(Path {
            bits: 4399,
            len: 13,
        }),
        Some(Path {
            bits: 2351,
            len: 13,
        }),
        Some(Path {
            bits: 6447,
            len: 13,
        }),
        Some(Path {
            bits: 1327,
            len: 13,
        }),
        Some(Path {
            bits: 5423,
            len: 13,
        }),
        Some(Path {
            bits: 3375,
            len: 13,
        }),
        Some(Path {
            bits: 7471,
            len: 13,
        }),
        Some(Path { bits: 815, len: 13 }),
        Some(Path {
            bits: 4911,
            len: 13,
        }),
        Some(Path {
            bits: 2863,
            len: 13,
        }),
        Some(Path {
            bits: 6959,
            len: 13,
        }),
        Some(Path {
            bits: 1839,
            len: 13,
        }),
        Some(Path {
            bits: 5935,
            len: 13,
        }),
        Some(Path {
            bits: 3887,
            len: 13,
        }),
        Some(Path {
            bits: 7983,
            len: 13,
        }),
        Some(Path { bits: 175, len: 13 }),
        Some(Path {
            bits: 4271,
            len: 13,
        }),
        Some(Path {
            bits: 2223,
            len: 13,
        }),
        Some(Path {
            bits: 6319,
            len: 13,
        }),
        Some(Path {
            bits: 1199,
            len: 13,
        }),
        Some(Path {
            bits: 5295,
            len: 13,
        }),
        Some(Path {
            bits: 3247,
            len: 13,
        }),
        Some(Path {
            bits: 7343,
            len: 13,
        }),
        Some(Path { bits: 687, len: 13 }),
        Some(Path {
            bits: 4783,
            len: 13,
        }),
        Some(Path {
            bits: 2735,
            len: 13,
        }),
        Some(Path {
            bits: 6831,
            len: 13,
        }),
        Some(Path {
            bits: 1711,
            len: 13,
        }),
        Some(Path {
            bits: 5807,
            len: 13,
        }),
        Some(Path {
            bits: 3759,
            len: 13,
        }),
        Some(Path {
            bits: 7855,
            len: 13,
        }),
        Some(Path { bits: 431, len: 13 }),
        Some(Path {
            bits: 4527,
            len: 13,
        }),
        Some(Path {
            bits: 2479,
            len: 13,
        }),
        Some(Path {
            bits: 6575,
            len: 13,
        }),
        Some(Path {
            bits: 1455,
            len: 13,
        }),
        Some(Path {
            bits: 5551,
            len: 13,
        }),
        Some(Path {
            bits: 3503,
            len: 13,
        }),
        Some(Path {
            bits: 7599,
            len: 13,
        }),
        Some(Path { bits: 943, len: 13 }),
        Some(Path {
            bits: 5039,
            len: 13,
        }),
        Some(Path {
            bits: 2991,
            len: 13,
        }),
        Some(Path {
            bits: 7087,
            len: 13,
        }),
        Some(Path {
            bits: 1967,
            len: 13,
        }),
        Some(Path {
            bits: 6063,
            len: 13,
        }),
        Some(Path {
            bits: 4015,
            len: 13,
        }),
        Some(Path {
            bits: 8111,
            len: 13,
        }),
        Some(Path { bits: 111, len: 13 }),
        Some(Path {
            bits: 4207,
            len: 13,
        }),
        Some(Path {
            bits: 2159,
            len: 13,
        }),
        Some(Path {
            bits: 6255,
            len: 13,
        }),
        Some(Path {
            bits: 1135,
            len: 13,
        }),
        Some(Path {
            bits: 5231,
            len: 13,
        }),
        Some(Path {
            bits: 3183,
            len: 13,
        }),
        Some(Path {
            bits: 7279,
            len: 13,
        }),
        Some(Path { bits: 623, len: 13 }),
        Some(Path {
            bits: 4719,
            len: 13,
        }),
        Some(Path {
            bits: 2671,
            len: 13,
        }),
        Some(Path {
            bits: 6767,
            len: 13,
        }),
        Some(Path {
            bits: 1647,
            len: 13,
        }),
        Some(Path {
            bits: 5743,
            len: 13,
        }),
        Some(Path {
            bits: 3695,
            len: 13,
        }),
        Some(Path {
            bits: 7791,
            len: 13,
        }),
        Some(Path { bits: 367, len: 13 }),
        Some(Path {
            bits: 4463,
            len: 13,
        }),
        Some(Path {
            bits: 2415,
            len: 13,
        }),
        Some(Path {
            bits: 6511,
            len: 13,
        }),
        Some(Path {
            bits: 1391,
            len: 13,
        }),
        Some(Path {
            bits: 5487,
            len: 13,
        }),
        Some(Path {
            bits: 3439,
            len: 13,
        }),
        Some(Path {
            bits: 7535,
            len: 13,
        }),
        Some(Path { bits: 879, len: 13 }),
        Some(Path {
            bits: 4975,
            len: 13,
        }),
        Some(Path {
            bits: 2927,
            len: 13,
        }),
        Some(Path {
            bits: 7023,
            len: 13,
        }),
        Some(Path {
            bits: 1903,
            len: 13,
        }),
        Some(Path {
            bits: 5999,
            len: 13,
        }),
        Some(Path {
            bits: 3951,
            len: 13,
        }),
        Some(Path {
            bits: 8047,
            len: 13,
        }),
        Some(Path { bits: 239, len: 13 }),
        Some(Path {
            bits: 4335,
            len: 13,
        }),
        Some(Path {
            bits: 2287,
            len: 13,
        }),
        Some(Path {
            bits: 6383,
            len: 13,
        }),
        Some(Path {
            bits: 1263,
            len: 13,
        }),
        Some(Path {
            bits: 5359,
            len: 13,
        }),
        Some(Path {
            bits: 3311,
            len: 13,
        }),
        Some(Path {
            bits: 7407,
            len: 13,
        }),
        Some(Path { bits: 751, len: 13 }),
        Some(Path {
            bits: 4847,
            len: 13,
        }),
        Some(Path {
            bits: 2799,
            len: 13,
        }),
        Some(Path {
            bits: 6895,
            len: 13,
        }),
        Some(Path {
            bits: 1775,
            len: 13,
        }),
        Some(Path {
            bits: 5871,
            len: 13,
        }),
        Some(Path {
            bits: 3823,
            len: 13,
        }),
        Some(Path {
            bits: 7919,
            len: 13,
        }),
        Some(Path { bits: 495, len: 13 }),
        Some(Path {
            bits: 4591,
            len: 13,
        }),
        Some(Path {
            bits: 2543,
            len: 13,
        }),
        Some(Path {
            bits: 6639,
            len: 13,
        }),
        Some(Path {
            bits: 1519,
            len: 13,
        }),
        Some(Path {
            bits: 5615,
            len: 13,
        }),
        Some(Path {
            bits: 3567,
            len: 13,
        }),
        Some(Path {
            bits: 7663,
            len: 13,
        }),
        Some(Path {
            bits: 1007,
            len: 13,
        }),
        Some(Path {
            bits: 5103,
            len: 13,
        }),
        Some(Path {
            bits: 3055,
            len: 13,
        }),
        Some(Path {
            bits: 7151,
            len: 13,
        }),
        Some(Path {
            bits: 2031,
            len: 13,
        }),
        Some(Path {
            bits: 6127,
            len: 13,
        }),
        Some(Path {
            bits: 4079,
            len: 13,
        }),
        Some(Path {
            bits: 8175,
            len: 13,
        }),
        Some(Path { bits: 31, len: 5 }),
    ],
    [
        None,
        None,
        None,
        None,
        Some(Path { bits: 0, len: 3 }),
        Some(Path { bits: 4, len: 4 }),
        Some(Path { bits: 12, len: 4 }),
        Some(Path { bits: 2, len: 4 }),
        Some(Path { bits: 10, len: 4 }),
        Some(Path { bits: 6, len: 4 }),
        Some(Path { bits: 14, len: 4 }),
        Some(Path { bits: 1, len: 5 }),
        Some(Path { bits: 17, len: 5 }),
        Some(Path { bits: 9, len: 5 }),
        Some(Path { bits: 25, len: 5 }),
        Some(Path { bits: 5, len: 5 }),
        Some(Path { bits: 21, len: 5 }),
        Some(Path { bits: 13, len: 5 }),
        Some(Path { bits: 29, len: 5 }),
        Some(Path { bits: 3, len: 6 }),
        Some(Path { bits: 35, len: 6 }),
        Some(Path { bits: 19, len: 6 }),
        Some(Path { bits: 51, len: 6 }),
        Some(Path { bits: 11, len: 7 }),
        Some(Path { bits: 75, len: 7 }),
        Some(Path { bits: 43, len: 7 }),
        Some(Path { bits: 107, len: 7 }),
        Some(Path { bits: 27, len: 7 }),
        Some(Path { bits: 91, len: 7 }),
        Some(Path { bits: 59, len: 7 }),
        Some(Path { bits: 123, len: 7 }),
        Some(Path { bits: 7, len: 9 }),
        Some(Path { bits: 263, len: 9 }),
        Some(Path { bits: 135, len: 9 }),
        Some(Path { bits: 391, len: 9 }),
        Some(Path { bits: 71, len: 9 }),
        Some(Path { bits: 327, len: 9 }),
        Some(Path { bits: 199, len: 9 }),
        Some(Path { bits: 455, len: 9 }),
        Some(Path { bits: 39, len: 9 }),
        Some(Path { bits: 295, len: 9 }),
        Some(Path { bits: 167, len: 9 }),
        Some(Path { bits: 423, len: 9 }),
        Some(Path { bits: 103, len: 9 }),
        Some(Path { bits: 359, len: 9 }),
        Some(Path { bits: 231, len: 9 }),
        Some(Path { bits: 487, len: 9 }),
        Some(Path { bits: 23, len: 9 }),
        Some(Path { bits: 279, len: 9 }),
        Some(Path { bits: 151, len: 9 }),
        Some(Path { bits: 407, len: 9 }),
        Some(Path { bits: 87, len: 9 }),
        Some(Path { bits: 343, len: 9 }),
        Some(Path { bits: 215, len: 9 }),
        Some(Path { bits: 471, len: 9 }),
        Some(Path { bits: 55, len: 9 }),
        Some(Path { bits: 311, len: 9 }),
        Some(Path { bits: 183, len: 9 }),
        Some(Path { bits: 439, len: 9 }),
        Some(Path { bits: 119, len: 9 }),
        Some(Path { bits: 375, len: 9 }),
        Some(Path { bits: 247, len: 9 }),
        Some(Path { bits: 503, len: 9 }),
        Some(Path { bits: 15, len: 12 }),
        Some(Path {
            bits: 2063,
            len: 12,
        }),
        Some(Path {
            bits: 1039,
            len: 12,
        }),
        Some(Path {
            bits: 3087,
            len: 12,
        }),
        Some(Path { bits: 527, len: 12 }),
        Some(Path {
            bits: 2575,
            len: 12,
        }),
        Some(Path {
            bits: 1551,
            len: 12,
        }),
        Some(Path {
            bits: 3599,
            len: 12,
        }),
        Some(Path { bits: 271, len: 12 }),
        Some(Path {
            bits: 2319,
            len: 12,
        }),
        Some(Path {
            bits: 1295,
            len: 12,
        }),
        Some(Path {
            bits: 3343,
            len: 12,
        }),
        Some(Path { bits: 783, len: 12 }),
        Some(Path {
            bits: 2831,
            len: 12,
        }),
        Some(Path {
            bits: 1807,
            len: 12,
        }),
        Some(Path {
            bits: 3855,
            len: 12,
        }),
        Some(Path { bits: 143, len: 12 }),
        Some(Path {
            bits: 2191,
            len: 12,
        }),
        Some(Path {
            bits: 1167,
            len: 12,
        }),
        Some(Path {
            bits: 3215,
            len: 12,
        }),
        Some(Path { bits: 655, len: 12 }),
        Some(Path {
            bits: 2703,
            len: 12,
        }),
        Some(Path {
            bits: 1679,
            len: 12,
        }),
        Some(Path {
            bits: 3727,
            len: 12,
        }),
        Some(Path { bits: 399, len: 12 }),
        Some(Path {
            bits: 2447,
            len: 12,
        }),
        Some(Path {
            bits: 1423,
            len: 12,
        }),
        Some(Path {
            bits: 3471,
            len: 12,
        }),
        Some(Path { bits: 911, len: 12 }),
        Some(Path {
            bits: 2959,
            len: 12,
        }),
        Some(Path {
            bits: 1935,
            len: 12,
        }),
        Some(Path {
            bits: 3983,
            len: 12,
        }),
        Some(Path { bits: 79, len: 12 }),
        Some(Path {
            bits: 2127,
            len: 12,
        }),
        Some(Path {
            bits: 1103,
            len: 12,
        }),
        Some(Path {
            bits: 3151,
            len: 12,
        }),
        Some(Path { bits: 591, len: 12 }),
        Some(Path {
            bits: 2639,
            len: 12,
        }),
        Some(Path {
            bits: 1615,
            len: 12,
        }),
        Some(Path {
            bits: 3663,
            len: 12,
        }),
        Some(Path { bits: 335, len: 12 }),
        Some(Path {
            bits: 2383,
            len: 12,
        }),
        Some(Path {
            bits: 1359,
            len: 12,
        }),
        Some(Path {
            bits: 3407,
            len: 12,
        }),
        Some(Path { bits: 847, len: 12 }),
        Some(Path {
            bits: 2895,
            len: 12,
        }),
        Some(Path {
            bits: 1871,
            len: 12,
        }),
        Some(Path {
            bits: 3919,
            len: 12,
        }),
        Some(Path { bits: 207, len: 12 }),
        Some(Path {
            bits: 2255,
            len: 12,
        }),
        Some(Path {
            bits: 1231,
            len: 12,
        }),
        Some(Path {
            bits: 3279,
            len: 12,
        }),
        Some(Path { bits: 719, len: 12 }),
        Some(Path {
            bits: 2767,
            len: 12,
        }),
        Some(Path {
            bits: 1743,
            len: 12,
        }),
        Some(Path {
            bits: 3791,
            len: 12,
        }),
        Some(Path { bits: 463, len: 12 }),
        Some(Path {
            bits: 2511,
            len: 12,
        }),
        Some(Path {
            bits: 1487,
            len: 12,
        }),
        Some(Path {
            bits: 3535,
            len: 12,
        }),
        Some(Path { bits: 975, len: 12 }),
        Some(Path {
            bits: 3023,
            len: 12,
        }),
        Some(Path {
            bits: 1999,
            len: 12,
        }),
        Some(Path {
            bits: 4047,
            len: 12,
        }),
        Some(Path { bits: 47, len: 13 }),
        Some(Path {
            bits: 4143,
            len: 13,
        }),
        Some(Path {
            bits: 2095,
            len: 13,
        }),
        Some(Path {
            bits: 6191,
            len: 13,
        }),
        Some(Path {
            bits: 1071,
            len: 13,
        }),
        Some(Path {
            bits: 5167,
            len: 13,
        }),
        Some(Path {
            bits: 3119,
            len: 13,
        }),
        Some(Path {
            bits: 7215,
            len: 13,
        }),
        Some(Path { bits: 559, len: 13 }),
        Some(Path {
            bits: 4655,
            len: 13,
        }),
        Some(Path {
            bits: 2607,
            len: 13,
        }),
        Some(Path {
            bits: 6703,
            len: 13,
        }),
        Some(Path {
            bits: 1583,
            len: 13,
        }),
        Some(Path {
            bits: 5679,
            len: 13,
        }),
        Some(Path {
            bits: 3631,
            len: 13,
        }),
        Some(Path {
            bits: 7727,
            len: 13,
        }),
        Some(Path { bits: 303, len: 13 }),
        Some(Path {
            bits: 4399,
            len: 13,
        }),
        Some(Path {
            bits: 2351,
            len: 13,
        }),
        Some(Path {
            bits: 6447,
            len: 13,
        }),
        Some(Path {
            bits: 1327,
            len: 13,
        }),
        Some(Path {
            bits: 5423,
            len: 13,
        }),
        Some(Path {
            bits: 3375,
            len: 13,
        }),
        Some(Path {
            bits: 7471,
            len: 13,
        }),
        Some(Path { bits: 815, len: 13 }),
        Some(Path {
            bits: 4911,
            len: 13,
        }),
        Some(Path {
            bits: 2863,
            len: 13,
        }),
        Some(Path {
            bits: 6959,
            len: 13,
        }),
        Some(Path {
            bits: 1839,
            len: 13,
        }),
        Some(Path {
            bits: 5935,
            len: 13,
        }),
        Some(Path {
            bits: 3887,
            len: 13,
        }),
        Some(Path {
            bits: 7983,
            len: 13,
        }),
        Some(Path { bits: 175, len: 13 }),
        Some(Path {
            bits: 4271,
            len: 13,
        }),
        Some(Path {
            bits: 2223,
            len: 13,
        }),
        Some(Path {
            bits: 6319,
            len: 13,
        }),
        Some(Path {
            bits: 1199,
            len: 13,
        }),
        Some(Path {
            bits: 5295,
            len: 13,
        }),
        Some(Path {
            bits: 3247,
            len: 13,
        }),
        Some(Path {
            bits: 7343,
            len: 13,
        }),
        Some(Path { bits: 687, len: 13 }),
        Some(Path {
            bits: 4783,
            len: 13,
        }),
        Some(Path {
            bits: 2735,
            len: 13,
        }),
        Some(Path {
            bits: 6831,
            len: 13,
        }),
        Some(Path {
            bits: 1711,
            len: 13,
        }),
        Some(Path {
            bits: 5807,
            len: 13,
        }),
        Some(Path {
            bits: 3759,
            len: 13,
        }),
        Some(Path {
            bits: 7855,
            len: 13,
        }),
        Some(Path { bits: 431, len: 13 }),
        Some(Path {
            bits: 4527,
            len: 13,
        }),
        Some(Path {
            bits: 2479,
            len: 13,
        }),
        Some(Path {
            bits: 6575,
            len: 13,
        }),
        Some(Path {
            bits: 1455,
            len: 13,
        }),
        Some(Path {
            bits: 5551,
            len: 13,
        }),
        Some(Path {
            bits: 3503,
            len: 13,
        }),
        Some(Path {
            bits: 7599,
            len: 13,
        }),
        Some(Path { bits: 943, len: 13 }),
        Some(Path {
            bits: 5039,
            len: 13,
        }),
        Some(Path {
            bits: 2991,
            len: 13,
        }),
        Some(Path {
            bits: 7087,
            len: 13,
        }),
        Some(Path {
            bits: 1967,
            len: 13,
        }),
        Some(Path {
            bits: 6063,
            len: 13,
        }),
        Some(Path {
            bits: 4015,
            len: 13,
        }),
        Some(Path {
            bits: 8111,
            len: 13,
        }),
        Some(Path { bits: 111, len: 13 }),
        Some(Path {
            bits: 4207,
            len: 13,
        }),
        Some(Path {
            bits: 2159,
            len: 13,
        }),
        Some(Path {
            bits: 6255,
            len: 13,
        }),
        Some(Path {
            bits: 1135,
            len: 13,
        }),
        Some(Path {
            bits: 5231,
            len: 13,
        }),
        Some(Path {
            bits: 3183,
            len: 13,
        }),
        Some(Path {
            bits: 7279,
            len: 13,
        }),
        Some(Path { bits: 623, len: 13 }),
        Some(Path {
            bits: 4719,
            len: 13,
        }),
        Some(Path {
            bits: 2671,
            len: 13,
        }),
        Some(Path {
            bits: 6767,
            len: 13,
        }),
        Some(Path {
            bits: 1647,
            len: 13,
        }),
        Some(Path {
            bits: 5743,
            len: 13,
        }),
        Some(Path {
            bits: 3695,
            len: 13,
        }),
        Some(Path {
            bits: 7791,
            len: 13,
        }),
        Some(Path { bits: 367, len: 13 }),
        Some(Path {
            bits: 4463,
            len: 13,
        }),
        Some(Path {
            bits: 2415,
            len: 13,
        }),
        Some(Path {
            bits: 6511,
            len: 13,
        }),
        Some(Path {
            bits: 1391,
            len: 13,
        }),
        Some(Path {
            bits: 5487,
            len: 13,
        }),
        Some(Path {
            bits: 3439,
            len: 13,
        }),
        Some(Path {
            bits: 7535,
            len: 13,
        }),
        Some(Path { bits: 879, len: 13 }),
        Some(Path {
            bits: 4975,
            len: 13,
        }),
        Some(Path {
            bits: 2927,
            len: 13,
        }),
        Some(Path {
            bits: 7023,
            len: 13,
        }),
        Some(Path {
            bits: 1903,
            len: 13,
        }),
        Some(Path {
            bits: 5999,
            len: 13,
        }),
        Some(Path {
            bits: 3951,
            len: 13,
        }),
        Some(Path {
            bits: 8047,
            len: 13,
        }),
        Some(Path { bits: 239, len: 13 }),
        Some(Path {
            bits: 4335,
            len: 13,
        }),
        Some(Path {
            bits: 2287,
            len: 13,
        }),
        Some(Path {
            bits: 6383,
            len: 13,
        }),
        Some(Path {
            bits: 1263,
            len: 13,
        }),
        Some(Path {
            bits: 5359,
            len: 13,
        }),
        Some(Path {
            bits: 3311,
            len: 13,
        }),
        Some(Path {
            bits: 7407,
            len: 13,
        }),
        Some(Path { bits: 751, len: 13 }),
        Some(Path {
            bits: 4847,
            len: 13,
        }),
        Some(Path {
            bits: 2799,
            len: 13,
        }),
        Some(Path {
            bits: 6895,
            len: 13,
        }),
        Some(Path {
            bits: 1775,
            len: 13,
        }),
        Some(Path {
            bits: 5871,
            len: 13,
        }),
        Some(Path {
            bits: 3823,
            len: 13,
        }),
        Some(Path {
            bits: 7919,
            len: 13,
        }),
        Some(Path { bits: 495, len: 13 }),
        Some(Path {
            bits: 4591,
            len: 13,
        }),
        Some(Path {
            bits: 2543,
            len: 13,
        }),
        Some(Path {
            bits: 6639,
            len: 13,
        }),
        Some(Path {
            bits: 1519,
            len: 13,
        }),
        Some(Path {
            bits: 5615,
            len: 13,
        }),
        Some(Path {
            bits: 3567,
            len: 13,
        }),
        Some(Path {
            bits: 7663,
            len: 13,
        }),
        Some(Path {
            bits: 1007,
            len: 13,
        }),
        Some(Path {
            bits: 5103,
            len: 13,
        }),
        Some(Path {
            bits: 3055,
            len: 13,
        }),
        Some(Path {
            bits: 7151,
            len: 13,
        }),
        Some(Path {
            bits: 2031,
            len: 13,
        }),
        Some(Path {
            bits: 6127,
            len: 13,
        }),
        Some(Path {
            bits: 4079,
            len: 13,
        }),
        Some(Path {
            bits: 8175,
            len: 13,
        }),
        Some(Path { bits: 31, len: 5 }),
    ],
    [
        None,
        None,
        None,
        None,
        None,
        Some(Path { bits: 0, len: 3 }),
        Some(Path { bits: 4, len: 3 }),
        Some(Path { bits: 2, len: 4 }),
        Some(Path { bits: 10, len: 4 }),
        Some(Path { bits: 6, len: 4 }),
        Some(Path { bits: 14, len: 4 }),
        Some(Path { bits: 1, len: 5 }),
        Some(Path { bits: 17, len: 5 }),
        Some(Path { bits: 9, len: 5 }),
        Some(Path { bits: 25, len: 5 }),
        Some(Path { bits: 5, len: 5 }),
        Some(Path { bits: 21, len: 5 }),
        Some(Path { bits: 13, len: 5 }),
        Some(Path { bits: 29, len: 5 }),
        Some(Path { bits: 3, len: 6 }),
        Some(Path { bits: 35, len: 6 }),
        Some(Path { bits: 19, len: 6 }),
        Some(Path { bits: 51, len: 6 }),
        Some(Path { bits: 11, len: 7 }),
        Some(Path { bits: 75, len: 7 }),
        Some(Path { bits: 43, len: 7 }),
        Some(Path { bits: 107, len: 7 }),
        Some(Path { bits: 27, len: 7 }),
        Some(Path { bits: 91, len: 7 }),
        Some(Path { bits: 59, len: 7 }),
        Some(Path { bits: 123, len: 7 }),
        Some(Path { bits: 7, len: 9 }),
        Some(Path { bits: 263, len: 9 }),
        Some(Path { bits: 135, len: 9 }),
        Some(Path { bits: 391, len: 9 }),
        Some(Path { bits: 71, len: 9 }),
        Some(Path { bits: 327, len: 9 }),
        Some(Path { bits: 199, len: 9 }),
        Some(Path { bits: 455, len: 9 }),
        Some(Path { bits: 39, len: 9 }),
        Some(Path { bits: 295, len: 9 }),
        Some(Path { bits: 167, len: 9 }),
        Some(Path { bits: 423, len: 9 }),
        Some(Path { bits: 103, len: 9 }),
        Some(Path { bits: 359, len: 9 }),
        Some(Path { bits: 231, len: 9 }),
        Some(Path { bits: 487, len: 9 }),
        Some(Path { bits: 23, len: 9 }),
        Some(Path { bits: 279, len: 9 }),
        Some(Path { bits: 151, len: 9 }),
        Some(Path { bits: 407, len: 9 }),
        Some(Path { bits: 87, len: 9 }),
        Some(Path { bits: 343, len: 9 }),
        Some(Path { bits: 215, len: 9 }),
        Some(Path { bits: 471, len: 9 }),
        Some(Path { bits: 55, len: 9 }),
        Some(Path { bits: 311, len: 9 }),
        Some(Path { bits: 183, len: 9 }),
        Some(Path { bits: 439, len: 9 }),
        Some(Path { bits: 119, len: 9 }),
        Some(Path { bits: 375, len: 9 }),
        Some(Path { bits: 247, len: 9 }),
        Some(Path { bits: 503, len: 9 }),
        Some(Path { bits: 15, len: 12 }),
        Some(Path {
            bits: 2063,
            len: 12,
        }),
        Some(Path {
            bits: 1039,
            len: 12,
        }),
        Some(Path {
            bits: 3087,
            len: 12,
        }),
        Some(Path { bits: 527, len: 12 }),
        Some(Path {
            bits: 2575,
            len: 12,
        }),
        Some(Path {
            bits: 1551,
            len: 12,
        }),
        Some(Path {
            bits: 3599,
            len: 12,
        }),
        Some(Path { bits: 271, len: 12 }),
        Some(Path {
            bits: 2319,
            len: 12,
        }),
        Some(Path {
            bits: 1295,
            len: 12,
        }),
        Some(Path {
            bits: 3343,
            len: 12,
        }),
        Some(Path { bits: 783, len: 12 }),
        Some(Path {
            bits: 2831,
            len: 12,
        }),
        Some(Path {
            bits: 1807,
            len: 12,
        }),
        Some(Path {
            bits: 3855,
            len: 12,
        }),
        Some(Path { bits: 143, len: 12 }),
        Some(Path {
            bits: 2191,
            len: 12,
        }),
        Some(Path {
            bits: 1167,
            len: 12,
        }),
        Some(Path {
            bits: 3215,
            len: 12,
        }),
        Some(Path { bits: 655, len: 12 }),
        Some(Path {
            bits: 2703,
            len: 12,
        }),
        Some(Path {
            bits: 1679,
            len: 12,
        }),
        Some(Path {
            bits: 3727,
            len: 12,
        }),
        Some(Path { bits: 399, len: 12 }),
        Some(Path {
            bits: 2447,
            len: 12,
        }),
        Some(Path {
            bits: 1423,
            len: 12,
        }),
        Some(Path {
            bits: 3471,
            len: 12,
        }),
        Some(Path { bits: 911, len: 12 }),
        Some(Path {
            bits: 2959,
            len: 12,
        }),
        Some(Path {
            bits: 1935,
            len: 12,
        }),
        Some(Path {
            bits: 3983,
            len: 12,
        }),
        Some(Path { bits: 79, len: 12 }),
        Some(Path {
            bits: 2127,
            len: 12,
        }),
        Some(Path {
            bits: 1103,
            len: 12,
        }),
        Some(Path {
            bits: 3151,
            len: 12,
        }),
        Some(Path { bits: 591, len: 12 }),
        Some(Path {
            bits: 2639,
            len: 12,
        }),
        Some(Path {
            bits: 1615,
            len: 12,
        }),
        Some(Path {
            bits: 3663,
            len: 12,
        }),
        Some(Path { bits: 335, len: 12 }),
        Some(Path {
            bits: 2383,
            len: 12,
        }),
        Some(Path {
            bits: 1359,
            len: 12,
        }),
        Some(Path {
            bits: 3407,
            len: 12,
        }),
        Some(Path { bits: 847, len: 12 }),
        Some(Path {
            bits: 2895,
            len: 12,
        }),
        Some(Path {
            bits: 1871,
            len: 12,
        }),
        Some(Path {
            bits: 3919,
            len: 12,
        }),
        Some(Path { bits: 207, len: 12 }),
        Some(Path {
            bits: 2255,
            len: 12,
        }),
        Some(Path {
            bits: 1231,
            len: 12,
        }),
        Some(Path {
            bits: 3279,
            len: 12,
        }),
        Some(Path { bits: 719, len: 12 }),
        Some(Path {
            bits: 2767,
            len: 12,
        }),
        Some(Path {
            bits: 1743,
            len: 12,
        }),
        Some(Path {
            bits: 3791,
            len: 12,
        }),
        Some(Path { bits: 463, len: 12 }),
        Some(Path {
            bits: 2511,
            len: 12,
        }),
        Some(Path {
            bits: 1487,
            len: 12,
        }),
        Some(Path {
            bits: 3535,
            len: 12,
        }),
        Some(Path { bits: 975, len: 12 }),
        Some(Path {
            bits: 3023,
            len: 12,
        }),
        Some(Path {
            bits: 1999,
            len: 12,
        }),
        Some(Path {
            bits: 4047,
            len: 12,
        }),
        Some(Path { bits: 47, len: 13 }),
        Some(Path {
            bits: 4143,
            len: 13,
        }),
        Some(Path {
            bits: 2095,
            len: 13,
        }),
        Some(Path {
            bits: 6191,
            len: 13,
        }),
        Some(Path {
            bits: 1071,
            len: 13,
        }),
        Some(Path {
            bits: 5167,
            len: 13,
        }),
        Some(Path {
            bits: 3119,
            len: 13,
        }),
        Some(Path {
            bits: 7215,
            len: 13,
        }),
        Some(Path { bits: 559, len: 13 }),
        Some(Path {
            bits: 4655,
            len: 13,
        }),
        Some(Path {
            bits: 2607,
            len: 13,
        }),
        Some(Path {
            bits: 6703,
            len: 13,
        }),
        Some(Path {
            bits: 1583,
            len: 13,
        }),
        Some(Path {
            bits: 5679,
            len: 13,
        }),
        Some(Path {
            bits: 3631,
            len: 13,
        }),
        Some(Path {
            bits: 7727,
            len: 13,
        }),
        Some(Path { bits: 303, len: 13 }),
        Some(Path {
            bits: 4399,
            len: 13,
        }),
        Some(Path {
            bits: 2351,
            len: 13,
        }),
        Some(Path {
            bits: 6447,
            len: 13,
        }),
        Some(Path {
            bits: 1327,
            len: 13,
        }),
        Some(Path {
            bits: 5423,
            len: 13,
        }),
        Some(Path {
            bits: 3375,
            len: 13,
        }),
        Some(Path {
            bits: 7471,
            len: 13,
        }),
        Some(Path { bits: 815, len: 13 }),
        Some(Path {
            bits: 4911,
            len: 13,
        }),
        Some(Path {
            bits: 2863,
            len: 13,
        }),
        Some(Path {
            bits: 6959,
            len: 13,
        }),
        Some(Path {
            bits: 1839,
            len: 13,
        }),
        Some(Path {
            bits: 5935,
            len: 13,
        }),
        Some(Path {
            bits: 3887,
            len: 13,
        }),
        Some(Path {
            bits: 7983,
            len: 13,
        }),
        Some(Path { bits: 175, len: 13 }),
        Some(Path {
            bits: 4271,
            len: 13,
        }),
        Some(Path {
            bits: 2223,
            len: 13,
        }),
        Some(Path {
            bits: 6319,
            len: 13,
        }),
        Some(Path {
            bits: 1199,
            len: 13,
        }),
        Some(Path {
            bits: 5295,
            len: 13,
        }),
        Some(Path {
            bits: 3247,
            len: 13,
        }),
        Some(Path {
            bits: 7343,
            len: 13,
        }),
        Some(Path { bits: 687, len: 13 }),
        Some(Path {
            bits: 4783,
            len: 13,
        }),
        Some(Path {
            bits: 2735,
            len: 13,
        }),
        Some(Path {
            bits: 6831,
            len: 13,
        }),
        Some(Path {
            bits: 1711,
            len: 13,
        }),
        Some(Path {
            bits: 5807,
            len: 13,
        }),
        Some(Path {
            bits: 3759,
            len: 13,
        }),
        Some(Path {
            bits: 7855,
            len: 13,
        }),
        Some(Path { bits: 431, len: 13 }),
        Some(Path {
            bits: 4527,
            len: 13,
        }),
        Some(Path {
            bits: 2479,
            len: 13,
        }),
        Some(Path {
            bits: 6575,
            len: 13,
        }),
        Some(Path {
            bits: 1455,
            len: 13,
        }),
        Some(Path {
            bits: 5551,
            len: 13,
        }),
        Some(Path {
            bits: 3503,
            len: 13,
        }),
        Some(Path {
            bits: 7599,
            len: 13,
        }),
        Some(Path { bits: 943, len: 13 }),
        Some(Path {
            bits: 5039,
            len: 13,
        }),
        Some(Path {
            bits: 2991,
            len: 13,
        }),
        Some(Path {
            bits: 7087,
            len: 13,
        }),
        Some(Path {
            bits: 1967,
            len: 13,
        }),
        Some(Path {
            bits: 6063,
            len: 13,
        }),
        Some(Path {
            bits: 4015,
            len: 13,
        }),
        Some(Path {
            bits: 8111,
            len: 13,
        }),
        Some(Path { bits: 111, len: 13 }),
        Some(Path {
            bits: 4207,
            len: 13,
        }),
        Some(Path {
            bits: 2159,
            len: 13,
        }),
        Some(Path {
            bits: 6255,
            len: 13,
        }),
        Some(Path {
            bits: 1135,
            len: 13,
        }),
        Some(Path {
            bits: 5231,
            len: 13,
        }),
        Some(Path {
            bits: 3183,
            len: 13,
        }),
        Some(Path {
            bits: 7279,
            len: 13,
        }),
        Some(Path { bits: 623, len: 13 }),
        Some(Path {
            bits: 4719,
            len: 13,
        }),
        Some(Path {
            bits: 2671,
            len: 13,
        }),
        Some(Path {
            bits: 6767,
            len: 13,
        }),
        Some(Path {
            bits: 1647,
            len: 13,
        }),
        Some(Path {
            bits: 5743,
            len: 13,
        }),
        Some(Path {
            bits: 3695,
            len: 13,
        }),
        Some(Path {
            bits: 7791,
            len: 13,
        }),
        Some(Path { bits: 367, len: 13 }),
        Some(Path {
            bits: 4463,
            len: 13,
        }),
        Some(Path {
            bits: 2415,
            len: 13,
        }),
        Some(Path {
            bits: 6511,
            len: 13,
        }),
        Some(Path {
            bits: 1391,
            len: 13,
        }),
        Some(Path {
            bits: 5487,
            len: 13,
        }),
        Some(Path {
            bits: 3439,
            len: 13,
        }),
        Some(Path {
            bits: 7535,
            len: 13,
        }),
        Some(Path { bits: 879, len: 13 }),
        Some(Path {
            bits: 4975,
            len: 13,
        }),
        Some(Path {
            bits: 2927,
            len: 13,
        }),
        Some(Path {
            bits: 7023,
            len: 13,
        }),
        Some(Path {
            bits: 1903,
            len: 13,
        }),
        Some(Path {
            bits: 5999,
            len: 13,
        }),
        Some(Path {
            bits: 3951,
            len: 13,
        }),
        Some(Path {
            bits: 8047,
            len: 13,
        }),
        Some(Path { bits: 239, len: 13 }),
        Some(Path {
            bits: 4335,
            len: 13,
        }),
        Some(Path {
            bits: 2287,
            len: 13,
        }),
        Some(Path {
            bits: 6383,
            len: 13,
        }),
        Some(Path {
            bits: 1263,
            len: 13,
        }),
        Some(Path {
            bits: 5359,
            len: 13,
        }),
        Some(Path {
            bits: 3311,
            len: 13,
        }),
        Some(Path {
            bits: 7407,
            len: 13,
        }),
        Some(Path { bits: 751, len: 13 }),
        Some(Path {
            bits: 4847,
            len: 13,
        }),
        Some(Path {
            bits: 2799,
            len: 13,
        }),
        Some(Path {
            bits: 6895,
            len: 13,
        }),
        Some(Path {
            bits: 1775,
            len: 13,
        }),
        Some(Path {
            bits: 5871,
            len: 13,
        }),
        Some(Path {
            bits: 3823,
            len: 13,
        }),
        Some(Path {
            bits: 7919,
            len: 13,
        }),
        Some(Path { bits: 495, len: 13 }),
        Some(Path {
            bits: 4591,
            len: 13,
        }),
        Some(Path {
            bits: 2543,
            len: 13,
        }),
        Some(Path {
            bits: 6639,
            len: 13,
        }),
        Some(Path {
            bits: 1519,
            len: 13,
        }),
        Some(Path {
            bits: 5615,
            len: 13,
        }),
        Some(Path {
            bits: 3567,
            len: 13,
        }),
        Some(Path {
            bits: 7663,
            len: 13,
        }),
        Some(Path {
            bits: 1007,
            len: 13,
        }),
        Some(Path {
            bits: 5103,
            len: 13,
        }),
        Some(Path {
            bits: 3055,
            len: 13,
        }),
        Some(Path {
            bits: 7151,
            len: 13,
        }),
        Some(Path {
            bits: 2031,
            len: 13,
        }),
        Some(Path {
            bits: 6127,
            len: 13,
        }),
        Some(Path {
            bits: 4079,
            len: 13,
        }),
        Some(Path {
            bits: 8175,
            len: 13,
        }),
        Some(Path { bits: 31, len: 5 }),
    ],
    [
        None,
        None,
        None,
        None,
        None,
        None,
        Some(Path { bits: 0, len: 2 }),
        Some(Path { bits: 2, len: 4 }),
        Some(Path { bits: 10, len: 4 }),
        Some(Path { bits: 6, len: 4 }),
        Some(Path { bits: 14, len: 4 }),
        Some(Path { bits: 1, len: 5 }),
        Some(Path { bits: 17, len: 5 }),
        Some(Path { bits: 9, len: 5 }),
        Some(Path { bits: 25, len: 5 }),
        Some(Path { bits: 5, len: 5 }),
        Some(Path { bits: 21, len: 5 }),
        Some(Path { bits: 13, len: 5 }),
        Some(Path { bits: 29, len: 5 }),
        Some(Path { bits: 3, len: 6 }),
        Some(Path { bits: 35, len: 6 }),
        Some(Path { bits: 19, len: 6 }),
        Some(Path { bits: 51, len: 6 }),
        Some(Path { bits: 11, len: 7 }),
        Some(Path { bits: 75, len: 7 }),
        Some(Path { bits: 43, len: 7 }),
        Some(Path { bits: 107, len: 7 }),
        Some(Path { bits: 27, len: 7 }),
        Some(Path { bits: 91, len: 7 }),
        Some(Path { bits: 59, len: 7 }),
        Some(Path { bits: 123, len: 7 }),
        Some(Path { bits: 7, len: 9 }),
        Some(Path { bits: 263, len: 9 }),
        Some(Path { bits: 135, len: 9 }),
        Some(Path { bits: 391, len: 9 }),
        Some(Path { bits: 71, len: 9 }),
        Some(Path { bits: 327, len: 9 }),
        Some(Path { bits: 199, len: 9 }),
        Some(Path { bits: 455, len: 9 }),
        Some(Path { bits: 39, len: 9 }),
        Some(Path { bits: 295, len: 9 }),
        Some(Path { bits: 167, len: 9 }),
        Some(Path { bits: 423, len: 9 }),
        Some(Path { bits: 103, len: 9 }),
        Some(Path { bits: 359, len: 9 }),
        Some(Path { bits: 231, len: 9 }),
        Some(Path { bits: 487, len: 9 }),
        Some(Path { bits: 23, len: 9 }),
        Some(Path { bits: 279, len: 9 }),
        Some(Path { bits: 151, len: 9 }),
        Some(Path { bits: 407, len: 9 }),
        Some(Path { bits: 87, len: 9 }),
        Some(Path { bits: 343, len: 9 }),
        Some(Path { bits: 215, len: 9 }),
        Some(Path { bits: 471, len: 9 }),
        Some(Path { bits: 55, len: 9 }),
        Some(Path { bits: 311, len: 9 }),
        Some(Path { bits: 183, len: 9 }),
        Some(Path { bits: 439, len: 9 }),
        Some(Path { bits: 119, len: 9 }),
        Some(Path { bits: 375, len: 9 }),
        Some(Path { bits: 247, len: 9 }),
        Some(Path { bits: 503, len: 9 }),
        Some(Path { bits: 15, len: 12 }),
        Some(Path {
            bits: 2063,
            len: 12,
        }),
        Some(Path {
            bits: 1039,
            len: 12,
        }),
        Some(Path {
            bits: 3087,
            len: 12,
        }),
        Some(Path { bits: 527, len: 12 }),
        Some(Path {
            bits: 2575,
            len: 12,
        }),
        Some(Path {
            bits: 1551,
            len: 12,
        }),
        Some(Path {
            bits: 3599,
            len: 12,
        }),
        Some(Path { bits: 271, len: 12 }),
        Some(Path {
            bits: 2319,
            len: 12,
        }),
        Some(Path {
            bits: 1295,
            len: 12,
        }),
        Some(Path {
            bits: 3343,
            len: 12,
        }),
        Some(Path { bits: 783, len: 12 }),
        Some(Path {
            bits: 2831,
            len: 12,
        }),
        Some(Path {
            bits: 1807,
            len: 12,
        }),
        Some(Path {
            bits: 3855,
            len: 12,
        }),
        Some(Path { bits: 143, len: 12 }),
        Some(Path {
            bits: 2191,
            len: 12,
        }),
        Some(Path {
            bits: 1167,
            len: 12,
        }),
        Some(Path {
            bits: 3215,
            len: 12,
        }),
        Some(Path { bits: 655, len: 12 }),
        Some(Path {
            bits: 2703,
            len: 12,
        }),
        Some(Path {
            bits: 1679,
            len: 12,
        }),
        Some(Path {
            bits: 3727,
            len: 12,
        }),
        Some(Path { bits: 399, len: 12 }),
        Some(Path {
            bits: 2447,
            len: 12,
        }),
        Some(Path {
            bits: 1423,
            len: 12,
        }),
        Some(Path {
            bits: 3471,
            len: 12,
        }),
        Some(Path { bits: 911, len: 12 }),
        Some(Path {
            bits: 2959,
            len: 12,
        }),
        Some(Path {
            bits: 1935,
            len: 12,
        }),
        Some(Path {
            bits: 3983,
            len: 12,
        }),
        Some(Path { bits: 79, len: 12 }),
        Some(Path {
            bits: 2127,
            len: 12,
        }),
        Some(Path {
            bits: 1103,
            len: 12,
        }),
        Some(Path {
            bits: 3151,
            len: 12,
        }),
        Some(Path { bits: 591, len: 12 }),
        Some(Path {
            bits: 2639,
            len: 12,
        }),
        Some(Path {
            bits: 1615,
            len: 12,
        }),
        Some(Path {
            bits: 3663,
            len: 12,
        }),
        Some(Path { bits: 335, len: 12 }),
        Some(Path {
            bits: 2383,
            len: 12,
        }),
        Some(Path {
            bits: 1359,
            len: 12,
        }),
        Some(Path {
            bits: 3407,
            len: 12,
        }),
        Some(Path { bits: 847, len: 12 }),
        Some(Path {
            bits: 2895,
            len: 12,
        }),
        Some(Path {
            bits: 1871,
            len: 12,
        }),
        Some(Path {
            bits: 3919,
            len: 12,
        }),
        Some(Path { bits: 207, len: 12 }),
        Some(Path {
            bits: 2255,
            len: 12,
        }),
        Some(Path {
            bits: 1231,
            len: 12,
        }),
        Some(Path {
            bits: 3279,
            len: 12,
        }),
        Some(Path { bits: 719, len: 12 }),
        Some(Path {
            bits: 2767,
            len: 12,
        }),
        Some(Path {
            bits: 1743,
            len: 12,
        }),
        Some(Path {
            bits: 3791,
            len: 12,
        }),
        Some(Path { bits: 463, len: 12 }),
        Some(Path {
            bits: 2511,
            len: 12,
        }),
        Some(Path {
            bits: 1487,
            len: 12,
        }),
        Some(Path {
            bits: 3535,
            len: 12,
        }),
        Some(Path { bits: 975, len: 12 }),
        Some(Path {
            bits: 3023,
            len: 12,
        }),
        Some(Path {
            bits: 1999,
            len: 12,
        }),
        Some(Path {
            bits: 4047,
            len: 12,
        }),
        Some(Path { bits: 47, len: 13 }),
        Some(Path {
            bits: 4143,
            len: 13,
        }),
        Some(Path {
            bits: 2095,
            len: 13,
        }),
        Some(Path {
            bits: 6191,
            len: 13,
        }),
        Some(Path {
            bits: 1071,
            len: 13,
        }),
        Some(Path {
            bits: 5167,
            len: 13,
        }),
        Some(Path {
            bits: 3119,
            len: 13,
        }),
        Some(Path {
            bits: 7215,
            len: 13,
        }),
        Some(Path { bits: 559, len: 13 }),
        Some(Path {
            bits: 4655,
            len: 13,
        }),
        Some(Path {
            bits: 2607,
            len: 13,
        }),
        Some(Path {
            bits: 6703,
            len: 13,
        }),
        Some(Path {
            bits: 1583,
            len: 13,
        }),
        Some(Path {
            bits: 5679,
            len: 13,
        }),
        Some(Path {
            bits: 3631,
            len: 13,
        }),
        Some(Path {
            bits: 7727,
            len: 13,
        }),
        Some(Path { bits: 303, len: 13 }),
        Some(Path {
            bits: 4399,
            len: 13,
        }),
        Some(Path {
            bits: 2351,
            len: 13,
        }),
        Some(Path {
            bits: 6447,
            len: 13,
        }),
        Some(Path {
            bits: 1327,
            len: 13,
        }),
        Some(Path {
            bits: 5423,
            len: 13,
        }),
        Some(Path {
            bits: 3375,
            len: 13,
        }),
        Some(Path {
            bits: 7471,
            len: 13,
        }),
        Some(Path { bits: 815, len: 13 }),
        Some(Path {
            bits: 4911,
            len: 13,
        }),
        Some(Path {
            bits: 2863,
            len: 13,
        }),
        Some(Path {
            bits: 6959,
            len: 13,
        }),
        Some(Path {
            bits: 1839,
            len: 13,
        }),
        Some(Path {
            bits: 5935,
            len: 13,
        }),
        Some(Path {
            bits: 3887,
            len: 13,
        }),
        Some(Path {
            bits: 7983,
            len: 13,
        }),
        Some(Path { bits: 175, len: 13 }),
        Some(Path {
            bits: 4271,
            len: 13,
        }),
        Some(Path {
            bits: 2223,
            len: 13,
        }),
        Some(Path {
            bits: 6319,
            len: 13,
        }),
        Some(Path {
            bits: 1199,
            len: 13,
        }),
        Some(Path {
            bits: 5295,
            len: 13,
        }),
        Some(Path {
            bits: 3247,
            len: 13,
        }),
        Some(Path {
            bits: 7343,
            len: 13,
        }),
        Some(Path { bits: 687, len: 13 }),
        Some(Path {
            bits: 4783,
            len: 13,
        }),
        Some(Path {
            bits: 2735,
            len: 13,
        }),
        Some(Path {
            bits: 6831,
            len: 13,
        }),
        Some(Path {
            bits: 1711,
            len: 13,
        }),
        Some(Path {
            bits: 5807,
            len: 13,
        }),
        Some(Path {
            bits: 3759,
            len: 13,
        }),
        Some(Path {
            bits: 7855,
            len: 13,
        }),
        Some(Path { bits: 431, len: 13 }),
        Some(Path {
            bits: 4527,
            len: 13,
        }),
        Some(Path {
            bits: 2479,
            len: 13,
        }),
        Some(Path {
            bits: 6575,
            len: 13,
        }),
        Some(Path {
            bits: 1455,
            len: 13,
        }),
        Some(Path {
            bits: 5551,
            len: 13,
        }),
        Some(Path {
            bits: 3503,
            len: 13,
        }),
        Some(Path {
            bits: 7599,
            len: 13,
        }),
        Some(Path { bits: 943, len: 13 }),
        Some(Path {
            bits: 5039,
            len: 13,
        }),
        Some(Path {
            bits: 2991,
            len: 13,
        }),
        Some(Path {
            bits: 7087,
            len: 13,
        }),
        Some(Path {
            bits: 1967,
            len: 13,
        }),
        Some(Path {
            bits: 6063,
            len: 13,
        }),
        Some(Path {
            bits: 4015,
            len: 13,
        }),
        Some(Path {
            bits: 8111,
            len: 13,
        }),
        Some(Path { bits: 111, len: 13 }),
        Some(Path {
            bits: 4207,
            len: 13,
        }),
        Some(Path {
            bits: 2159,
            len: 13,
        }),
        Some(Path {
            bits: 6255,
            len: 13,
        }),
        Some(Path {
            bits: 1135,
            len: 13,
        }),
        Some(Path {
            bits: 5231,
            len: 13,
        }),
        Some(Path {
            bits: 3183,
            len: 13,
        }),
        Some(Path {
            bits: 7279,
            len: 13,
        }),
        Some(Path { bits: 623, len: 13 }),
        Some(Path {
            bits: 4719,
            len: 13,
        }),
        Some(Path {
            bits: 2671,
            len: 13,
        }),
        Some(Path {
            bits: 6767,
            len: 13,
        }),
        Some(Path {
            bits: 1647,
            len: 13,
        }),
        Some(Path {
            bits: 5743,
            len: 13,
        }),
        Some(Path {
            bits: 3695,
            len: 13,
        }),
        Some(Path {
            bits: 7791,
            len: 13,
        }),
        Some(Path { bits: 367, len: 13 }),
        Some(Path {
            bits: 4463,
            len: 13,
        }),
        Some(Path {
            bits: 2415,
            len: 13,
        }),
        Some(Path {
            bits: 6511,
            len: 13,
        }),
        Some(Path {
            bits: 1391,
            len: 13,
        }),
        Some(Path {
            bits: 5487,
            len: 13,
        }),
        Some(Path {
            bits: 3439,
            len: 13,
        }),
        Some(Path {
            bits: 7535,
            len: 13,
        }),
        Some(Path { bits: 879, len: 13 }),
        Some(Path {
            bits: 4975,
            len: 13,
        }),
        Some(Path {
            bits: 2927,
            len: 13,
        }),
        Some(Path {
            bits: 7023,
            len: 13,
        }),
        Some(Path {
            bits: 1903,
            len: 13,
        }),
        Some(Path {
            bits: 5999,
            len: 13,
        }),
        Some(Path {
            bits: 3951,
            len: 13,
        }),
        Some(Path {
            bits: 8047,
            len: 13,
        }),
        Some(Path { bits: 239, len: 13 }),
        Some(Path {
            bits: 4335,
            len: 13,
        }),
        Some(Path {
            bits: 2287,
            len: 13,
        }),
        Some(Path {
            bits: 6383,
            len: 13,
        }),
        Some(Path {
            bits: 1263,
            len: 13,
        }),
        Some(Path {
            bits: 5359,
            len: 13,
        }),
        Some(Path {
            bits: 3311,
            len: 13,
        }),
        Some(Path {
            bits: 7407,
            len: 13,
        }),
        Some(Path { bits: 751, len: 13 }),
        Some(Path {
            bits: 4847,
            len: 13,
        }),
        Some(Path {
            bits: 2799,
            len: 13,
        }),
        Some(Path {
            bits: 6895,
            len: 13,
        }),
        Some(Path {
            bits: 1775,
            len: 13,
        }),
        Some(Path {
            bits: 5871,
            len: 13,
        }),
        Some(Path {
            bits: 3823,
            len: 13,
        }),
        Some(Path {
            bits: 7919,
            len: 13,
        }),
        Some(Path { bits: 495, len: 13 }),
        Some(Path {
            bits: 4591,
            len: 13,
        }),
        Some(Path {
            bits: 2543,
            len: 13,
        }),
        Some(Path {
            bits: 6639,
            len: 13,
        }),
        Some(Path {
            bits: 1519,
            len: 13,
        }),
        Some(Path {
            bits: 5615,
            len: 13,
        }),
        Some(Path {
            bits: 3567,
            len: 13,
        }),
        Some(Path {
            bits: 7663,
            len: 13,
        }),
        Some(Path {
            bits: 1007,
            len: 13,
        }),
        Some(Path {
            bits: 5103,
            len: 13,
        }),
        Some(Path {
            bits: 3055,
            len: 13,
        }),
        Some(Path {
            bits: 7151,
            len: 13,
        }),
        Some(Path {
            bits: 2031,
            len: 13,
        }),
        Some(Path {
            bits: 6127,
            len: 13,
        }),
        Some(Path {
            bits: 4079,
            len: 13,
        }),
        Some(Path {
            bits: 8175,
            len: 13,
        }),
        Some(Path { bits: 31, len: 5 }),
    ],
    [
        None,
        None,
        None,
        None,
        None,
        None,
        None,
        Some(Path { bits: 0, len: 3 }),
        Some(Path { bits: 4, len: 3 }),
        Some(Path { bits: 2, len: 3 }),
        Some(Path { bits: 6, len: 3 }),
        Some(Path { bits: 1, len: 5 }),
        Some(Path { bits: 17, len: 5 }),
        Some(Path { bits: 9, len: 5 }),
        Some(Path { bits: 25, len: 5 }),
        Some(Path { bits: 5, len: 5 }),
        Some(Path { bits: 21, len: 5 }),
        Some(Path { bits: 13, len: 5 }),
        Some(Path { bits: 29, len: 5 }),
        Some(Path { bits: 3, len: 6 }),
        Some(Path { bits: 35, len: 6 }),
        Some(Path { bits: 19, len: 6 }),
        Some(Path { bits: 51, len: 6 }),
        Some(Path { bits: 11, len: 7 }),
        Some(Path { bits: 75, len: 7 }),
        Some(Path { bits: 43, len: 7 }),
        Some(Path { bits: 107, len: 7 }),
        Some(Path { bits: 27, len: 7 }),
        Some(Path { bits: 91, len: 7 }),
        Some(Path { bits: 59, len: 7 }),
        Some(Path { bits: 123, len: 7 }),
        Some(Path { bits: 7, len: 9 }),
        Some(Path { bits: 263, len: 9 }),
        Some(Path { bits: 135, len: 9 }),
        Some(Path { bits: 391, len: 9 }),
        Some(Path { bits: 71, len: 9 }),
        Some(Path { bits: 327, len: 9 }),
        Some(Path { bits: 199, len: 9 }),
        Some(Path { bits: 455, len: 9 }),
        Some(Path { bits: 39, len: 9 }),
        Some(Path { bits: 295, len: 9 }),
        Some(Path { bits: 167, len: 9 }),
        Some(Path { bits: 423, len: 9 }),
        Some(Path { bits: 103, len: 9 }),
        Some(Path { bits: 359, len: 9 }),
        Some(Path { bits: 231, len: 9 }),
        Some(Path { bits: 487, len: 9 }),
        Some(Path { bits: 23, len: 9 }),
        Some(Path { bits: 279, len: 9 }),
        Some(Path { bits: 151, len: 9 }),
        Some(Path { bits: 407, len: 9 }),
        Some(Path { bits: 87, len: 9 }),
        Some(Path { bits: 343, len: 9 }),
        Some(Path { bits: 215, len: 9 }),
        Some(Path { bits: 471, len: 9 }),
        Some(Path { bits: 55, len: 9 }),
        Some(Path { bits: 311, len: 9 }),
        Some(Path { bits: 183, len: 9 }),
        Some(Path { bits: 439, len: 9 }),
        Some(Path { bits: 119, len: 9 }),
        Some(Path { bits: 375, len: 9 }),
        Some(Path { bits: 247, len: 9 }),
        Some(Path { bits: 503, len: 9 }),
        Some(Path { bits: 15, len: 12 }),
        Some(Path {
            bits: 2063,
            len: 12,
        }),
        Some(Path {
            bits: 1039,
            len: 12,
        }),
        Some(Path {
            bits: 3087,
            len: 12,
        }),
        Some(Path { bits: 527, len: 12 }),
        Some(Path {
            bits: 2575,
            len: 12,
        }),
        Some(Path {
            bits: 1551,
            len: 12,
        }),
        Some(Path {
            bits: 3599,
            len: 12,
        }),
        Some(Path { bits: 271, len: 12 }),
        Some(Path {
            bits: 2319,
            len: 12,
        }),
        Some(Path {
            bits: 1295,
            len: 12,
        }),
        Some(Path {
            bits: 3343,
            len: 12,
        }),
        Some(Path { bits: 783, len: 12 }),
        Some(Path {
            bits: 2831,
            len: 12,
        }),
        Some(Path {
            bits: 1807,
            len: 12,
        }),
        Some(Path {
            bits: 3855,
            len: 12,
        }),
        Some(Path { bits: 143, len: 12 }),
        Some(Path {
            bits: 2191,
            len: 12,
        }),
        Some(Path {
            bits: 1167,
            len: 12,
        }),
        Some(Path {
            bits: 3215,
            len: 12,
        }),
        Some(Path { bits: 655, len: 12 }),
        Some(Path {
            bits: 2703,
            len: 12,
        }),
        Some(Path {
            bits: 1679,
            len: 12,
        }),
        Some(Path {
            bits: 3727,
            len: 12,
        }),
        Some(Path { bits: 399, len: 12 }),
        Some(Path {
            bits: 2447,
            len: 12,
        }),
        Some(Path {
            bits: 1423,
            len: 12,
        }),
        Some(Path {
            bits: 3471,
            len: 12,
        }),
        Some(Path { bits: 911, len: 12 }),
        Some(Path {
            bits: 2959,
            len: 12,
        }),
        Some(Path {
            bits: 1935,
            len: 12,
        }),
        Some(Path {
            bits: 3983,
            len: 12,
        }),
        Some(Path { bits: 79, len: 12 }),
        Some(Path {
            bits: 2127,
            len: 12,
        }),
        Some(Path {
            bits: 1103,
            len: 12,
        }),
        Some(Path {
            bits: 3151,
            len: 12,
        }),
        Some(Path { bits: 591, len: 12 }),
        Some(Path {
            bits: 2639,
            len: 12,
        }),
        Some(Path {
            bits: 1615,
            len: 12,
        }),
        Some(Path {
            bits: 3663,
            len: 12,
        }),
        Some(Path { bits: 335, len: 12 }),
        Some(Path {
            bits: 2383,
            len: 12,
        }),
        Some(Path {
            bits: 1359,
            len: 12,
        }),
        Some(Path {
            bits: 3407,
            len: 12,
        }),
        Some(Path { bits: 847, len: 12 }),
        Some(Path {
            bits: 2895,
            len: 12,
        }),
        Some(Path {
            bits: 1871,
            len: 12,
        }),
        Some(Path {
            bits: 3919,
            len: 12,
        }),
        Some(Path { bits: 207, len: 12 }),
        Some(Path {
            bits: 2255,
            len: 12,
        }),
        Some(Path {
            bits: 1231,
            len: 12,
        }),
        Some(Path {
            bits: 3279,
            len: 12,
        }),
        Some(Path { bits: 719, len: 12 }),
        Some(Path {
            bits: 2767,
            len: 12,
        }),
        Some(Path {
            bits: 1743,
            len: 12,
        }),
        Some(Path {
            bits: 3791,
            len: 12,
        }),
        Some(Path { bits: 463, len: 12 }),
        Some(Path {
            bits: 2511,
            len: 12,
        }),
        Some(Path {
            bits: 1487,
            len: 12,
        }),
        Some(Path {
            bits: 3535,
            len: 12,
        }),
        Some(Path { bits: 975, len: 12 }),
        Some(Path {
            bits: 3023,
            len: 12,
        }),
        Some(Path {
            bits: 1999,
            len: 12,
        }),
        Some(Path {
            bits: 4047,
            len: 12,
        }),
        Some(Path { bits: 47, len: 13 }),
        Some(Path {
            bits: 4143,
            len: 13,
        }),
        Some(Path {
            bits: 2095,
            len: 13,
        }),
        Some(Path {
            bits: 6191,
            len: 13,
        }),
        Some(Path {
            bits: 1071,
            len: 13,
        }),
        Some(Path {
            bits: 5167,
            len: 13,
        }),
        Some(Path {
            bits: 3119,
            len: 13,
        }),
        Some(Path {
            bits: 7215,
            len: 13,
        }),
        Some(Path { bits: 559, len: 13 }),
        Some(Path {
            bits: 4655,
            len: 13,
        }),
        Some(Path {
            bits: 2607,
            len: 13,
        }),
        Some(Path {
            bits: 6703,
            len: 13,
        }),
        Some(Path {
            bits: 1583,
            len: 13,
        }),
        Some(Path {
            bits: 5679,
            len: 13,
        }),
        Some(Path {
            bits: 3631,
            len: 13,
        }),
        Some(Path {
            bits: 7727,
            len: 13,
        }),
        Some(Path { bits: 303, len: 13 }),
        Some(Path {
            bits: 4399,
            len: 13,
        }),
        Some(Path {
            bits: 2351,
            len: 13,
        }),
        Some(Path {
            bits: 6447,
            len: 13,
        }),
        Some(Path {
            bits: 1327,
            len: 13,
        }),
        Some(Path {
            bits: 5423,
            len: 13,
        }),
        Some(Path {
            bits: 3375,
            len: 13,
        }),
        Some(Path {
            bits: 7471,
            len: 13,
        }),
        Some(Path { bits: 815, len: 13 }),
        Some(Path {
            bits: 4911,
            len: 13,
        }),
        Some(Path {
            bits: 2863,
            len: 13,
        }),
        Some(Path {
            bits: 6959,
            len: 13,
        }),
        Some(Path {
            bits: 1839,
            len: 13,
        }),
        Some(Path {
            bits: 5935,
            len: 13,
        }),
        Some(Path {
            bits: 3887,
            len: 13,
        }),
        Some(Path {
            bits: 7983,
            len: 13,
        }),
        Some(Path { bits: 175, len: 13 }),
        Some(Path {
            bits: 4271,
            len: 13,
        }),
        Some(Path {
            bits: 2223,
            len: 13,
        }),
        Some(Path {
            bits: 6319,
            len: 13,
        }),
        Some(Path {
            bits: 1199,
            len: 13,
        }),
        Some(Path {
            bits: 5295,
            len: 13,
        }),
        Some(Path {
            bits: 3247,
            len: 13,
        }),
        Some(Path {
            bits: 7343,
            len: 13,
        }),
        Some(Path { bits: 687, len: 13 }),
        Some(Path {
            bits: 4783,
            len: 13,
        }),
        Some(Path {
            bits: 2735,
            len: 13,
        }),
        Some(Path {
            bits: 6831,
            len: 13,
        }),
        Some(Path {
            bits: 1711,
            len: 13,
        }),
        Some(Path {
            bits: 5807,
            len: 13,
        }),
        Some(Path {
            bits: 3759,
            len: 13,
        }),
        Some(Path {
            bits: 7855,
            len: 13,
        }),
        Some(Path { bits: 431, len: 13 }),
        Some(Path {
            bits: 4527,
            len: 13,
        }),
        Some(Path {
            bits: 2479,
            len: 13,
        }),
        Some(Path {
            bits: 6575,
            len: 13,
        }),
        Some(Path {
            bits: 1455,
            len: 13,
        }),
        Some(Path {
            bits: 5551,
            len: 13,
        }),
        Some(Path {
            bits: 3503,
            len: 13,
        }),
        Some(Path {
            bits: 7599,
            len: 13,
        }),
        Some(Path { bits: 943, len: 13 }),
        Some(Path {
            bits: 5039,
            len: 13,
        }),
        Some(Path {
            bits: 2991,
            len: 13,
        }),
        Some(Path {
            bits: 7087,
            len: 13,
        }),
        Some(Path {
            bits: 1967,
            len: 13,
        }),
        Some(Path {
            bits: 6063,
            len: 13,
        }),
        Some(Path {
            bits: 4015,
            len: 13,
        }),
        Some(Path {
            bits: 8111,
            len: 13,
        }),
        Some(Path { bits: 111, len: 13 }),
        Some(Path {
            bits: 4207,
            len: 13,
        }),
        Some(Path {
            bits: 2159,
            len: 13,
        }),
        Some(Path {
            bits: 6255,
            len: 13,
        }),
        Some(Path {
            bits: 1135,
            len: 13,
        }),
        Some(Path {
            bits: 5231,
            len: 13,
        }),
        Some(Path {
            bits: 3183,
            len: 13,
        }),
        Some(Path {
            bits: 7279,
            len: 13,
        }),
        Some(Path { bits: 623, len: 13 }),
        Some(Path {
            bits: 4719,
            len: 13,
        }),
        Some(Path {
            bits: 2671,
            len: 13,
        }),
        Some(Path {
            bits: 6767,
            len: 13,
        }),
        Some(Path {
            bits: 1647,
            len: 13,
        }),
        Some(Path {
            bits: 5743,
            len: 13,
        }),
        Some(Path {
            bits: 3695,
            len: 13,
        }),
        Some(Path {
            bits: 7791,
            len: 13,
        }),
        Some(Path { bits: 367, len: 13 }),
        Some(Path {
            bits: 4463,
            len: 13,
        }),
        Some(Path {
            bits: 2415,
            len: 13,
        }),
        Some(Path {
            bits: 6511,
            len: 13,
        }),
        Some(Path {
            bits: 1391,
            len: 13,
        }),
        Some(Path {
            bits: 5487,
            len: 13,
        }),
        Some(Path {
            bits: 3439,
            len: 13,
        }),
        Some(Path {
            bits: 7535,
            len: 13,
        }),
        Some(Path { bits: 879, len: 13 }),
        Some(Path {
            bits: 4975,
            len: 13,
        }),
        Some(Path {
            bits: 2927,
            len: 13,
        }),
        Some(Path {
            bits: 7023,
            len: 13,
        }),
        Some(Path {
            bits: 1903,
            len: 13,
        }),
        Some(Path {
            bits: 5999,
            len: 13,
        }),
        Some(Path {
            bits: 3951,
            len: 13,
        }),
        Some(Path {
            bits: 8047,
            len: 13,
        }),
        Some(Path { bits: 239, len: 13 }),
        Some(Path {
            bits: 4335,
            len: 13,
        }),
        Some(Path {
            bits: 2287,
            len: 13,
        }),
        Some(Path {
            bits: 6383,
            len: 13,
        }),
        Some(Path {
            bits: 1263,
            len: 13,
        }),
        Some(Path {
            bits: 5359,
            len: 13,
        }),
        Some(Path {
            bits: 3311,
            len: 13,
        }),
        Some(Path {
            bits: 7407,
            len: 13,
        }),
        Some(Path { bits: 751, len: 13 }),
        Some(Path {
            bits: 4847,
            len: 13,
        }),
        Some(Path {
            bits: 2799,
            len: 13,
        }),
        Some(Path {
            bits: 6895,
            len: 13,
        }),
        Some(Path {
            bits: 1775,
            len: 13,
        }),
        Some(Path {
            bits: 5871,
            len: 13,
        }),
        Some(Path {
            bits: 3823,
            len: 13,
        }),
        Some(Path {
            bits: 7919,
            len: 13,
        }),
        Some(Path { bits: 495, len: 13 }),
        Some(Path {
            bits: 4591,
            len: 13,
        }),
        Some(Path {
            bits: 2543,
            len: 13,
        }),
        Some(Path {
            bits: 6639,
            len: 13,
        }),
        Some(Path {
            bits: 1519,
            len: 13,
        }),
        Some(Path {
            bits: 5615,
            len: 13,
        }),
        Some(Path {
            bits: 3567,
            len: 13,
        }),
        Some(Path {
            bits: 7663,
            len: 13,
        }),
        Some(Path {
            bits: 1007,
            len: 13,
        }),
        Some(Path {
            bits: 5103,
            len: 13,
        }),
        Some(Path {
            bits: 3055,
            len: 13,
        }),
        Some(Path {
            bits: 7151,
            len: 13,
        }),
        Some(Path {
            bits: 2031,
            len: 13,
        }),
        Some(Path {
            bits: 6127,
            len: 13,
        }),
        Some(Path {
            bits: 4079,
            len: 13,
        }),
        Some(Path {
            bits: 8175,
            len: 13,
        }),
        Some(Path { bits: 31, len: 5 }),
    ],
];
