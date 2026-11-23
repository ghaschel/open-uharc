//! Value-owned ALZ models with explicit arithmetic widths and independent state.

#[derive(Copy, Clone)]
pub struct ResidualRing {
    pub ring: [[u32; 256]; 6],
    pub total: [u32; 6],
    pub idx: u32,
    pub line: u32,
}

#[derive(Copy, Clone)]
pub struct CandidateArena {
    pub dr: [u32; 128],
    pub cost: [u32; 125],
    pub r#ref: u32,
    pub b8: u32,
    pub line: u32,
}

#[derive(Copy, Clone)]
pub struct MultimediaLearner {
    pub w: [i32; 5],
    pub acc: [u32; 11],
    pub hist: [u32; 5],
    pub v: u32,
    pub delta: i32,
    pub counter: u32,
    pub prev_dot: u32,
    pub prev_dot_full: i32,
}

#[derive(Copy, Clone)]
pub struct AlzMode {
    pub method_class: i32,
    pub dict_size: u32,
    pub dict_mask: u32,
    pub rebuild_period: u32,
}
