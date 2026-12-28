//! Local time helpers (replaces Godot `Time`).

use notepad_core::DateTimeParts;

/// Local date-time parts for a unix timestamp. On Unix this calls
/// `localtime_r` directly, so it always reflects the system timezone
/// (the `time` crate's `current_local_offset` fails in multithreaded
/// processes and used to make everything silently UTC).
#[cfg(unix)]
pub fn local_from_unix(unix_seconds: i64) -> DateTimeParts {
    // SAFETY: localtime_r writes into the caller-provided `tm` and does not
    // retain pointers; `t` outlives the call.
    unsafe {
        let t = unix_seconds as libc::time_t;
        let mut tm: libc::tm = std::mem::zeroed();
        if libc::localtime_r(&t, &mut tm).is_null() {
            return DateTimeParts::new(1970, 1, 1, 0, 0, 0);
        }
        DateTimeParts {
            year: tm.tm_year as i64 + 1900,
            month: tm.tm_mon as i64 + 1,
            day: tm.tm_mday as i64,
            hour: tm.tm_hour as i64,
            minute: tm.tm_min as i64,
            second: tm.tm_sec as i64,
        }
    }
}

#[cfg(not(unix))]
pub fn local_from_unix(unix_seconds: i64) -> DateTimeParts {
    use time::{OffsetDateTime, UtcOffset};
    let offset = UtcOffset::current_local_offset().unwrap_or(UtcOffset::UTC);
    match OffsetDateTime::from_unix_timestamp(unix_seconds) {
        Ok(t) => {
            let t = t.to_offset(offset);
            DateTimeParts {
                year: t.year() as i64,
                month: t.month() as i64,
                day: t.day() as i64,
                hour: t.hour() as i64,
                minute: t.minute() as i64,
                second: t.second() as i64,
            }
        }
        Err(_) => DateTimeParts::new(1970, 1, 1, 0, 0, 0),
    }
}

/// The current local moment.
pub fn now_local() -> DateTimeParts {
    let secs = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs() as i64)
        .unwrap_or(0);
    local_from_unix(secs)
}

/// Milliseconds since the epoch (for undo joining and temp names).
pub fn now_millis() -> i64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_millis() as i64)
        .unwrap_or(0)
}

pub fn now_micros() -> i64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_micros() as i64)
        .unwrap_or(0)
}
