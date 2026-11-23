//! Model transitions are pinned to original reference vectors, not candidate output.
use std::{cell::Cell, rc::Rc};
use uharc_core::{
    error::CodecError,
    shared::alz::{
        arena_c4::LiteralArena, arena2d::DeltaArena, state::AlzState, storage::ArenaStorage,
    },
};

#[test]
fn distance_recency_reset_and_instance_isolation() {
    let mut state = AlzState::new();
    let other = AlzState::new();
    assert_eq!(state.recall_distance(99), 1);
    for distance in 1..=14 {
        state.remember_distance(distance);
    }
    state.remember_distance(0);
    assert_eq!(state.recall_distance(2), 12);
    assert_eq!(&state.recent_distance[..4], &[12, 14, 13, 11]);
    state.mm_hist[3][2] = -7;
    state.slot_hash[8] = 123;
    state.reset();
    assert_eq!(state, other);
    assert_eq!(state.recall_distance(11), 1);
}

#[test]
fn delta_arena_matches_original_score_and_rescale_vectors() {
    let mut arena = DeltaArena::new(32);
    for line in include_str!("../../../tests/fixtures/rust-native/alz/arena2d-score.tsv").lines() {
        let values: Vec<u32> = line
            .split_whitespace()
            .map(|s| s.parse().unwrap())
            .collect();
        assert_eq!(arena.score(values[0], values[1]), (values[2], values[3]));
    }
    arena.reset(32);
    for line in include_str!("../../../tests/fixtures/rust-native/alz/arena2d-total.tsv").lines() {
        let values: Vec<u32> = line
            .split_whitespace()
            .map(|s| s.parse().unwrap())
            .collect();
        assert_eq!(arena.score(values[0], values[1]).1, values[2]);
    }
    arena.reset(32);
    assert_eq!(arena.score(u32::MAX, 0x1ff), (16384, 1));
    assert_eq!(arena.frequency(511, 255), 32);
    assert_eq!(arena.frequency(0, 255), 0);
    assert_eq!(arena.score(511, 255), (8065, 65));
}

#[test]
fn delta_master_decay_and_budget_are_instance_local() {
    let mut a = DeltaArena::new(32);
    let b = DeltaArena::new(32);
    a.aging_on = 1;
    a.aging[0] = 0;
    assert!(a.learn_master(0, 7));
    assert_eq!(
        (a.freq[7], a.total[0], a.mtot[0], a.aging[0]),
        (16, 16, 17, 8448)
    );
    assert_eq!(b.frequency(0, 7), 0);
    a.reset(16);
    assert_eq!(a.score(0, 7), (16384, 1));
    assert_eq!(a.frequency(0, 7), 16);
    assert_eq!(a.aging_on, 0);
}

#[test]
fn literal_arena_predicts_before_learning_and_resets_seeds() {
    let mut a = LiteralArena::new().unwrap();
    let b = LiteralArena::new().unwrap();
    assert_eq!(a.score(0, 7, None), Ok(37440));
    a.mark_special();
    assert_eq!(a.event(0, 7, None), Ok(37440));
    assert_eq!(a.stats().cold, 1);
    assert_eq!(a.stats().special_seeds, 1);
    assert_eq!(a.score(0, 7, None), Ok(4785));
    assert_eq!(b.score(0, 7, None), Ok(37440));
    for _ in 0..600 {
        a.event(0, 7, None).unwrap();
    }
    assert!(a.stats().commits > 0);
    a.reset();
    assert_eq!(a.event(0, 7, None), Ok(37440));
    assert_eq!(a.stats().special_seeds, 0);
    assert!(a.event(1025, 7, None).is_err());
    assert_eq!(a.stats().cold, 1);
}

