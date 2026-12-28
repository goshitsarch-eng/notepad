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

fn chars_eq(a: char, b: char, match_case: bool) -> bool {
    if match_case {
        a == b
    } else {
        a.to_lowercase().eq(b.to_lowercase())
    }
}

/// One raw (not yet whole-word-filtered) match, with its neighbours.
struct RawHit {
    start: usize,
    before: Option<char>,
    after: Option<char>,
}

/// Streams `text` once with a Knuth-Morris-Pratt automaton, yielding each
/// non-overlapping raw match: after a hit of length `n` the scan resumes
/// right past it, exactly like the naive search this replaces. The text is
/// never cloned into a `Vec<char>`; only the last `n + 1` characters are
/// kept, so the character before a match is known for whole-word checks.
/// Case-insensitive equality compares lowercase sequences, which is an
/// equivalence on characters, so KMP stays valid for it.
struct HitIter<'a> {
    chars: std::iter::Peekable<std::str::Chars<'a>>,
    query: Vec<char>,
    failure: Vec<usize>,
    match_case: bool,
    /// Character index of `pending` (the next character to feed).
    index: usize,
    /// Kept back one step so `before` is right when the scan starts mid-text.
    pending: Option<char>,
    recent: std::collections::VecDeque<char>,
    state: usize,
}

impl<'a> HitIter<'a> {
    fn new(text: &'a str, query: Vec<char>, match_case: bool, skip: usize) -> Self {
        let mut failure = vec![0usize; query.len()];
        let mut len = 0usize;
        for i in 1..query.len() {
            while len > 0 && !chars_eq(query[i], query[len], match_case) {
                len = failure[len - 1];
            }
            if chars_eq(query[i], query[len], match_case) {
                len += 1;
            }
            failure[i] = len;
        }
        let mut chars = text.chars().peekable();
        let mut before: Option<char> = None;
        for _ in 0..skip {
            match chars.next() {
                Some(c) => before = Some(c),
                None => break,
            }
        }
        let mut recent = std::collections::VecDeque::new();
        if let Some(c) = before {
            recent.push_back(c);
        }
        let pending = chars.next();
        Self {
            chars,
            query,
            failure,
            match_case,
            index: skip,
            pending,
            recent,
            state: 0,
        }
    }
}

impl Iterator for HitIter<'_> {
    type Item = RawHit;

    fn next(&mut self) -> Option<RawHit> {
        let n = self.query.len();
        if n == 0 {
            return None;
        }
        loop {
            let c = self.pending.take()?;
            self.pending = self.chars.next();
            let index = self.index;
            self.index += 1;
            if self.recent.len() > n {
                self.recent.pop_front();
            }
            self.recent.push_back(c);
            while self.state > 0 && !chars_eq(c, self.query[self.state], self.match_case) {
                self.state = self.failure[self.state - 1];
            }
            if chars_eq(c, self.query[self.state], self.match_case) {
                self.state += 1;
            }
            if self.state == n {
                self.state = 0;
                // `recent` ends at the match's last character and holds at
                // most n + 1 characters; a full buffer means its front is
                // the character just before the match.
                let before = if self.recent.len() > n {
                    self.recent.front().copied()
                } else {
                    None
                };
                return Some(RawHit {
                    start: index + 1 - n,
                    before,
                    after: self.pending,
                });
            }
        }
    }
}

fn is_acceptable(hit: &RawHit, whole_word: bool) -> bool {
    if !whole_word {
        return true;
    }
    let before = hit.before.is_some_and(is_word_character);
    let after = hit.after.is_some_and(is_word_character);
    !before && !after
}

