//! Validate all pins and explicit expectations before running any candidate.
use crate::{
    Result,
    comparator::{FIELDS, NORMALIZED},
    file_sha256, paths,
};
use serde_json::Value;
use std::{
    collections::{BTreeMap, BTreeSet},
    fs,
    path::{Path, PathBuf},
};
#[derive(Clone)]
pub struct Member {
    pub name: String,
    pub source: PathBuf,
    pub output: Option<String>,
    pub hash: String,
}
#[derive(Clone)]
pub struct Case {
    pub id: String,
    pub row: Value,
    pub members: Vec<Member>,
}
pub struct Manifest {
    pub raw: Value,
    pub cases: Vec<Case>,
}
pub fn strings(value: &Value) -> Result<Vec<String>> {
    value
        .as_array()
        .ok_or("expected string array")?
        .iter()
        .map(|v| {
            v.as_str()
                .map(str::to_owned)
                .ok_or_else(|| "expected string".into())
        })
        .collect()
}
fn option(value: &str) -> bool {
    if [
        "-m0", "-m1", "-m2", "-m3", "-mx", "-mz", "-mr", "-mw", "-p-", "-pr", "-pe", "-mm+",
        "-mm-", "-ph+", "-ph-", "-r+", "-r-", "-ed+", "-ed-", "-md+", "-md-",
    ]
    .contains(&value)
    {
        return true;
    }
    if let Some(pw) = value.strip_prefix("-pw") {
        return !pw.is_empty() && pw.bytes().all(|b| b.is_ascii_alphanumeric());
    }
    ["-md", "-b"].iter().any(|p| {
        value
            .strip_prefix(p)
            .is_some_and(|s| !s.is_empty() && s.bytes().all(|b| b.is_ascii_digit()))
    })
}
fn argument(value: &str, lists: &serde_json::Map<String, Value>, allow_list: bool) -> Result<()> {
    if let Some(name) = value.strip_prefix('@') {
        if !allow_list || !lists.contains_key(name) {
            return Err("missing or nested listfile".into());
        }
        return Ok(());
    }
    paths::member(
        &value
            .strip_prefix('!')
            .unwrap_or(value)
            .replace('*', "star")
            .replace('?', "q"),
    )
}
pub fn load(root: &Path, path: &Path) -> Result<Manifest> {
    let raw: Value = serde_json::from_slice(&fs::read(path)?)?;
    if raw["version"] != 1 || raw["fixed_mtime"].as_u64().is_none() {
        return Err("expected version-one manifest and fixed_mtime".into());
    }
    let rows = raw["cases"].as_array().ok_or("missing cases")?;
    if rows.is_empty() {
        return Err("empty manifest".into());
    }
    let mut seen = BTreeSet::new();
    let mut hashes = BTreeMap::new();
    let mut cases = Vec::new();
    for row in rows {
        let id = row["id"].as_str().ok_or("missing case ID")?;
        if !id
            .as_bytes()
            .first()
            .is_some_and(|c| c.is_ascii_lowercase() || c.is_ascii_digit())
            || !id
                .bytes()
                .all(|c| c.is_ascii_lowercase() || c.is_ascii_digit() || c == b'_' || c == b'-')
            || !seen.insert(id)
        {
            return Err(format!("invalid/duplicate case: {id}").into());
        }
        if let Some(expected) = row.get("expected_header") {
            for (key, value) in expected.as_object().ok_or("invalid expected_header")? {
                let field = FIELDS
                    .iter()
                    .find(|f| f.0 == key)
                    .ok_or("unknown expected header field")?;
                if NORMALIZED.contains(&key.as_str())
                    || !value.as_u64().is_some_and(|n| n < 1u64 << (field.2 * 8))
                {
                    return Err("invalid expected header field".into());
                }
            }
        }
        let options = strings(&row["options"])?;
        if options.iter().any(|o| !option(o))
            || options
                .iter()
                .filter(|s| ["-p-", "-pr", "-pe"].contains(&s.as_str()))
                .count()
                != 1
            || options
                .iter()
                .filter(|s| {
                    ["-m0", "-mr", "-mw", "-mz", "-mx", "-m1", "-m2", "-m3"].contains(&s.as_str())
                })
                .count()
                != 1
            || options.iter().filter(|o| o.starts_with("-pw")).count() > 1
        {
            return Err(format!("ambiguous or unsupported options: {id}").into());
        }
        let inputs = raw["input_sets"][row["inputs"].as_str().ok_or("missing input set")?]
            .as_object()
            .ok_or("unknown input set")?;
        if inputs.is_empty() {
            return Err("empty input set".into());
        }
        for field in ["directories", "output_directories"] {
            if let Some(dirs) = row.get(field) {
                for name in strings(dirs)? {
                    paths::member(&name)?;
                    if field == "directories" && inputs.contains_key(&name) {
                        return Err("directory collides with file".into());
                    }
                }
            }
        }
        let empty = serde_json::Map::new();
        let lists = match row.get("listfiles") {
            Some(v) => v.as_object().ok_or("listfiles must be object")?,
            None => &empty,
        };
        for (name, items) in lists {
            paths::member(name)?;
            let items = strings(items)?;
            if inputs.contains_key(name) || items.is_empty() {
                return Err("empty/colliding listfile".into());
            }
            for item in items {
                argument(&item, lists, false)?;
            }
        }
        if let Some(args) = row.get("arguments") {
            let args = strings(args)?;
            if args.is_empty() {
                return Err("empty arguments".into());
            }
            for arg in args {
                argument(&arg, lists, true)?;
            }
        }
        let mut selected = BTreeMap::new();
        if (row.get("arguments").is_some() || options.iter().any(|s| s == "-pe"))
            && row["outputs"].as_object().is_none_or(|v| v.is_empty())
        {
            return Err("custom selection needs explicit nonempty outputs".into());
        }
        let outputs = match row.get("outputs") {
            Some(v) => Some(v.as_object().ok_or("outputs must be object")?),
            None => None,
        };
        if let Some(outputs) = outputs {
            if outputs.is_empty() {
                return Err("empty output mapping".into());
            }
            for (destination, source) in outputs {
                paths::member(destination)?;
                let source = source.as_str().ok_or("invalid output source")?;
                if !inputs.contains_key(source)
                    || selected.insert(source, destination.clone()).is_some()
                {
                    return Err("invalid or duplicate output source".into());
                }
            }
        }
        let mut members = Vec::new();
        let mut output_names = BTreeSet::new();
        for (name, source) in inputs {
            paths::member(name)?;
            let source = source.as_str().ok_or("invalid source path")?;
            paths::member(source)?;
            let path = paths::checked(root, source)?;
            if !hashes.contains_key(source) {
                hashes.insert(source.to_owned(), file_sha256(&path)?);
            }
            if Some(hashes[source].as_str()) != raw["input_sha256"][source].as_str() {
                return Err(format!("changed input fixture: {source}").into());
            }
            let output = if outputs.is_some() {
                selected.get(name.as_str()).cloned()
            } else if options.iter().any(|o| o == "-p-") {
                Some(name.rsplit('/').next().ok_or("empty name")?.to_owned())
            } else {
                Some(name.clone())
            };
            if let Some(n) = &output
                && !output_names.insert(n.clone())
            {
                return Err("colliding output members".into());
            }
            members.push(Member {
                name: name.clone(),
                source: path,
                output,
                hash: hashes[source].clone(),
            });
        }
        if row["reverse_order"].as_bool().unwrap_or(false) {
            members.reverse();
        }
        cases.push(Case {
            id: id.to_owned(),
            row: row.clone(),
            members,
        });
    }
    Ok(Manifest { raw, cases })
}
/// Case-sensitive fnmatch syntax used by the frozen runner (*, ?, brackets).
pub fn matches(pattern: &str, text: &str) -> bool {
    fn step(
        p: &[char],
        t: &[char],
        i: usize,
        j: usize,
        memo: &mut BTreeMap<(usize, usize), bool>,
    ) -> bool {
        if let Some(v) = memo.get(&(i, j)) {
            return *v;
        }
        let result = if i == p.len() {
            j == t.len()
        } else if p[i] == '*' {
            step(p, t, i + 1, j, memo) || (j < t.len() && step(p, t, i, j + 1, memo))
        } else if j == t.len() {
            false
        } else if p[i] == '?' {
            step(p, t, i + 1, j + 1, memo)
        } else if p[i] == '[' {
            let mut end = i + 1;
            while end < p.len() && p[end] != ']' {
                end += 1;
            }
            if end == p.len() {
                t[j] == '[' && step(p, t, i + 1, j + 1, memo)
            } else {
                let mut k = i + 1;
                let negative = k < end && p[k] == '!';
                if negative {
                    k += 1;
                }
                let mut hit = false;
                while k < end {
                    if k + 2 < end && p[k + 1] == '-' {
                        hit |= p[k] <= t[j] && t[j] <= p[k + 2];
                        k += 3;
                    } else {
                        hit |= p[k] == t[j];
                        k += 1;
                    }
                }
                (hit != negative) && step(p, t, end + 1, j + 1, memo)
            }
        } else {
            p[i] == t[j] && step(p, t, i + 1, j + 1, memo)
        };
        memo.insert((i, j), result);
        result
    }
    step(
        &pattern.chars().collect::<Vec<_>>(),
        &text.chars().collect::<Vec<_>>(),
        0,
        0,
        &mut BTreeMap::new(),
    )
}
pub fn selected<'a>(cases: &'a [Case], patterns: &[String]) -> Result<Vec<&'a Case>> {
    for p in patterns {
        if !cases.iter().any(|c| matches(p, &c.id)) {
            return Err(format!("unmatched case selector: {p}").into());
        }
    }
    let selected: Vec<_> = cases
        .iter()
        .filter(|c| patterns.is_empty() || patterns.iter().any(|p| matches(p, &c.id)))
        .collect();
    if selected.is_empty() {
        return Err("empty case selection".into());
    }
    Ok(selected)
}
