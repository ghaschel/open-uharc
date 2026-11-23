//! Built-in checks retaining the frozen CLI's CRC, header, transform and path cases.
use super::{CommandOutcome, names, output::Output};
use crate::archive::Header;
use uharc_core::shared::{crc32, filter};

fn header(version: u8) -> Vec<u8> {
    let (length, encoded, check) = if version == 4 {
        (44, 36, 42)
    } else {
        (39, 31, 37)
    };
    let mut raw = vec![0; length];
    raw[..4].copy_from_slice(&[b'U', b'H', b'A', version]);
    let crc = crc32::ieee(&raw[4..4 + encoded]) as u16;
    for i in 0..encoded {
        raw[4 + i] ^= (crc as u8).wrapping_add((i * i) as u8);
    }
    raw[check..check + 2].copy_from_slice(&crc.to_le_bytes());
    raw
}
fn headers() -> bool {
    for version in [6, 4] {
        let mut raw = header(version);
        if !Header::parse(&raw).is_ok_and(|h| h.version == version) {
            return false;
        }
        let check = if version == 4 { 42 } else { 37 };
        raw[check] ^= 1;
        if Header::parse(&raw).is_ok() {
            return false;
        }
    }
    let mut raw = header(6);
    raw[3] = 5;
    Header::parse(&raw).is_err()
}
fn transforms() -> bool {
    let mut exe: Vec<u8> = (0..4096).map(|k| (k * 37 + 13) as u8).collect();
    exe[..2].copy_from_slice(b"MZ");
    exe[6..8].copy_from_slice(&16u16.to_le_bytes());
    exe[0x18..0x1a].copy_from_slice(&0x40u16.to_le_bytes());
    for k in 0..16 {
        let at = 0x40 + k * 4;
        exe[at..at + 2].copy_from_slice(&(k as u16 * 17).to_le_bytes());
        exe[at + 2..at + 4].copy_from_slice(&(k as u16 / 2).to_le_bytes());
    }
    for (at, bytes) in [
        (200, [0xe8, 0, 2, 0, 0]),
        (300, [0xe9, 0xb0, 0xff, 0xff, 0xff]),
        (400, [0xe8, 0x10, 0x20, 0x34, 0x12]),
        (500, [0xe8, 0xac, 0x1f, 0x56, 0x78]),
        (600, [0xe8, 0, 0x80, 0x99, 0x88]),
    ] {
        exe[at..at + 5].copy_from_slice(&bytes);
    }
    for swap in [false, true] {
        let mut data = exe.clone();
        if filter::forward_executable(&mut data, swap).is_err()
            || filter::restore_executable(&mut data, swap).is_err()
            || data != exe
        {
            return false;
        }
    }
    let mut bmp = vec![0; 2048];
    bmp[..2].copy_from_slice(b"BM");
    bmp[26] = 1;
    bmp[28] = 24;
    for (k, b) in bmp.iter_mut().enumerate().skip(36) {
        *b = (k * 5 + k / 3) as u8;
    }
    let mut wav = vec![0; 2048];
    wav[..16].copy_from_slice(b"RIFF\0\0\0\0WAVEfmt ");
    wav[20] = 1;
    wav[22] = 2;
    wav[34] = 16;
    for (k, b) in wav.iter_mut().enumerate().skip(36) {
        *b = (k * 11) as u8;
    }
    for original in [bmp, wav] {
        let mut data = original.clone();
        filter::forward_multimedia(&mut data);
        filter::restore_multimedia(&mut data);
        if data != original {
            return false;
        }
    }
    true
}
fn paths() -> bool {
    [
        b"hello.txt".as_slice(),
        b"dir/sub/file.bin",
        b"dir\\sub\\file.bin",
        b"a/b/../c/file.txt",
    ]
    .iter()
    .all(|p| names::safe_relative(p))
        && [
            b"".as_slice(),
            b"/etc/passwd",
            b"\\windows\\system32",
            b"c:/boot.ini",
            b"D:\\autoexec.bat",
            b"../evil",
            b"..\\",
            b"dir/../../evil",
            b"dir\\..\\..\\evil",
        ]
        .iter()
        .all(|p| !names::safe_relative(p))
}
pub(super) fn run(out: &mut Output) -> CommandOutcome {
    out.raw(b"Running UHARC built-in self-tests...\n");
    let checks = [
        (
            crc32::ieee(b"123456789") == 0xcbf43926,
            "CRC32 self-test passed (0xCBF43926)",
        ),
        (
            headers(),
            "Header parser & checksum self-test passed (v0.6 & v0.4)",
        ),
        (transforms(), "EXE & multimedia filter self-test passed"),
        (paths(), "Path traversal safety self-test passed"),
    ];
    for (ok, label) in checks {
        if !ok {
            out.raw(format!("  [FAIL] {label}\n").as_bytes());
            return CommandOutcome::Failed;
        }
        out.raw(format!("  [OK] {label}\n").as_bytes());
    }
    out.raw(b"All built-in self-tests passed successfully.\n");
    CommandOutcome::Success
}
