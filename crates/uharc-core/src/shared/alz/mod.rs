//! Owned ALZ state, bounded model arenas and immutable reference tables.
pub mod arena2d;
pub mod arena_c4;
mod byte_model;
pub(crate) mod codec;
mod coding;
mod live;
pub mod models;
mod multimedia;
pub(crate) mod parser;
mod paths;
mod scoring_tables;
mod search;
pub mod state;
pub mod storage;
pub mod tables;
mod transitions;
