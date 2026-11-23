//! Local civil-time conversion at the OS boundary; each call uses its own result.
use crate::archive::DosTimestamp;
#[repr(C)]
struct CivilTime {
    seconds: i32,
    minutes: i32,
    hours: i32,
    day: i32,
    month: i32,
    year: i32,
    weekday: i32,
    yearday: i32,
    daylight: i32,
    #[cfg(unix)]
    offset: std::ffi::c_long,
    #[cfg(unix)]
    zone: *const std::ffi::c_char,
}
#[cfg(unix)]
unsafe extern "C" {
    fn localtime_r(seconds: *const i64, result: *mut CivilTime) -> *mut CivilTime;
}
#[cfg(windows)]
unsafe extern "C" {
    fn _localtime64_s(result: *mut CivilTime, seconds: *const i64) -> i32;
}
fn civil_time(seconds: i64) -> Option<CivilTime> {
    // SAFETY: target time_t is 64-bit; CivilTime matches the target tm layout.
    // Reentrant APIs initialize caller-owned storage, with no shared tm pointer.
    let civil = unsafe {
        let mut result = std::mem::MaybeUninit::<CivilTime>::uninit();
        #[cfg(unix)]
        if localtime_r(&seconds, result.as_mut_ptr()).is_null() {
            return None;
        }
        #[cfg(windows)]
        if _localtime64_s(result.as_mut_ptr(), &seconds) != 0 {
            return None;
        }
        result.assume_init()
    };
    Some(civil)
}
pub(crate) fn local_dos(seconds: i64) -> Option<DosTimestamp> {
    let civil = civil_time(seconds)?;
    let year = civil.year + 1900;
    let date = if (1980..=2107).contains(&year) {
        ((year - 1980) << 9) | ((civil.month + 1) << 5) | civil.day
    } else {
        33
    };
    Some(DosTimestamp {
        time: ((civil.hours << 11) | (civil.minutes << 5) | (civil.seconds / 2)) as u16,
        date: date as u16,
    })
}
pub(crate) fn member_time(seconds: u32) -> DosTimestamp {
    if seconds == 0 {
        DosTimestamp::default()
    } else {
        local_dos(i64::from(seconds)).unwrap_or_default()
    }
}
pub(crate) fn now() -> DosTimestamp {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .ok()
        .and_then(|d| i64::try_from(d.as_secs()).ok())
        .and_then(local_dos)
        .unwrap_or_default()
}

unsafe extern "C" {
    #[cfg_attr(windows, link_name = "_mktime64")]
    fn mktime(value: *mut CivilTime) -> i64;
}
pub(crate) fn from_dos(value: DosTimestamp) -> Option<i64> {
    let seconds = i32::from(value.time & 31) * 2;
    let minutes = i32::from(value.time >> 5 & 63);
    let hours = i32::from(value.time >> 11);
    let day = i32::from(value.date & 31);
    let month = i32::from(value.date >> 5 & 15);
    let year = i32::from(value.date >> 9) + 80;
    if !(1..=12).contains(&month)
        || !(1..=31).contains(&day)
        || hours > 23
        || minutes > 59
        || seconds > 59
    {
        return None;
    }
    let mut time = CivilTime {
        seconds,
        minutes,
        hours,
        day,
        month: month - 1,
        year,
        weekday: 0,
        yearday: 0,
        daylight: -1,
        #[cfg(unix)]
        offset: 0,
        #[cfg(unix)]
        zone: std::ptr::null(),
    };
    let value = unsafe { mktime(&mut time) };
    (value != -1).then_some(value)
}
pub(crate) fn log_time() -> String {
    let seconds = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .ok()
        .and_then(|d| i64::try_from(d.as_secs()).ok());
    let Some(t) = seconds.and_then(civil_time) else {
        return "01-Jan-2000  00:00:00".into();
    };
    let months = [
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
    ];
    format!(
        "{:02}-{}-{:04}  {:02}:{:02}:{:02}",
        t.day,
        months.get(t.month as usize).unwrap_or(&"Jan"),
        t.year + 1900,
        t.hours,
        t.minutes,
        t.seconds
    )
}
pub(crate) fn archive_created(path: &std::path::Path) -> String {
    let time = std::fs::metadata(path)
        .and_then(|m| m.modified())
        .ok()
        .and_then(|t| t.duration_since(std::time::UNIX_EPOCH).ok())
        .filter(|t| t.as_secs() > 0)
        .or_else(|| {
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .ok()
        })
        .and_then(|t| i64::try_from(t.as_secs()).ok())
        .and_then(civil_time);
    let Some(t) = time else {
        return "01-Jan-2000, 00:00".into();
    };
    let months = [
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
    ];
    format!(
        "{:02}-{}-{:04}, {:02}:{:02}",
        t.day,
        months.get(t.month as usize).unwrap_or(&"Jan"),
        t.year + 1900,
        t.hours,
        t.minutes
    )
}
