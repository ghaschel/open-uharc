//! Version-one deterministic input generation; existing pins are never replaced.
use crate::Result;
use serde_json::Value;
use sha2::{Digest, Sha256};
use std::{fs, io::Write, path::Path};
fn number(value: &Value, key: &str, default: Option<u64>) -> Result<u64> {
    match value.get(key) {
        Some(v) => v
            .as_u64()
            .ok_or_else(|| format!("{key} must be an unsigned integer").into()),
        None => default.ok_or_else(|| format!("missing {key}").into()),
    }
}
pub fn unhex(value: &str) -> Result<Vec<u8>> {
    let value: Vec<u8> = value.bytes().filter(|b| !b.is_ascii_whitespace()).collect();
    if !value.len().is_multiple_of(2) {
        return Err("odd hexadecimal length".into());
    }
    value
        .as_chunks::<2>()
        .0
        .iter()
        .map(|pair| {
            let a = (pair[0] as char)
                .to_digit(16)
                .ok_or("invalid hexadecimal digit")?;
            let b = (pair[1] as char)
                .to_digit(16)
                .ok_or("invalid hexadecimal digit")?;
            Ok((a * 16 + b) as u8)
        })
        .collect()
}
pub fn generate(spec: &Value) -> Result<Vec<u8>> {
    let size = number(spec, "size", Some(0))?;
    if size > 64 * 1024 * 1024 {
        return Err("input exceeds 64 MiB".into());
    }
    let size = size as usize;
    let kind = spec["kind"].as_str().ok_or("missing generator kind")?;
    match kind {
        "cycle" => return Ok((0..size).map(|i| i as u8).collect()),
        "repeat" => {
            let block = unhex(spec["hex"].as_str().ok_or("missing repeat hex")?)?;
            if block.is_empty() {
                return Err("empty repeat block".into());
            }
            return Ok(block.into_iter().cycle().take(size).collect());
        }
        "noise" => {
            let seed = number(spec, "seed", Some(1))?;
            let mut output = Vec::with_capacity(size);
            let mut input = [0; 16];
            input[..8].copy_from_slice(&seed.to_le_bytes());
            for index in 0..size.div_ceil(32) {
                input[8..].copy_from_slice(&(index as u64).to_le_bytes());
                let block = Sha256::digest(input);
                output.extend_from_slice(&block[..(size - output.len()).min(32)]);
            }
            return Ok(output);
        }
        "mixed" => {
            let mut output = Vec::with_capacity(size);
            for index in 0..size.div_ceil(65536) {
                let phrase = format!("row={index:08};value=boundary parity;\n");
                output.extend(phrase.bytes().cycle().take(61440.min(size - output.len())));
                if output.len() < size {
                    output.extend(generate(&serde_json::json!({"kind":"noise","size":4096.min(size-output.len()),"seed":index}))?);
                }
            }
            return Ok(output);
        }
        _ => (),
    }
    let mut output = Vec::new();
    match kind {
        "wave" => {
            let channels = number(spec, "channels", None)?;
            let bits = number(spec, "bits", None)?;
            let frames = number(spec, "frames", None)?;
            if ![1, 2].contains(&channels) || ![8, 16].contains(&bits) || frames > 1048576 {
                return Err("unsupported PCM dimensions".into());
            }
            let stride = channels * (bits / 8);
            let size = (frames * stride) as u32;
            output.extend_from_slice(b"RIFF");
            output.extend_from_slice(&(size + 36).to_le_bytes());
            output.extend_from_slice(b"WAVEfmt ");
            output.extend_from_slice(&16u32.to_le_bytes());
            output.extend_from_slice(&1u16.to_le_bytes());
            output.extend_from_slice(&(channels as u16).to_le_bytes());
            output.extend_from_slice(&44100u32.to_le_bytes());
            output.extend_from_slice(&(44100 * stride as u32).to_le_bytes());
            output.extend_from_slice(&(stride as u16).to_le_bytes());
            output.extend_from_slice(&(bits as u16).to_le_bytes());
            output.extend_from_slice(b"data");
            output.extend_from_slice(&size.to_le_bytes());
            for index in 0..frames {
                for channel in 0..channels {
                    let sample = ((index * (13 + channel * 4)) % 32768) as i32 - 16384;
                    if bits == 16 {
                        output.extend_from_slice(&(sample as i16).to_le_bytes());
                    } else {
                        output.push(((sample >> 8) + 128) as u8);
                    }
                }
            }
        }
        "bmp" => {
            let width = number(spec, "width", None)?;
            let height = number(spec, "height", None)?;
            if !(1..=2048).contains(&width) || !(1..=2048).contains(&height) {
                return Err("unsupported bitmap dimensions".into());
            }
            let stride = (width * 3).div_ceil(4) * 4;
            let size = (stride * height) as u32;
            output.extend_from_slice(b"BM");
            output.extend_from_slice(&(54 + size).to_le_bytes());
            output.extend_from_slice(&[0; 4]);
            output.extend_from_slice(&54u32.to_le_bytes());
            output.extend_from_slice(&40u32.to_le_bytes());
            output.extend_from_slice(&(width as i32).to_le_bytes());
            output.extend_from_slice(&(height as i32).to_le_bytes());
            output.extend_from_slice(&1u16.to_le_bytes());
            output.extend_from_slice(&24u16.to_le_bytes());
            output.extend_from_slice(&0u32.to_le_bytes());
            output.extend_from_slice(&size.to_le_bytes());
            output.extend_from_slice(&2835u32.to_le_bytes());
            output.extend_from_slice(&2835u32.to_le_bytes());
            output.extend_from_slice(&[0; 8]);
            for y in 0..height {
                for x in 0..width {
                    output.extend_from_slice(&[x as u8, y as u8, (x + y) as u8]);
                }
                output.extend(std::iter::repeat_n(0, (stride - width * 3) as usize));
            }
        }
        "x86" => {
            if size < 1024 {
                return Err("executable fixture below filter threshold".into());
            }
            output.extend_from_slice(b"MZ");
            output.resize(64, 0);
            while output.len() < size {
                let offset = output.len() as i32;
                output.extend_from_slice(&[0x90, 0xe8]);
                output.extend_from_slice(&(512 - offset - 6).to_le_bytes());
                output.extend_from_slice(&[0x90, 0x90]);
            }
            output.truncate(size);
        }
        _ => return Err(format!("unknown generator {kind}").into()),
    }
    if spec
        .get("near_miss")
        .and_then(Value::as_bool)
        .unwrap_or(false)
    {
        output[0] = b'?';
    }
    Ok(output)
}
pub fn write_pinned(path: &Path, contents: &[u8]) -> Result<()> {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)?;
    }
    match fs::OpenOptions::new()
        .write(true)
        .create_new(true)
        .open(path)
    {
        Ok(mut file) => {
            file.write_all(contents)?;
            file.flush()?;
            Ok(())
        }
        Err(error) if error.kind() == std::io::ErrorKind::AlreadyExists => {
            if fs::read(path)? == contents {
                Ok(())
            } else {
                Err(format!("existing fixture differs: {}", path.display()).into())
            }
        }
        Err(error) => Err(error.into()),
    }
}

