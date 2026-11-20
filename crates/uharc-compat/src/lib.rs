//! Temporary process-level bridge to the remaining C implementation.
#![deny(unsafe_op_in_unsafe_fn)]

mod cli;
mod codecs;
pub use cli::run_cli;
