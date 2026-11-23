//! Bounded process execution with continuously drained output and exit evidence.
use crate::Result;
use serde_json::{Value, json};
use std::{
    io::Read,
    process::{Command, Stdio},
    time::{Duration, Instant},
};
pub struct CommandResult {
    pub exit_code: Option<i32>,
    pub timed_out: bool,
    pub stdout_tail: String,
    pub stderr_tail: String,
    pub seconds: f64,
}
impl CommandResult {
    pub fn success(&self) -> bool {
        self.exit_code == Some(0) && !self.timed_out
    }
    pub fn json(&self, cmd: &Command) -> Value {
        json!({"argv":std::iter::once(cmd.get_program()).chain(cmd.get_args()).map(|s|s.to_string_lossy()).collect::<Vec<_>>(),"cwd":cmd.get_current_dir(),"exit_code":self.exit_code,"timeout":self.timed_out,"stdout_tail":self.stdout_tail,"stderr_tail":self.stderr_tail,"seconds":self.seconds})
    }
}
fn drain(mut stream: impl Read) -> std::io::Result<String> {
    let mut data = Vec::new();
    let mut block = [0; 8192];
    loop {
        let n = stream.read(&mut block)?;
        if n == 0 {
            break;
        }
        data.extend_from_slice(&block[..n]);
        if data.len() > 16000 {
            data.drain(..data.len() - 16000);
        }
    }
    Ok(String::from_utf8_lossy(&data)
        .chars()
        .rev()
        .take(4000)
        .collect::<String>()
        .chars()
        .rev()
        .collect())
}
pub fn run(cmd: &mut Command, timeout: Duration) -> Result<CommandResult> {
    if timeout.is_zero() {
        return Err("timeout must be positive".into());
    }
    crate::platform::isolate(cmd);
    let start = Instant::now();
    let mut child = cmd
        .stdin(Stdio::null())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()?;
    let stdout = child.stdout.take().ok_or("missing child stdout")?;
    let stderr = child.stderr.take().ok_or("missing child stderr")?;
    let (send, receive) = std::sync::mpsc::channel();
    let second = send.clone();
    std::thread::spawn(move || {
        let _ = send.send((0, drain(stdout)));
    });
    std::thread::spawn(move || {
        let _ = second.send((1, drain(stderr)));
    });
    let mut tails: [Option<std::io::Result<String>>; 2] = [None, None];
    let mut timed_out = false;
    let mut status = None;
    let mut termination = None;
    loop {
        if status.is_none() {
            status = child.try_wait()?;
        }
        while let Ok((index, result)) = receive.try_recv() {
            tails[index] = Some(result);
        }
        if status.is_some() && tails.iter().all(Option::is_some) {
            break;
        }
        if !timed_out && start.elapsed() >= timeout {
            timed_out = true;
            crate::platform::terminate(&mut child);
            status = Some(child.wait()?);
            termination = Some(Instant::now());
        }
        if termination.is_some_and(|at| at.elapsed() > Duration::from_secs(1)) {
            return Err("child output pipes stayed open after termination".into());
        }
        std::thread::sleep(Duration::from_millis(5));
    }
    let status = status.ok_or("missing child status")?;
    #[cfg(unix)]
    let exit_code = {
        use std::os::unix::process::ExitStatusExt;
        status.code().or_else(|| status.signal().map(|s| -s))
    };
    #[cfg(not(unix))]
    let exit_code = status.code();
    Ok(CommandResult {
        exit_code,
        timed_out,
        seconds: start.elapsed().as_secs_f64(),
        stdout_tail: tails[0].take().ok_or("missing stdout")??,
        stderr_tail: tails[1].take().ok_or("missing stderr")??,
    })
}
pub fn clean_command(binary: &std::path::Path, cwd: &std::path::Path) -> Command {
    let mut cmd = Command::new(binary);
    cmd.current_dir(cwd)
        .env("TZ", "UTC")
        .env("LC_ALL", "C")
        .env("LANG", "C");
    for (name, _) in std::env::vars_os() {
        if name.as_encoded_bytes().starts_with(b"UHA_")
            || name.as_encoded_bytes().starts_with(b"UHARC_")
        {
            cmd.env_remove(name);
        }
    }
    cmd
}
