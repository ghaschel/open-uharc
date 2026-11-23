//! Independent byte comparator. Only creation fields and their CRC normalize.
use crate::{Result, sha256};
use serde_json::{Value, json};
use std::collections::BTreeMap;
use uharc_core::shared::crc32;
pub const FIELDS: [(&str, usize, usize); 15] = [
    ("creation_time", 4, 2),
    ("creation_date", 6, 2),
    ("flags", 8, 1),
    ("family", 9, 1),
    ("order", 10, 1),
    ("directories", 11, 2),
    ("unpacked_bytes", 13, 4),
    ("packed_bytes", 17, 4),
    ("members", 21, 3),
    ("names_unpacked_bytes", 24, 3),
    ("names_packed_bytes", 27, 3),
    ("attributes_packed_bytes", 30, 3),
    ("contents_checksum", 33, 2),
    ("attributes_checksum", 35, 2),
    ("header_checksum", 37, 2),
];
pub const NORMALIZED: [&str; 3] = ["creation_time", "creation_date", "header_checksum"];
pub struct Archive {
    pub raw: Vec<u8>,
    pub header: BTreeMap<String, u64>,
    pub regions: Vec<(&'static str, usize, Vec<u8>)>,
    pub normalized: Vec<u8>,
}
pub fn parse(raw: &[u8]) -> Result<Archive> {
    if raw.len() < 39 || &raw[..4] != b"UHA\x06" {
        return Err("expected plain UHARC 0.6 container".into());
    }
    let mut header = raw[..39].to_vec();
    for i in 0..31 {
        header[4 + i] ^= raw[37].wrapping_add((i * i) as u8);
    }
    let mut fields = BTreeMap::new();
    for (name, start, length) in &FIELDS {
        let mut value = [0; 8];
        value[..*length].copy_from_slice(&header[*start..start + length]);
        fields.insert((*name).to_owned(), u64::from_le_bytes(value));
    }
    if crc32::ieee(&header[4..35]) as u16 as u64 != fields["header_checksum"] {
        return Err("invalid header checksum".into());
    }
    if fields["flags"] & !7 != 0 {
        return Err("metadata extension or unknown flags; use --metadata=off".into());
    }
    if fields["members"] == 0 {
        return Err("expected at least one file member".into());
    }
    for (name, start, length) in FIELDS {
        if NORMALIZED.contains(&name) {
            header[start..start + length].fill(0);
        }
    }
    let mut regions = vec![("header", 0, header)];
    let mut cursor = 39;
    for (name, length) in [
        ("payload", fields["packed_bytes"]),
        ("crc_table", 4 * fields["members"]),
        ("names", fields["names_packed_bytes"]),
        ("attributes", fields["attributes_packed_bytes"]),
    ] {
        let end = cursor + usize::try_from(length)?;
        if end > raw.len() {
            return Err("truncated container region".into());
        }
        regions.push((name, cursor, raw[cursor..end].to_vec()));
        cursor = end;
    }
    if cursor != raw.len() {
        return Err("trailing bytes outside declared container".into());
    }
    let normalized = regions
        .iter()
        .flat_map(|(_, _, v)| v.iter().copied())
        .collect();
    Ok(Archive {
        raw: raw.to_vec(),
        header: fields,
        regions,
        normalized,
    })
}
pub fn hex(data: &[u8]) -> String {
    data.iter().map(|b| format!("{b:02x}")).collect()
}
pub fn compare_bytes(left: &[u8], right: &[u8]) -> Value {
    let first = left
        .iter()
        .zip(right)
        .position(|(a, b)| a != b)
        .or_else(|| (left.len() != right.len()).then_some(left.len().min(right.len())));
    let mut result = json!({"equal":first.is_none(),"left_bytes":left.len(),"right_bytes":right.len(),"left_sha256":sha256(left),"right_sha256":sha256(right),"first_difference":first});
    if let Some(first) = first {
        let start = first.saturating_sub(8);
        result["context_start"] = json!(start);
        result["left_hex"] = json!(hex(&left[start..left.len().min(first + 9)]));
        result["right_hex"] = json!(hex(&right[start..right.len().min(first + 9)]));
    }
    result
}
pub fn compare(left: &Archive, right: &Archive) -> Value {
    let mut regions = serde_json::Map::new();
    for ((name, aoffset, a), (_, boffset, b)) in left.regions.iter().zip(&right.regions) {
        let mut row = compare_bytes(a, b);
        row["left_offset"] = json!(aoffset);
        row["right_offset"] = json!(boffset);
        if let Some(first) = row["first_difference"].as_u64() {
            row["left_archive_offset"] = json!(*aoffset as u64 + first);
            row["right_archive_offset"] = json!(*boffset as u64 + first);
        }
        regions.insert((*name).to_owned(), row);
    }
    let differences: serde_json::Map<_, _> = left
        .header
        .iter()
        .filter(|(k, v)| !NORMALIZED.contains(&k.as_str()) && right.header[*k] != **v)
        .map(|(k, v)| (k.clone(), json!({"left":v,"right":right.header[k]})))
        .collect();
    json!({"exact_archive_equal":left.raw==right.raw,"normalized_archive_equal":left.normalized==right.normalized,"left_normalized_sha256":sha256(&left.normalized),"right_normalized_sha256":sha256(&right.normalized),"payload_equal":regions["payload"]["equal"],"header_differences":differences,"regions":regions})
}
