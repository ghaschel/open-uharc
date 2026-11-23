//! Rust developer tooling: immutable fixture identities and bounded operations.
#![deny(unsafe_op_in_unsafe_fn)]
pub mod audit;
pub mod benchmark;
pub mod comparator;
pub mod corpus;
pub mod fixtures;
pub mod manifest;
pub mod package;
pub mod parity;
pub mod paths;
mod platform;
pub mod process;
use sha2::{Digest, Sha256};
use std::{
    io::{self, Read},
    path::Path,
};
pub type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
pub fn sha256(bytes: &[u8]) -> String {
    format!("{:x}", Sha256::digest(bytes))
}
pub fn file_sha256(path: &Path) -> io::Result<String> {
    let mut file = std::fs::File::open(path)?;
    let mut hash = Sha256::new();
    let mut block = [0; 65536];
    loop {
        let size = file.read(&mut block)?;
        if size == 0 {
            break;
        }
        hash.update(&block[..size]);
    }
    Ok(format!("{:x}", hash.finalize()))
}
