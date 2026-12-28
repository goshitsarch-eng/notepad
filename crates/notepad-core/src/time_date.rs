//! Text that Edit > Time/Date inserts, in the en-US form Windows XP uses by default.
//! Port of `TimeDate`.

/// Local date-time parts. Equivalent to Godot's datetime dictionary fields.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DateTimeParts {
    pub year: i64,
    pub month: i64,
    pub day: i64,
    pub hour: i64,
    pub minute: i64,
    pub second: i64,
}

impl DateTimeParts {
    pub fn new(year: i64, month: i64, day: i64, hour: i64, minute: i64, second: i64) -> Self {
        Self {
            year,
            month,
            day,
            hour,
            minute,
            second,
        }
    }
}

/// The time without seconds, a space, then the short date, such as "3:45 PM 10/7/2026".
pub fn format_time_date(m: &DateTimeParts) -> String {
    format!("{} {}", format_short_time(m), format_short_date(m))
}

/// The time without seconds, such as "3:45 PM". Midnight and noon are 12.
pub fn format_short_time(m: &DateTimeParts) -> String {
    let shown = if m.hour % 12 == 0 { 12 } else { m.hour % 12 };
    let period = if m.hour < 12 { "AM" } else { "PM" };
    format!("{shown}:{:02} {period}", m.minute)
}

/// The short date, month first, such as "10/7/2026".
pub fn format_short_date(m: &DateTimeParts) -> String {
    format!("{}/{}/{}", m.month, m.day, m.year)
}

/// The Open dialog's "Date Modified" form, such as "10/7/2026 3:45 PM".
pub fn format_modified(m: &DateTimeParts) -> String {
    format!("{} {}", format_short_date(m), format_short_time(m))
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn formats_like_xp() {
        let m = DateTimeParts::new(2026, 10, 7, 15, 45, 0);
        assert_eq!(format_time_date(&m), "3:45 PM 10/7/2026");
        let mid = DateTimeParts::new(2026, 1, 1, 0, 0, 0);
        assert_eq!(format_short_time(&mid), "12:00 AM");
        let noon = DateTimeParts::new(2026, 1, 1, 12, 5, 0);
        assert_eq!(format_short_time(&noon), "12:05 PM");
    }
    #[test]
    fn hour_edges_and_modified_order() {
        for (hour, shown) in [
            (11, "11:07 AM"),
            (13, "1:07 PM"),
            (23, "11:07 PM"),
            (1, "1:07 AM"),
        ] {
            let m = DateTimeParts::new(2026, 2, 3, hour, 7, 0);
            assert_eq!(format_short_time(&m), shown, "hour {hour}");
        }
        let m = DateTimeParts::new(2026, 10, 7, 15, 45, 0);
        assert_eq!(format_modified(&m), "10/7/2026 3:45 PM");
        assert_eq!(format_short_date(&m), "10/7/2026");
    }
}