/// Finds the next match, or the previous one when `forward` is false.
/// Forward searches look at or after `from`; backward searches end at or before it.
/// Like XP Notepad, the search stops at the ends and does not wrap.
pub fn find(text: &str, options: &SearchOptions, from: usize) -> Option<MatchRange> {
    if options.query.is_empty() {
        return None;
    }
    let query = chars_vec(&options.query);
    let length = query.len();
    if options.forward {
        // The scan starts fresh at `from`, as the old search did: a match
        // that would overlap `from` from the left is not reported.
        let hits = HitIter::new(text, query, options.match_case, from);
        for hit in hits {
            if is_acceptable(&hit, options.whole_word) {
                return Some(MatchRange {
                    start: hit.start,
                    end: hit.start + length,
                });
            }
        }
        None
    } else {
        let mut previous = None;
        for hit in HitIter::new(text, query, options.match_case, 0) {
            if hit.start + length > from {
                break;
            }
            if is_acceptable(&hit, options.whole_word) {
                previous = Some(MatchRange {
                    start: hit.start,
                    end: hit.start + length,
                });
            }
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
    let query = chars_vec(&options.query);
    let length = query.len();
    let accepted: Vec<MatchRange> = HitIter::new(text, query, options.match_case, 0)
        .filter(|hit| is_acceptable(hit, options.whole_word))
        .map(|hit| MatchRange {
            start: hit.start,
            end: hit.start + length,
        })
        .collect();
    if accepted.is_empty() {
        return ReplaceAllResult {
            text: text.to_string(),
            count: 0,
        };
    }
    // One more pass copies the text between matches verbatim.
    let mut out = String::with_capacity(text.len());
    let mut next = accepted.iter().peekable();
    for (char_index, c) in text.chars().enumerate() {
        if let Some(hit) = next.peek() {
            if char_index == hit.start {
                out.push_str(replacement);
            }
            if char_index >= hit.start && char_index < hit.end {
                if char_index + 1 == hit.end {
                    next.next();
                }
                continue;
            }
        }
        out.push(c);
    }
    ReplaceAllResult {
        text: out,
        count: accepted.len(),
    }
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
    #[test]
    fn non_overlapping_and_from_restart() {
        // Raw matches never overlap: after a hit the scan resumes past it,
        // but a fresh search from inside a would-be match still finds it.
        let o = SearchOptions::new("aa", true, false, true);
        assert_eq!(find("aaa", &o, 0), Some(MatchRange { start: 0, end: 2 }));
        assert_eq!(find("aaa", &o, 1), Some(MatchRange { start: 1, end: 3 }));
        let r = replace_all("aaaaa", &o, "b");
        assert_eq!(r.text, "bba");
        assert_eq!(r.count, 2);
        // Whole word at both string edges, and neighbours past a `from`.
        let w = SearchOptions::new("cat", true, true, true);
        assert_eq!(find("cat", &w, 0), Some(MatchRange { start: 0, end: 3 }));
        assert_eq!(
            find("xcat cat", &w, 1),
            Some(MatchRange { start: 5, end: 8 })
        );
        assert_eq!(find("scat", &w, 1), None);
    }
    #[test]
    fn unicode_case_and_multibyte_offsets() {
        let o = SearchOptions::new("é", false, false, true);
        assert_eq!(find("xxÉy", &o, 0), Some(MatchRange { start: 2, end: 3 }));
        let r = replace_all("Éé", &o, "e");
        assert_eq!(r.text, "ee");
        assert_eq!(r.count, 2);
        let back = SearchOptions::new("é", false, false, false);
        assert_eq!(find("ÉxÉ", &back, 3), Some(MatchRange { start: 2, end: 3 }));
    }
    #[test]
    fn repetitive_input_stays_linear() {
        // FIND-017: the old O(n * m) scan needed ~10^9 comparisons here;
        // the KMP scan is linear, so this completes in milliseconds. The
        // assertion is on the result — a quadratic scan would still be
        // running when the test harness times out.
        let text = "a".repeat(1_000_000);
        let miss = SearchOptions::new(&format!("{}b", "a".repeat(999)), true, false, true);
        assert_eq!(find(&text, &miss, 0), None);
        let hit = SearchOptions::new(&"a".repeat(1_000), true, false, true);
        assert_eq!(
            find(&text, &hit, 500_000),
            Some(MatchRange {
                start: 500_000,
                end: 501_000
            })
        );
        let r = replace_all(&text, &hit, "b");
        assert_eq!(r.count, 1_000);
        assert_eq!(r.text.len(), 1_000);
    }
    #[test]
    fn empty_oversized_and_word_edges() {
        let o = SearchOptions::new("a", true, false, true);
        assert_eq!(find("", &o, 0), None);
        let long = SearchOptions::new("abc", true, false, true);
        assert_eq!(find("ab", &long, 0), None);
        // '_' and digits are word characters, so only the last "cat" counts.
        let w = SearchOptions::new("cat", true, true, true);
        assert_eq!(
            find("_cat cat_ cat", &w, 0),
            Some(MatchRange { start: 10, end: 13 })
        );
        let back = SearchOptions::new("cat", true, true, false);
        assert_eq!(
            find("cat scat cat", &back, 12),
            Some(MatchRange { start: 9, end: 12 })
        );
        // Inserted replacement text is never rescanned.
        let r = replace_all("a", &o, "aa");
        assert_eq!((r.text.as_str(), r.count), ("aa", 1));
        let r = replace_all("", &o, "x");
        assert_eq!((r.text.as_str(), r.count), ("", 0));
    }
}