#[test]
fn arena_indices_survive_growth_and_reject_out_of_range() {
    let mut storage = ArenaStorage::new();
    storage.try_grow_to(1, || Ok(7u32)).unwrap();
    storage.try_grow_to(257, || Ok(9u32)).unwrap();
    assert_eq!(storage.get(0), Some(&7));
    assert_eq!(storage.get(256), Some(&9));
    assert_eq!(storage.get(257), None);
    assert_eq!(
        storage.try_grow_to(usize::MAX, || Ok(0)),
        Err(CodecError::AllocationFailed)
    );
    assert_eq!(storage.get(0), Some(&7));
    assert_eq!(storage.len(), 257);
}

#[test]
fn partially_initialized_arena_is_dropped_without_losing_prior_models() {
    struct Model(Rc<Cell<usize>>);
    impl Drop for Model {
        fn drop(&mut self) {
            self.0.set(self.0.get() + 1);
        }
    }
    let dropped = Rc::new(Cell::new(0));
    let mut storage = ArenaStorage::new();
    storage
        .try_grow_to(1, || Ok(Model(dropped.clone())))
        .unwrap();
    let mut calls = 0;
    assert_eq!(
        storage.try_grow_to(4, || {
            calls += 1;
            if calls == 2 {
                Err(CodecError::AllocationFailed)
            } else {
                Ok(Model(dropped.clone()))
            }
        }),
        Err(CodecError::AllocationFailed)
    );
    assert_eq!(storage.len(), 1);
    assert_eq!(dropped.get(), 1);
    storage
        .try_grow_to(2, || Ok(Model(dropped.clone())))
        .unwrap();
    drop(storage);
    assert_eq!(dropped.get(), 3);
}

#[test]
fn literal_learning_matches_frozen_reference_across_escapes_and_commits() {
    let mut arena = LiteralArena::new().unwrap();
    for (index, line) in include_str!("../../../tests/fixtures/rust-native/alz/literal-events.tsv")
        .lines()
        .enumerate()
    {
        let v: Vec<u32> = line
            .split_whitespace()
            .map(|s| s.parse().unwrap())
            .collect();
        if v[4] != 0 {
            arena.mark_special();
        }
        let escape = (v[2] != 0).then_some(v[3] as u8);
        let before = arena.stats();
        assert_eq!(
            arena.score(v[0] as usize, v[1] as u8, escape),
            Ok(v[5]),
            "prediction {index}"
        );
        assert_eq!(arena.stats(), before, "prediction mutated state at {index}");
        assert_eq!(
            arena.event(v[0] as usize, v[1] as u8, escape),
            Ok(v[5]),
            "event {index}"
        );
        let stats = arena.stats();
        assert_eq!(
            [
                stats.hot,
                stats.cold,
                stats.commits,
                stats.seeds,
                stats.special_seeds
            ],
            v[6..],
            "counters {index}"
        );
    }
}

#[test]
fn master_learning_matches_all_three_reference_aging_modes() {
    let mut arena = DeltaArena::new(32);
    let mut previous_mode = u32::MAX;
    for (index, line) in include_str!("../../../tests/fixtures/rust-native/alz/master-events.tsv")
        .lines()
        .enumerate()
    {
        let v: Vec<u32> = line
            .split_whitespace()
            .map(|s| s.parse().unwrap())
            .collect();
        if v[0] != previous_mode {
            arena.reset(32);
            arena.aging_on = v[0] as i32;
            previous_mode = v[0];
        }
        arena.learn_master(v[1], v[2]);
        let row = v[1] as usize;
        assert_eq!(
            [
                arena.frequency(v[1], v[2]),
                u32::from(arena.total[row]),
                u32::from(arena.counter[row]),
                arena.aging[row],
                arena.mtot[row]
            ],
            v[3..],
            "event {index}"
        );
    }
}

#[test]
fn master_budget_uses_full_sum_before_word_truncation() {
    let mut arena = DeltaArena::new(0);
    arena.freq[..256].fill(u16::MAX);
    arena.total[0] = u16::MAX;
    arena.aging_on = 1;
    arena.aging[0] = 0;
    assert!(arena.learn_master(0, 0));
    // 256 * 32767 after decay; total is WORD-sized, budget uses the DWORD sum.
    assert_eq!(arena.total[0], 65280);
    assert_eq!(arena.aging[0], 2147418368);
}
