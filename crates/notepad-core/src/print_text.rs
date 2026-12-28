//! What the printed page needs from the text: header/footer codes and tab stops.
//! Port of `PrintText` + `HeaderFooterLine`.

use crate::time_date::{format_short_date, format_short_time, DateTimeParts};

/// A header or footer line after its codes are filled in, split by alignment.
#[derive(Debug, Clone, PartialEq, Eq, Default)]
pub struct HeaderFooterLine {
    pub left: String,
    pub center: String,
    pub right: String,
}

impl HeaderFooterLine {
    pub fn is_empty(&self) -> bool {
        self.left.is_empty() && self.center.is_empty() && self.right.is_empty()
    }
}

/// Fills in the codes Notepad's Page Setup accepts: `&f` file name, `&p` page,
/// `&d` date, `&t` time, `&&` ampersand, `&l`/`&c`/`&r` alignment.
/// Text is centred until a code says otherwise. Codes may be upper or lower case.
/// An `&` followed by anything else is kept as typed.
pub fn expand_header_footer(
    template: &str,
    file_name: &str,
    page: i64,
    now: &DateTimeParts,
) -> HeaderFooterLine {
    let mut sections = [String::new(), String::new(), String::new()];
    let mut current = 1usize;
    let chars: Vec<char> = template.chars().collect();
    let mut i = 0usize;
    while i < chars.len() {
        let c = chars[i];
        if c != '&' || i + 1 >= chars.len() {
            sections[current].push(c);
            i += 1;
            continue;
        }
        let code = chars[i + 1];
        match code.to_ascii_lowercase() {
            'f' => sections[current].push_str(file_name),
            'p' => sections[current].push_str(&page.to_string()),
            'd' => sections[current].push_str(&format_short_date(now)),
            't' => sections[current].push_str(&format_short_time(now)),
            '&' => sections[current].push('&'),
            'l' => current = 0,
            'c' => current = 1,
            'r' => current = 2,
            _ => {
                sections[current].push('&');
                sections[current].push(code);
            }
        }
        i += 2;
    }
    HeaderFooterLine {
        left: sections[0].clone(),
        center: sections[1].clone(),
        right: sections[2].clone(),
    }
}

/// Replaces each tab with spaces up to the next tab stop, `tab_width` columns apart.
/// A `tab_width` of zero returns the line unchanged (tabs left as typed).
pub fn expand_tabs(line: &str, tab_width: usize) -> String {
    if tab_width == 0 || !line.contains('\t') {
        return line.to_string();
    }
    let mut out = String::new();
    let mut column = 0usize;
    for c in line.chars() {
        if c == '\t' {
            let spaces = tab_width - column % tab_width;
            out.push_str(&" ".repeat(spaces));
            column += spaces;
        } else {
            out.push(c);
            column += 1;
        }
    }
    out
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn codes_expand() {
        let now = DateTimeParts::new(2026, 10, 7, 15, 45, 0);
        let l = expand_header_footer("&f", "notes.txt", 1, &now);
        assert_eq!(l.center, "notes.txt");
        let l = expand_header_footer("Page &p", "x", 3, &now);
        assert_eq!(l.center, "Page 3");
        let l = expand_header_footer("&lL&cC&rR && &z &", "x", 1, &now);
        assert_eq!(
            (l.left.as_str(), l.center.as_str(), l.right.as_str()),
            ("L", "C", "R & &z &")
        );
        assert_eq!(expand_tabs("a\tb", 8), "a       b");
    }
    #[test]
    fn zero_tab_width_returns_the_line_unchanged() {
        // Used to panic for a line containing a tab (FIND-026).
        assert_eq!(expand_tabs("a\tb", 0), "a\tb");
        assert_eq!(expand_tabs("abc", 0), "abc");
        assert_eq!(expand_tabs("", 0), "");
    }
    #[test]
    fn uppercase_codes_and_tab_stop_edges() {
        let now = DateTimeParts::new(2026, 10, 7, 15, 45, 0);
        let l = expand_header_footer("&F page &P", "n.txt", 2, &now);
        assert_eq!(l.center, "n.txt page 2");
        assert!(expand_header_footer("", "n.txt", 1, &now).is_empty());
        // A tab exactly on a stop still advances a full width, and columns
        // count characters, not bytes.
        assert_eq!(expand_tabs("\t", 8), "        ");
        assert_eq!(expand_tabs("abcdefgh\t", 8), "abcdefgh        ");
        assert_eq!(expand_tabs("\u{e9}\t", 4), "\u{e9}   ");
    }
}
