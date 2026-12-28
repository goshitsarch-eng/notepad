//! Line and offset arithmetic over plain text. Port of `TextMetrics`.
//! Offsets count characters (Unicode scalar values); the column a caret reports
//! counts UTF-16 units, as the status bar of XP Notepad does.

/// The length of `text` in UTF-16 units.
pub fn utf16_length(text: &str) -> usize {
    text.chars().map(|c| c.len_utf16()).sum()
}

/// 1-based (line, column) of character offset `offset`, as the status bar shows them.
pub fn caret_at(text: &str, offset: usize) -> (usize, usize) {
    let mut line = 1usize;
    let mut col_utf16 = 0usize;
    for (i, c) in text.chars().enumerate() {
        if i >= offset {
            break;
        }
        if c == '\n' {
            line += 1;
            col_utf16 = 0;
        } else {
            col_utf16 += c.len_utf16();
        }
    }
    (line, col_utf16 + 1)
}

pub fn line_count(text: &str) -> usize {
    text.matches('\n').count() + 1
}

/// Character offset where `line` (1-based) starts. Lines past the end resolve to the last line.
pub fn line_start(text: &str, line: usize) -> usize {
    let mut current = 1usize;
    let mut offset = 0usize;
    for (i, c) in text.chars().enumerate() {
        if current >= line {
            break;
        }
        if c == '\n' {
            offset = i + 1;
            current += 1;
        }
    }
    if current < line {
        // Past the end: offset already points at the last line's start.
        return offset;
    }
    offset
}

/// Byte offset for a character offset (clamped).
pub fn byte_of_char(text: &str, char_offset: usize) -> usize {
    text.char_indices()
        .nth(char_offset)
        .map(|(b, _)| b)
        .unwrap_or(text.len())
}

/// Character offset for a byte offset (rounded down to a char boundary).
pub fn char_of_byte(text: &str, byte_offset: usize) -> usize {
    let mut b = byte_offset.min(text.len());
    while b > 0 && !text.is_char_boundary(b) {
        b -= 1;
    }
    text[..b].chars().count()
}

pub fn char_count(text: &str) -> usize {
    text.chars().count()
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn caret_and_lines() {
        let t = "abc\nde\nf";
        assert_eq!(caret_at(t, 0), (1, 1));
        assert_eq!(caret_at(t, 4), (2, 1));
        assert_eq!(caret_at(t, 8), (3, 2));
        assert_eq!(line_count(t), 3);
        assert_eq!(line_start(t, 2), 4);
        assert_eq!(line_start(t, 99), 7);
        // Astral char counts as 2 UTF-16 columns.
        assert_eq!(caret_at("a\u{1F600}b", 2), (1, 4));
    }
    #[test]
    fn offsets_past_the_end_clamp() {
        assert_eq!(caret_at("ab\ncd", 99), (2, 3));
        assert_eq!(caret_at("", 0), (1, 1));
        assert_eq!(line_count(""), 1);
        assert_eq!(line_start("", 1), 0);
        assert_eq!(line_start("ab", 0), 0);
        let t = "a\u{e9}\u{1F600}"; // bytes: a=1, é=2, 😀=4
        assert_eq!(byte_of_char(t, 2), 3);
        assert_eq!(byte_of_char(t, 99), t.len());
        assert_eq!(char_of_byte(t, 4), 2); // inside 😀 rounds down
        assert_eq!(char_of_byte(t, 99), 3);
        for chars in 0..=3 {
            assert_eq!(char_of_byte(t, byte_of_char(t, chars)), chars);
        }
        assert_eq!(utf16_length("a\u{1F600}\u{e9}"), 4);
        assert_eq!(utf16_length(""), 0);
        assert_eq!(char_count(t), 3);
    }
}
