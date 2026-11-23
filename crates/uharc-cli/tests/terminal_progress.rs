//! Real PTY output: updates must arrive before exit, with truthful final totals.
#![cfg(unix)]
mod support;
use std::{
    fs::File,
    io::Read,
    os::fd::{FromRawFd, OwnedFd},
    sync::mpsc,
    time::{Duration, Instant},
};
use support::*;

// Only test fixture creation needs openpty; production console code is unchanged.
#[cfg_attr(target_os = "linux", link(name = "util"))]
unsafe extern "C" {
    fn openpty(
        master: *mut i32,
        slave: *mut i32,
        name: *mut u8,
        termios: *const std::ffi::c_void,
        winsize: *const std::ffi::c_void,
    ) -> i32;
}
fn terminal(work: &Temp, args: &[&str]) -> (std::process::ExitStatus, String, bool) {
    let (mut master, mut slave) = (-1, -1);
    // openpty initializes two independent descriptors on success. OwnedFd closes each once.
    assert_eq!(
        unsafe {
            openpty(
                &mut master,
                &mut slave,
                std::ptr::null_mut(),
                std::ptr::null(),
                std::ptr::null(),
            )
        },
        0
    );
    let mut reader = File::from(unsafe { OwnedFd::from_raw_fd(master) });
    let writer = File::from(unsafe { OwnedFd::from_raw_fd(slave) });
    let mut cmd = command(&work.0);
    cmd.args(args)
        .stdout(writer.try_clone().unwrap())
        .stderr(writer);
    let mut child = cmd.spawn().unwrap();
    drop(cmd);
    let (sender, receiver) = mpsc::channel();
    let drain = std::thread::spawn(move || {
        let mut buffer = [0; 65536];
        loop {
            match reader.read(&mut buffer) {
                Ok(0) => break,
                Ok(n) => {
                    if sender.send(buffer[..n].to_vec()).is_err() {
                        break;
                    }
                }
                Err(e) if e.kind() == std::io::ErrorKind::Interrupted => continue,
                // Linux PTYs report EIO after the slave closes; Darwin reports EOF.
                Err(e) if e.raw_os_error() == Some(5) => break,
                Err(e) => panic!("PTY read: {e}"),
            }
        }
    });
    let start = Instant::now();
    let mut output = Vec::new();
    let mut intermediate = false;
    loop {
        match receiver.recv_timeout(Duration::from_millis(20)) {
            Ok(data) => {
                output.extend(data);
                if child.try_wait().unwrap().is_none() {
                    let text = String::from_utf8_lossy(&output);
                    intermediate |= text
                        .split(['\r', '\n'])
                        .filter(|s| s.contains("Compressing ALZ"))
                        .any(|s| {
                            s.split_whitespace()
                                .filter_map(|w| w.strip_suffix('%'))
                                .filter_map(|p| p.parse::<f64>().ok())
                                .any(|p| p > 0.0 && p < 100.0)
                        });
                }
            }
            Err(mpsc::RecvTimeoutError::Disconnected) => break,
            Err(mpsc::RecvTimeoutError::Timeout) => (),
        }
        if start.elapsed() > Duration::from_secs(90) {
            let _ = child.kill();
            let _ = child.wait();
            panic!("PTY child timed out");
        }
    }
    drain.join().unwrap();
    (
        child.wait().unwrap(),
        String::from_utf8(output).unwrap(),
        intermediate,
    )
}
// Python Random(188).randbytes uses MT19937 init_by_array and little-endian words.
// Retain that seed/stream from the retired test rather than changing its workload.
fn original_noise(size: usize) -> Vec<u8> {
    let mut state = [0u32; 624];
    state[0] = 19650218;
    for i in 1..624 {
        state[i] = 1812433253u32
            .wrapping_mul(state[i - 1] ^ (state[i - 1] >> 30))
            .wrapping_add(i as u32);
    }
    let mut i = 1;
    for _ in 0..624 {
        state[i] = (state[i] ^ (state[i - 1] ^ (state[i - 1] >> 30)).wrapping_mul(1664525))
            .wrapping_add(188);
        i += 1;
        if i == 624 {
            state[0] = state[623];
            i = 1;
        }
    }
    for _ in 0..623 {
        state[i] = (state[i] ^ (state[i - 1] ^ (state[i - 1] >> 30)).wrapping_mul(1566083941))
            .wrapping_sub(i as u32);
        i += 1;
        if i == 624 {
            state[0] = state[623];
            i = 1;
        }
    }
    state[0] = 0x80000000;
    i = 624;
    let mut data = Vec::with_capacity(size);
    while data.len() < size {
        if i == 624 {
            for j in 0..624 {
                let y = (state[j] & 0x80000000) | (state[(j + 1) % 624] & 0x7fffffff);
                state[j] =
                    state[(j + 397) % 624] ^ (y >> 1) ^ if y & 1 != 0 { 0x9908b0df } else { 0 };
            }
            i = 0;
        }
        let mut y = state[i];
        i += 1;
        y ^= y >> 11;
        y ^= (y << 7) & 0x9d2c5680;
        y ^= (y << 15) & 0xefc60000;
        y ^= y >> 18;
        data.extend_from_slice(&y.to_le_bytes());
    }
    data.truncate(size);
    data
}
#[test]
fn live_updates_statistics_quiet_terminal_and_clean_pipe_output() {
    let work = Temp::new();
    let data = original_noise(4 * 1024 * 1024);
    assert_eq!(
        uharc_dev::sha256(&data),
        "b5fa06d5298b8f8df8abd45adec64049700b456c83b9e901954421b169c6e2a3"
    );
    work.write("input.bin", &data);
    let (status, text, live) = terminal(&work, &["a", "-m3", "-d2", "-y", "live.uha", "input.bin"]);
    assert!(status.success(), "{text}");
    assert!(live, "no intermediate update while running: {text}");
    assert!(!text.contains("0%99%"));
    assert!(text.contains("MiB/s") && text.contains("elapsed"));
    assert!(text.contains(&format!("{} bytes", data.len())));
    assert!(text.contains(&format!(
        "{} bytes",
        std::fs::metadata(work.path("live.uha")).unwrap().len()
    )));
    let seconds = text
        .split("Completed successfully (")
        .nth(1)
        .unwrap()
        .split_whitespace()
        .next()
        .unwrap()
        .parse::<f64>()
        .unwrap();
    assert!(seconds > 0.0);
    work.ok(&["t", "-d0", "live.uha"]);
    work.write("tiny.txt", b"progress test\n".repeat(30));
    let (status, text, _) = terminal(&work, &["a", "-m3", "-d0", "-y", "quiet.uha", "tiny.txt"]);
    assert!(status.success());
    assert!(text.is_empty());
    let out = work.ok(&["a", "-m3", "-y", "pipe.uha", "tiny.txt"]);
    assert!(!out.stdout.contains(&b'\r'));
    assert!(!out.stdout.contains(&0x1b));
    assert!(String::from_utf8_lossy(&out.stdout).contains("Completed successfully"));
}
