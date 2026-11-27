//! Decompression implementations, grouped by codec.
pub mod rle;

pub mod lz78;

pub mod alz;
pub mod legacy02;
pub mod legacy03;
pub mod legacy04;
pub mod lzp;
pub mod ppm;

mod legacy_probability;
