//! Owned PPM probabilities, history, records and multimedia state.
mod fenwick;
mod model;
pub(crate) mod state;
mod tables;
pub use state::PpmModel;
mod bc1;
mod block_length;
mod blocks;
mod cascade;
pub(crate) mod coding;
mod cost;
mod encoding_tables;
#[cfg(test)]
mod encoding_tests;
pub mod frontier;
mod kernel;
mod maint;
mod mf;
mod mm;
mod post;
mod predict;
mod records;
mod rw1;
mod rw2;
mod scoring;
pub(crate) mod selection;
pub(crate) mod text;
mod transform;
