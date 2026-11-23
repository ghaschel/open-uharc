//! Independently published baseline indices are the trust root, never candidates.
use crate::{Result, file_sha256, paths::checked};
use serde_json::Value;
use std::{collections::BTreeSet, fs, path::Path};
pub fn verify(root: &Path, published: &Path) -> Result<Value> {
    let raw = fs::read(root.join("baseline.json"))?;
    if raw != fs::read(published)? {
        return Err("baseline differs from independently published index".into());
    }
    let index: Value = serde_json::from_slice(&raw)?;
    if index["schema_version"] != 1 {
        return Err("unsupported baseline schema".into());
    }
    let files = index["files"].as_object().ok_or("missing baseline files")?;
    for name in [
        "uharc",
        "source.tar.gz",
        "reports/expanded.json",
        "reports/gate.json",
        "reports/corpus.json",
        "reports/full_path.json",
        "reports/checks.json",
        "logs/regular.log",
        "logs/sanitizers.log",
        "logs/clean_rebuild.log",
    ] {
        if !files.contains_key(name) {
            return Err(format!("missing baseline inventory: {name}").into());
        }
    }
    let refs = index["references"]
        .as_object()
        .ok_or("missing references")?;
    let unique: BTreeSet<_> = refs.values().filter_map(Value::as_str).collect();
    if refs.is_empty()
        || Some(refs.len() as u64) != index["exact_cases"].as_u64()
        || unique.len() != refs.len()
        || unique.iter().any(|n| !files.contains_key(*n))
    {
        return Err("incomplete, duplicate or unhashed reference set".into());
    }
    for (name, hash) in files {
        let path = checked(root, name)?;
        if !path.is_file()
            || path.is_symlink()
            || file_sha256(&path)? != hash.as_str().ok_or("nonstring file hash")?
        {
            return Err(format!("changed or missing artifact: {name}").into());
        }
    }
    Ok(index)
}
