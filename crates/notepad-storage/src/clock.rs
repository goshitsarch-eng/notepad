//! Local time helpers (replaces Godot `Time`).

use notepad_core::DateTimeParts;
use time::{OffsetDateTime, UtcOffset};

fn to_parts(t: OffsetDateTime) -> DateTimeParts {
    DateTimeParts {
        year: t.year() as i64,
        month: t.month() as i64,
        day: t.day() as i64,
        hour: t.hour() as i64,
        minute: t.minute() as i64,
        second: t.second() as i64,
    }
}

fn local_offset() -> UtcOffset {
    UtcOffset::current_local_offset().unwrap_or(UtcOffset::UTC)
}

/// The current local moment.
pub fn now_local() -> DateTimeParts {
    to_parts(OffsetDateTime::now_utc().to_offset(local_offset()))
}

/// A unix timestamp as local date-time parts, for the file list's "Date Modified".
pub fn local_from_unix(unix_seconds: i64) -> DateTimeParts {
    match OffsetDateTime::from_unix_timestamp(unix_seconds) {
        Ok(t) => to_parts(t.to_offset(local_offset())),
        Err(_) => DateTimeParts::new(1970, 1, 1, 0, 0, 0),
    }
}

/// Milliseconds since the epoch (monotonic enough for undo joining and temp names).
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
