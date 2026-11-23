//! Narrow host process controls; no archive or codec logic lives here.
use std::process::{Child, Command};
pub fn isolate(command: &mut Command) {
    #[cfg(unix)]
    {
        use std::os::unix::process::CommandExt;
        command.process_group(0);
    }
    #[cfg(not(unix))]
    let _ = command;
}
pub fn terminate(child: &mut Child) {
    #[cfg(unix)]
    {
        unsafe extern "C" {
            fn kill(pid: i32, signal: i32) -> i32;
        }
        // Spawned with process_group(0): the child's PID identifies only this
        // invocation's group, so timed-out reference descendants are killed too.
        if let Ok(pid) = i32::try_from(child.id()) {
            unsafe { kill(-pid, 9) };
        }
    }
    let _ = child.kill();
}

/// Wait for exactly this child, preserving its own CPU counters and RSS peak.
#[cfg(unix)]
pub fn wait_usage(pid: u32) -> std::io::Result<(std::process::ExitStatus, f64, i64)> {
    use std::os::unix::process::ExitStatusExt;
    let pid = i32::try_from(pid).map_err(|_| std::io::Error::other("invalid child PID"))?;
    let mut status = 0;
    let mut usage = std::mem::MaybeUninit::<libc::rusage>::uninit();
    loop {
        // wait4 initializes status and all of rusage when it returns this PID.
        let result = unsafe { libc::wait4(pid, &mut status, 0, usage.as_mut_ptr()) };
        if result == pid {
            let usage = unsafe { usage.assume_init() };
            let cpu = usage.ru_utime.tv_sec as f64
                + usage.ru_stime.tv_sec as f64
                + (usage.ru_utime.tv_usec as f64 + usage.ru_stime.tv_usec as f64) / 1_000_000.0;
            return Ok((
                std::process::ExitStatus::from_raw(status),
                cpu,
                usage.ru_maxrss,
            ));
        }
        let error = std::io::Error::last_os_error();
        if error.kind() != std::io::ErrorKind::Interrupted {
            return Err(error);
        }
    }
}
