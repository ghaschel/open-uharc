//! Deterministic distribution containers; only explicitly selected inputs ship.
use crate::{Result, file_sha256, paths, process, sha256};
use serde_json::json;
use std::{
    fs,
    io::Write,
    path::{Path, PathBuf},
    time::Duration,
};
use uharc_core::shared::crc32;

pub struct Entry {
    pub name: String,
    pub data: Vec<u8>,
    pub mode: u32,
}
fn octal(field: &mut [u8], value: u64) -> Result<()> {
    let text = format!("{value:0width$o}\0", width = field.len() - 1);
    if text.len() != field.len() {
        return Err("tar numeric field overflow".into());
    }
    field.copy_from_slice(text.as_bytes());
    Ok(())
}
pub fn tar(entries: &[Entry]) -> Result<Vec<u8>> {
    let mut out = Vec::new();
    let mut names = std::collections::BTreeSet::new();
    for entry in entries {
        paths::member(&entry.name)?;
        if entry.name.len() > 100 || !names.insert(&entry.name) {
            return Err("long/duplicate tar name".into());
        }
        let mut header = [0u8; 512];
        header[..entry.name.len()].copy_from_slice(entry.name.as_bytes());
        octal(&mut header[100..108], entry.mode.into())?;
        octal(&mut header[108..116], 0)?;
        octal(&mut header[116..124], 0)?;
        octal(&mut header[124..136], entry.data.len() as u64)?;
        octal(&mut header[136..148], 0)?;
        header[148..156].fill(b' ');
        header[156] = b'0';
        header[257..263].copy_from_slice(b"ustar\0");
        header[263..265].copy_from_slice(b"00");
        let checksum: u64 = header.iter().map(|&b| u64::from(b)).sum();
        let checksum = format!("{checksum:06o}\0 ");
        header[148..156].copy_from_slice(checksum.as_bytes());
        out.extend(header);
        out.extend(&entry.data);
        out.resize(out.len().div_ceil(512) * 512, 0);
    }
    out.resize(out.len() + 1024, 0);
    Ok(out)
}
pub fn gzip(data: &[u8]) -> Vec<u8> {
    let mut out = vec![31, 139, 8, 0, 0, 0, 0, 0, 0, 255];
    out.extend(miniz_oxide::deflate::compress_to_vec(data, 6));
    out.extend(crc32::ieee(data).to_le_bytes());
    out.extend((data.len() as u32).to_le_bytes());
    out
}
fn u16le(out: &mut Vec<u8>, n: usize) -> Result<()> {
    out.extend(u16::try_from(n)?.to_le_bytes());
    Ok(())
}
fn u32le(out: &mut Vec<u8>, n: usize) -> Result<()> {
    out.extend(u32::try_from(n)?.to_le_bytes());
    Ok(())
}
pub fn zip(entries: &[Entry]) -> Result<Vec<u8>> {
    let mut out = Vec::new();
    let mut central = Vec::new();
    let mut names = std::collections::BTreeSet::new();
    for e in entries {
        paths::member(&e.name)?;
        if !names.insert(&e.name) {
            return Err("duplicate ZIP name".into());
        }
        let offset = out.len();
        let packed = miniz_oxide::deflate::compress_to_vec(&e.data, 6);
        let crc = crc32::ieee(&e.data);
        out.extend(b"PK\x03\x04");
        for n in [20, 0x800, 8, 0, 33] {
            u16le(&mut out, n)?;
        }
        out.extend(crc.to_le_bytes());
        u32le(&mut out, packed.len())?;
        u32le(&mut out, e.data.len())?;
        u16le(&mut out, e.name.len())?;
        u16le(&mut out, 0)?;
        out.extend(e.name.as_bytes());
        out.extend(&packed);
        central.extend(b"PK\x01\x02");
        for n in [0x314, 20, 0x800, 8, 0, 33] {
            u16le(&mut central, n)?;
        }
        central.extend(crc.to_le_bytes());
        u32le(&mut central, packed.len())?;
        u32le(&mut central, e.data.len())?;
        for n in [e.name.len(), 0, 0, 0, 0] {
            u16le(&mut central, n)?;
        }
        central.extend(((0o100000 | e.mode) << 16).to_le_bytes());
        u32le(&mut central, offset)?;
        central.extend(e.name.as_bytes());
    }
    let offset = out.len();
    out.extend(&central);
    out.extend(b"PK\x05\x06");
    for n in [0, 0, entries.len(), entries.len()] {
        u16le(&mut out, n)?;
    }
    u32le(&mut out, central.len())?;
    u32le(&mut out, offset)?;
    u16le(&mut out, 0)?;
    Ok(out)
}
pub fn ar(entries: &[Entry]) -> Result<Vec<u8>> {
    let mut out = b"!<arch>\n".to_vec();
    for e in entries {
        if e.name.len() > 15 || e.name.contains(['/', '\n']) {
            return Err("invalid ar member".into());
        }
        let name = format!("{}/", e.name);
        let header = format!(
            "{name:<16}{:<12}{:<6}{:<6}{:<8o}{:<10}`\n",
            0,
            0,
            0,
            e.mode,
            e.data.len()
        );
        if header.len() != 60 {
            return Err("ar field overflow".into());
        }
        out.extend(header.as_bytes());
        out.extend(&e.data);
        if !out.len().is_multiple_of(2) {
            out.push(b'\n');
        }
    }
    Ok(out)
}
pub fn target_info(target: &str) -> Result<(&'static str, &'static str)> {
    match target {
        "aarch64-apple-darwin" => Ok(("macos-arm64", "")),
        "x86_64-apple-darwin" => Ok(("macos-x86_64", "")),
        "x86_64-unknown-linux-gnu" => Ok(("linux-x86_64", "amd64")),
        "aarch64-unknown-linux-gnu" => Ok(("linux-arm64", "arm64")),
        "x86_64-pc-windows-msvc" => Ok(("windows-x86_64", "")),
        _ => Err("unsupported package target".into()),
    }
}
pub fn verify_binary(data: &[u8], target: &str) -> Result<()> {
    target_info(target)?;
    let valid = if target.ends_with("apple-darwin") {
        let cpu = if target.starts_with("aarch64") {
            0x0100000cu32
        } else {
            0x01000007
        };
        data.get(..4) == Some(&[0xcf, 0xfa, 0xed, 0xfe])
            && data.get(4..8) == Some(cpu.to_le_bytes().as_slice())
    } else if target.ends_with("linux-gnu") {
        let machine = if target.starts_with("aarch64") {
            183u16
        } else {
            62
        };
        data.get(..6) == Some(b"\x7fELF\x02\x01")
            && data.get(18..20) == Some(machine.to_le_bytes().as_slice())
    } else {
        let offset = data
            .get(60..64)
            .map(|b| u32::from_le_bytes(b.try_into().unwrap()) as usize);
        data.get(..2) == Some(b"MZ")
            && offset.and_then(|o| data.get(o..o.checked_add(6)?)) == Some(b"PE\0\0\x64\x86")
    };
    if !valid {
        return Err("binary architecture/format does not match package target".into());
    }
    Ok(())
}
pub struct Options {
    pub root: PathBuf,
    pub binary: Option<PathBuf>,
    pub target: Option<String>,
    pub version: String,
    pub output: PathBuf,
    pub deb_depends: Option<String>,
}
pub fn run(options: &Options) -> Result<bool> {
    if options.output.exists() {
        return Err("choose a new package output directory".into());
    }
    if options.version.is_empty()
        || !options.version.as_bytes()[0].is_ascii_digit()
        || !options
            .version
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || b".+~-".contains(&b))
    {
        return Err("invalid package version".into());
    }
    let mut commands = Vec::new();
    let target = if let Some(t) = &options.target {
        t.clone()
    } else {
        let mut cmd = process::clean_command(Path::new("rustc"), &options.root);
        cmd.arg("-vV");
        let result = process::run(&mut cmd, Duration::from_secs(30))?;
        if !result.success() {
            return Err(format!("rustc failed: {:?}", result.exit_code).into());
        }
        commands.push(result.json(&cmd));
        result
            .stdout_tail
            .lines()
            .find_map(|l| l.strip_prefix("host: "))
            .ok_or("missing rustc host")?
            .to_owned()
    };
    let (label, deb_arch) = target_info(&target)?;
    let executable = if target.contains("windows") {
        "uharc.exe"
    } else {
        "uharc"
    };
    let binary = if let Some(b) = &options.binary {
        b.canonicalize()?
    } else {
        let mut cmd = process::clean_command(Path::new("cargo"), &options.root);
        cmd.args([
            "build",
            "--release",
            "--locked",
            "-p",
            "uharc-cli",
            "--target",
            &target,
        ]);
        let result = process::run(&mut cmd, Duration::from_secs(900))?;
        if !result.success() {
            return Err(format!(
                "cargo build failed: exit {:?}: {}",
                result.exit_code, result.stderr_tail
            )
            .into());
        }
        commands.push(result.json(&cmd));
        let base = std::env::var_os("CARGO_TARGET_DIR")
            .map(PathBuf::from)
            .unwrap_or_else(|| options.root.join("target"));
        let base = if base.is_absolute() {
            base
        } else {
            options.root.join(base)
        };
        base.join(&target)
            .join("release")
            .join(executable)
            .canonicalize()?
    };
    let data = fs::read(&binary)?;
    verify_binary(&data, &target)?;
    let mut entries = vec![Entry {
        name: executable.into(),
        data,
        mode: 0o755,
    }];
    for (source, name) in [
        ("README.md", "README.md"),
        ("docs/format.md", "FORMAT.md"),
        ("THIRD-PARTY-NOTICES.md", "THIRD-PARTY-NOTICES.md"),
    ] {
        entries.push(Entry {
            name: name.into(),
            data: fs::read(options.root.join(source))?,
            mode: 0o644,
        });
    }
    let mut assets = Vec::new();
    let version = &options.version;
    if target.contains("windows") {
        assets.push((format!("uharc-v{version}-{label}.zip"), zip(&entries)?));
    } else {
        assets.push((
            format!("uharc-v{version}-{label}.tar.gz"),
            gzip(&tar(&entries)?),
        ));
    }
    if let Some(depends) = &options.deb_depends {
        if deb_arch.is_empty() || depends.is_empty() || depends.contains(['\n', '\r']) {
            return Err(
                "Debian dependencies require a Linux target and a single nonempty field".into(),
            );
        }
        let control = format!(
            "Package: uharc\nVersion: {version}\nSection: utils\nPriority: optional\nArchitecture: {deb_arch}\nMaintainer: UHARC contributors\nDepends: {depends}\nDescription: Rust implementation of the UHARC archiver\n Supports eight compression modes and historical 0.4/0.6 archives.\n"
        );
        let control = gzip(&tar(&[Entry {
            name: "control".into(),
            data: control.into_bytes(),
            mode: 0o644,
        }])?);
        let data: Vec<_> = entries
            .iter()
            .map(|e| Entry {
                name: if e.name == executable {
                    "usr/bin/uharc".into()
                } else {
                    format!("usr/share/doc/uharc/{}", e.name)
                },
                data: e.data.clone(),
                mode: e.mode,
            })
            .collect();
        let deb = ar(&[
            Entry {
                name: "debian-binary".into(),
                data: b"2.0\n".to_vec(),
                mode: 0o644,
            },
            Entry {
                name: "control.tar.gz".into(),
                data: control,
                mode: 0o644,
            },
            Entry {
                name: "data.tar.gz".into(),
                data: gzip(&tar(&data)?),
                mode: 0o644,
            },
        ])?;
        assets.push((format!("uharc_{version}_{deb_arch}.deb"), deb));
    }
    fs::create_dir_all(options.output.parent().ok_or("missing output parent")?)?;
    fs::create_dir(&options.output)?;
    let mut sums = String::new();
    let mut identities = serde_json::Map::new();
    for (name, bytes) in assets {
        let hash = sha256(&bytes);
        sums.push_str(&format!("{hash}  {name}\n"));
        identities.insert(name.clone(), json!({"bytes":bytes.len(),"sha256":hash}));
        let mut file = fs::OpenOptions::new()
            .write(true)
            .create_new(true)
            .open(options.output.join(name))?;
        file.write_all(&bytes)?;
    }
    fs::write(options.output.join("sha256sums.txt"), sums)?;
    let report = json!({"schema_version":1,"target":target,"version":version,"binary":{"path":binary,"sha256":file_sha256(&binary)?},"commands":commands,"members":entries.iter().map(|e|json!({"name":e.name,"mode":e.mode,"bytes":e.data.len(),"sha256":sha256(&e.data)})).collect::<Vec<_>>(),"assets":identities,"deb_depends":options.deb_depends});
    fs::write(
        options.output.join("package.json"),
        serde_json::to_vec_pretty(&report)?,
    )?;
    println!("Packages: {}", options.output.display());
    Ok(true)
}
