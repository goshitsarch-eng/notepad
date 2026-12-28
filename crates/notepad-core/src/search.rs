//! Plain-text search with XP's Find options. Port of `TextSearch`.
//! All offsets are character (Unicode scalar) offsets, matching Godot `String` indexing.

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SearchOptions {
    pub query: String,
    pub match_case: bool,
    pub whole_word: bool,
    pub forward: bool,
}

impl Default for SearchOptions {
    fn default() -> Self {
        Self {
            query: String::new(),
            match_case: false,
            whole_word: false,
            forward: true,
        }
    }
}

impl SearchOptions {
    pub fn new(query: &str, match_case: bool, whole_word: bool, forward: bool) -> Self {
        Self {
            query: query.to_string(),
            match_case,
            whole_word,
            forward,
        }
    }
}

/// A matched span [start, end) in characters.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MatchRange {
    pub start: usize,
    pub end: usize,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ReplaceAllResult {
    pub text: String,
    pub count: usize,
}

fn is_word_character(c: char) -> bool {
    c.is_alphanumeric() || c == '_'
}

fn chars_vec(s: &str) -> Vec<char> {
    s.chars().collect()
}

fn index_of(text: &[char], query: &[char], match_case: bool, from: usize) -> Option<usize> {
    if query.is_empty() || from > text.len() {
        return None;
    }
    let n = query.len();
    if n > text.len() {
        return None;
    }
    let eq = |a: char, b: char| -> bool {
        if match_case {
            a == b
        } else {
            a.to_lowercase().eq(b.to_lowercase())
        }
    };
    let mut i = from;
    while i + n <= text.len() {
        if (0..n).all(|k| eq(text[i + k], query[k])) {
            return Some(i);
        }
        i += 1;
    }
    None
}

fn is_acceptable(text: &[char], start: usize, end: usize, whole_word: bool) -> bool {
    if !whole_word {
        return true;
    }
    let before = start > 0 && is_word_character(text[start - 1]);
    let after = end < text.len() && is_word_character(text[end]);
    !before && !after
}

/// Finds the next match, or the previous one when `forward` is false.
/// Forward searches look at or after `from`; backward searches end at or before it.
/// Like XP Notepad, the search stops at the ends and does not wrap.
pub fn find(text: &str, options: &SearchOptions, from: usize) -> Option<MatchRange> {
    if options.query.is_empty() {
        return None;
    }
    let chars = chars_vec(text);
    let query = chars_vec(&options.query);
    let start = from.min(chars.len());
    let length = query.len();
    if options.forward {
        let mut position = start;
        loop {
            let index = index_of(&chars, &query, options.match_case, position)?;
            if is_acceptable(&chars, index, index + length, options.whole_word) {
                return Some(MatchRange {
                    start: index,
                    end: index + length,
                });
            }
            position = index + length;
        }
    } else {
        let mut previous = None;
        let mut position = 0usize;
        loop {
            let Some(index) = index_of(&chars, &query, options.match_case, position) else {
                break;
            };
            if index + length > start {
                break;
            }
            if is_acceptable(&chars, index, index + length, options.whole_word) {
                previous = Some(MatchRange {
                    start: index,
                    end: index + length,
                });
            }
            position = index + length;
        }
        previous
    }
}

/// Replaces every acceptable match in `text` with `replacement`.
pub fn replace_all(text: &str, options: &SearchOptions, replacement: &str) -> ReplaceAllResult {
    if options.query.is_empty() {
        return ReplaceAllResult {
            text: text.to_string(),
            count: 0,
        };
    }
    let chars = chars_vec(text);
    let query = chars_vec(&options.query);
    let length = query.len();
    let mut out = String::new();
    let mut copied_up_to = 0usize;
    let mut count = 0usize;
    let mut position = 0usize;
    while let Some(index) = index_of(&chars, &query, options.match_case, position) {
        position = index + length;
        if !is_acceptable(&chars, index, index + length, options.whole_word) {
            continue;
        }
        out.extend(&chars[copied_up_to..index]);
        out.push_str(replacement);
        copied_up_to = index + length;
        count += 1;
    }
    if count == 0 {
        return ReplaceAllResult {
            text: text.to_string(),
            count: 0,
        };
    }
    out.extend(&chars[copied_up_to..]);
    ReplaceAllResult { text: out, count }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn forward_and_backward() {
        let t = "cat dog cat";
        let o = SearchOptions::new("cat", false, false, true);
        assert_eq!(find(t, &o, 0), Some(MatchRange { start: 0, end: 3 }));
        assert_eq!(find(t, &o, 1), Some(MatchRange { start: 8, end: 11 }));
        let back = SearchOptions::new("cat", false, false, false);
        assert_eq!(find(t, &back, 11), Some(MatchRange { start: 8, end: 11 }));
        assert_eq!(find(t, &back, 8), Some(MatchRange { start: 0, end: 3 }));
        assert_eq!(find(t, &back, 0), None);
    }
    #[test]
    fn whole_word_and_case() {
        let t = "cats Cat cat";
        let o = SearchOptions::new("cat", false, true, true);
        assert_eq!(find(t, &o, 0), Some(MatchRange { start: 5, end: 8 }));
        let cs = SearchOptions::new("cat", true, false, true);
        assert_eq!(find(t, &cs, 0), Some(MatchRange { start: 0, end: 3 }));
        let r = replace_all(t, &SearchOptions::new("cat", false, true, true), "dog");
        assert_eq!(r.text, "cats dog dog");
        assert_eq!(r.count, 2);
    }
}