fn lcg_noise(size: usize, alphabet: u32) -> Vec<u8> {
    let mut state = 0x12345678u32;
    (0..size)
        .map(|_| {
            state = state.wrapping_mul(1664525).wrapping_add(1013904223);
            ((state >> 24) % alphabet) as u8
        })
        .collect()
}
fn lz78(root: &Path, case: &str, member: &str) -> Result<Vec<u8>> {
    let data = match (case, member) {
        ("one", "data.bin") => vec![255],
        ("equal_size", "data.bin") => b"AAA".to_vec(),
        ("kwkwk", "data.bin") => b"ABABABA".repeat(100),
        ("alphabet", "data.bin") => (0..=255).cycle().take(7680).collect(),
        ("random", "data.bin") => lcg_noise(65536, 256),
        ("long_phrase", "data.bin") => b"ABC".repeat(150000),
        ("mixed", "data.bin") => fs::read(root.join("corpus/input/mixed.bin"))?,
        ("solid", "a.bin") => lcg_noise(10000, 8),
        ("solid", "b.bin") => b"hi!".repeat(9000),
        ("solid" | "empty", "empty") => vec![],
        ("embedded_runs", "data.bin") => [
            lcg_noise(4096, 8),
            vec![b'A'; 300],
            vec![b'B'; 1000],
            lcg_noise(4096, 256),
            vec![b'Z'; 70145],
            b"CDE".repeat(7000),
        ]
        .concat(),
        (c, "data.bin") if c.starts_with("run_") => {
            let n = c[4..].parse::<usize>()?;
            if ![255, 256, 257, 511, 512, 4607, 4608, 70143, 70144, 70145].contains(&n) {
                return Err("unknown LZ78 run".into());
            }
            vec![0x91; n]
        }
        (c, "data.bin")
            if [
                "prune_1", "prune_2", "prune_4", "prune_8", "prune_16", "prune_32",
            ]
            .contains(&c) =>
        {
            lcg_noise(400000, 8)
        }
        _ => return Err(format!("unknown LZ78 fixture {case}/{member}").into()),
    };
    Ok(data)
}
/// Reproduce the committed recipes without writing or refreshing their manifest.
pub fn prepare(root: &Path, path: &Path) -> Result<usize> {
    let manifest: Value = serde_json::from_slice(&fs::read(path)?)?;
    if manifest["version"] != 1 {
        return Err("unsupported fixture manifest".into());
    }
    let pins = manifest["input_sha256"]
        .as_object()
        .ok_or("missing input pins")?;
    if let Some(lock_name) = manifest["corpus_lock"].as_str() {
        let lock_raw = fs::read(crate::paths::checked(root, lock_name)?)?;
        if Some(crate::sha256(&lock_raw).as_str()) != manifest["corpus_lock_sha256"].as_str() {
            return Err("changed corpus lock".into());
        }
        let lock: Value = serde_json::from_slice(&lock_raw)?;
        let archive = crate::paths::checked(root, "build/parity/corpus-v1/downloads/silesia.zip")?;
        if !archive.exists() {
            return Err(format!("missing pinned download: {}; obtain {} then rerun (no candidate may replace this corpus)",archive.display(),lock["url"]).into());
        }
        crate::corpus::import(
            &lock,
            &fs::read(archive)?,
            &root.join("build/parity/corpus-v1/inputs"),
        )?;
    }
    if let Some(generated) = manifest["generated_inputs"].as_object() {
        for (name, row) in generated {
            let spec = &row["recipe"];
            let data = match spec["kind"].as_str() {
                Some("lz78-fixture") => lz78(
                    root,
                    spec["case"].as_str().ok_or("missing LZ78 case")?,
                    spec["member"].as_str().ok_or("missing LZ78 member")?,
                )?,
                Some("tail-variant") => {
                    let mut data = generate(&spec["base"])?;
                    let xor =
                        u8::try_from(spec["last_byte_xor"].as_u64().ok_or("missing tail xor")?)?;
                    *data.last_mut().ok_or("empty tail variant")? ^= xor;
                    data
                }
                _ => generate(spec)?,
            };
            if Some(data.len() as u64) != row["bytes"].as_u64()
                || Some(crate::sha256(&data).as_str()) != pins.get(name).and_then(Value::as_str)
            {
                return Err(format!("generated fixture differs from pin: {name}").into());
            }
            write_pinned(&crate::paths::checked(root, name)?, &data)?;
        }
    }
    if let Some(cases) = manifest["cases"].as_array() {
        for case in cases {
            if let Some(derivation) = case.get("derivation") {
                let name = derivation["member"]
                    .as_str()
                    .ok_or("missing corpus member")?;
                crate::paths::member(name)?;
                let source = fs::read(crate::paths::checked(
                    root,
                    &format!("build/parity/corpus-v1/inputs/{name}"),
                )?)?;
                let offset = usize::try_from(
                    derivation["offset"]
                        .as_u64()
                        .ok_or("invalid corpus offset")?,
                )?;
                let length = usize::try_from(
                    derivation["bytes"]
                        .as_u64()
                        .ok_or("invalid corpus length")?,
                )?;
                let data = source
                    .get(offset..offset.checked_add(length).ok_or("corpus range overflow")?)
                    .ok_or("truncated corpus source")?;
                let inputs = manifest["input_sets"]
                    [case["inputs"].as_str().ok_or("missing input set")?]
                .as_object()
                .ok_or("missing derived inputs")?;
                if inputs.len() != 1 {
                    return Err("derivation must have exactly one output".into());
                }
                let destination = inputs
                    .values()
                    .next()
                    .and_then(Value::as_str)
                    .ok_or("missing derivation output")?;
                if Some(crate::sha256(data).as_str())
                    != pins.get(destination).and_then(Value::as_str)
                {
                    return Err("derived corpus hash differs".into());
                }
                write_pinned(&crate::paths::checked(root, destination)?, data)?;
            }
        }
    }
    for (name, expected) in pins {
        if Some(crate::file_sha256(&crate::paths::checked(root, name)?)?.as_str())
            != expected.as_str()
        {
            return Err(format!("changed input: {name}").into());
        }
    }
    Ok(pins.len())
}
