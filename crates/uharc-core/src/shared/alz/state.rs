//! ALZ history and multimedia predictor state owned by one codec.
#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub struct AlzState {
    pub last_byte: u8,
    pub prev_byte: u8,
    pub prev_delta: u8,
    pub match_flag_byte: u8,
    pub literal_mode: u8,
    pub repeat_run: u32,
    pub output_pos: u32,
    pub window_pos: u32,
    pub rolling_history: u32,
    pub last_match_tail: u8,
    pub range_model_epoch: u32,
    pub escape_selector: u8,
    pub escape_changed: i32,
    pub escape_model_flag: u8,
    pub escape_literal_bias: u8,
    pub side_primary: u32,
    pub side_secondary: u32,
    pub side_bias: u8,
    pub side_dir: u8,
    pub bm_side_active: i32,
    pub side_mod_count: u32,
    pub slot_hash: [u32; 16],
    pub slot_hash74: [u32; 16],
    pub slot_hash78: [u32; 16],
    pub slot_dir: [u8; 16],
    pub mm_hist: [[i32; 5]; 10],
    pub mm_coef: [[i32; 5]; 10],
    pub mm_last: [i32; 10],
    pub mm_delta: [i32; 10],
    pub mm_acc: [[i32; 11]; 10],
    pub mm_cost5c: [i32; 10],
    pub mm_cost60: [i32; 10],
    pub mm_cost64: [i32; 10],
    pub mm_cost68: [i32; 10],
    pub mm_counter: [u32; 10],
    pub mm_global: i32,
    pub mm_global2: i32,
    pub mm_prev_score: i32,
    pub mm_out_count: u32,
    pub cand_acc: [i32; 124],
    pub delta_ring: [i32; 128],
    pub cand_score: [i32; 6],
    pub cand_best0: i32,
    pub cand_best1: i32,
    pub cand_best2: i32,
    pub cand_cur: i32,
    pub cand_prev: i32,
    pub res_bank: [[i32; 257]; 6],
    pub s3_counter: [i32; 8],
    pub s3_pred_tab: [u8; 8],
    pub s3_streak: i32,
    pub s3_idx: u8,
    pub s3_active: u8,
    pub s3_dir_saved: u8,
    pub recent_distance: [u32; 12],
}
impl Default for AlzState {
    fn default() -> Self {
        Self {
            last_byte: 0,
            prev_byte: 0,
            prev_delta: 0,
            match_flag_byte: 0,
            literal_mode: 0,
            repeat_run: 0,
            output_pos: 0,
            window_pos: 0,
            rolling_history: 0,
            last_match_tail: 0,
            range_model_epoch: 0,
            escape_selector: 0,
            escape_changed: 0,
            escape_model_flag: 0,
            escape_literal_bias: 0,
            side_primary: 1,
            side_secondary: 0,
            side_bias: 0,
            side_dir: 0,
            bm_side_active: 0,
            side_mod_count: 0,
            slot_hash: [u32::MAX; 16],
            slot_hash74: [0; 16],
            slot_hash78: [0; 16],
            slot_dir: [0; 16],
            mm_hist: [[0; 5]; 10],
            mm_coef: [[0; 5]; 10],
            mm_last: [0; 10],
            mm_delta: [0; 10],
            mm_acc: [[0; 11]; 10],
            mm_cost5c: [0; 10],
            mm_cost60: [0; 10],
            mm_cost64: [0; 10],
            mm_cost68: [0; 10],
            mm_counter: [0; 10],
            mm_global: 0,
            mm_global2: 0,
            mm_prev_score: 0,
            mm_out_count: 0,
            cand_acc: [0; 124],
            delta_ring: [0; 128],
            cand_score: [0; 6],
            cand_best0: 0,
            cand_best1: 0,
            cand_best2: 0,
            cand_cur: 0,
            cand_prev: 0,
            res_bank: [[0; 257]; 6],
            s3_counter: [0; 8],
            s3_pred_tab: [0; 8],
            s3_streak: 0,
            s3_idx: 0,
            s3_active: 0,
            s3_dir_saved: 0,
            recent_distance: [0; 12],
        }
    }
}
impl AlzState {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        *self = Self::default();
    }
    pub fn remember_distance(&mut self, distance: u32) {
        if distance == 0 {
            return;
        }
        self.recent_distance.copy_within(0..11, 1);
        self.recent_distance[0] = distance;
    }
    pub fn recall_distance(&mut self, slot: usize) -> u32 {
        let slot = slot.min(11);
        let distance = self.recent_distance[slot].max(1);
        self.recent_distance.copy_within(0..slot, 1);
        self.recent_distance[0] = distance;
        distance
    }
}
