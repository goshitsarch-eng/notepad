//! The undo list. Adapted from `EditHistory`: the Godot version stores whole lines
//! because its large-document editor moves a window over the text; the Rust editor
//! shapes only visible lines, so entries store character ranges instead. The
//! user-visible rules are the same: typing/deleting runs join when they follow each
//! other closely (same direction, at most 64 characters, within 600 ms), at most 200
//! entries and 16M stored characters, oldest dropped first. There is no redo, as in XP.

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EditHistoryEntry {
    /// Character offset where the change started.
    pub start: usize,
    pub removed: String,
    pub inserted: String,
    /// True for a change of the whole document.
    pub whole: bool,
    pub time_ms: i64,
}

impl EditHistoryEntry {
    pub fn characters(&self) -> usize {
        self.removed.chars().count() + self.inserted.chars().count()
    }
}

#[derive(Debug, Clone)]
pub struct EditHistory {
    pub max_entries: usize,
    pub max_characters: usize,
    pub join_within_ms: i64,
    entries: Vec<EditHistoryEntry>,
    characters: usize,
}

impl Default for EditHistory {
    fn default() -> Self {
        Self {
            max_entries: 200,
            max_characters: 16 * 1024 * 1024,
            join_within_ms: 600,
            entries: Vec::new(),
            characters: 0,
        }
    }
}

impl EditHistory {
    pub const JOINABLE_CHARACTERS: i64 = 64;

    pub fn can_undo(&self) -> bool {
        !self.entries.is_empty()
    }
    pub fn size(&self) -> usize {
        self.entries.len()
    }

    /// Records that `removed` at character offset `start` was replaced by `inserted`.
    pub fn record(
        &mut self,
        start: usize,
        removed: &str,
        inserted: &str,
        whole: bool,
        now_ms: i64,
    ) {
        if removed == inserted {
            return;
        }
        if !whole && self.try_join(start, removed, inserted, now_ms) {
            return;
        }
        let entry = EditHistoryEntry {
            start,
            removed: removed.to_string(),
            inserted: inserted.to_string(),
            whole,
            time_ms: now_ms,
        };
        self.characters += entry.characters();
        self.entries.push(entry);
        self.trim();
    }

    fn try_join(&mut self, start: usize, removed: &str, inserted: &str, now_ms: i64) -> bool {
        let Some(last) = self.entries.last() else {
            return false;
        };
        if last.whole || now_ms - last.time_ms > self.join_within_ms {
            return false;
        }
        // Only single-line changes join, starting from what the last one made.
        if last.removed.contains('\n')
            || last.inserted.contains('\n')
            || removed.contains('\n')
            || inserted.contains('\n')
        {
            return false;
        }
        let (l_removed, l_inserted, l_start) =
            (last.removed.clone(), last.inserted.clone(), last.start);
        // The new edit must continue the run: forward typing appends after the previous
        // insertion; backspacing removes just before it.
        let continues_typing = start == l_start + l_inserted.chars().count() && removed.is_empty()
            || start == l_start && removed == l_inserted;
        let continues_deleting = start + removed.chars().count() == l_start && inserted.is_empty();
        if !continues_typing && !continues_deleting {
            // Same-position replacement chain (the Godot rule): this edit replaces exactly
            // the text the previous edit inserted.
            if start != l_start || removed != l_inserted {
                return false;
            }
        }
        let last_growth = l_inserted.chars().count() as i64 - l_removed.chars().count() as i64;
        let growth = inserted.chars().count() as i64 - removed.chars().count() as i64;
        if last_growth * growth <= 0 || (last_growth + growth).abs() > Self::JOINABLE_CHARACTERS {
            return false;
        }
        self.characters -= self.entries.last().map(|e| e.characters()).unwrap_or(0);
        let Some(last) = self.entries.last_mut() else {
            return false;
        };
        if continues_typing && removed.is_empty() && !l_inserted.is_empty() {
            last.inserted.push_str(inserted);
        } else if continues_deleting {
            let mut merged = removed.to_string();
            merged.push_str(&last.removed);
            last.removed = merged;
            last.start = start;
        } else {
            last.inserted = inserted.to_string();
        }
        last.time_ms = now_ms;
        self.characters += self.entries.last().map(|e| e.characters()).unwrap_or(0);
        true
    }

    /// Takes the newest entry off the list.
    pub fn take(&mut self) -> Option<EditHistoryEntry> {
        let entry = self.entries.pop()?;
        self.characters -= entry.characters();
        Some(entry)
    }

    pub fn clear(&mut self) {
        self.entries.clear();
        self.characters = 0;
    }

    fn trim(&mut self) {
        while self.entries.len() > 1
            && (self.entries.len() > self.max_entries || self.characters > self.max_characters)
        {
            let old = self.entries.remove(0);
            self.characters -= old.characters();
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn typing_joins_and_undoes() {
        let mut h = EditHistory::default();
        h.record(0, "", "h", false, 0);
        h.record(1, "", "i", false, 100);
        assert_eq!(h.size(), 1);
        let e = h.take().unwrap();
        assert_eq!(e.inserted, "hi");
        assert!(!h.can_undo());
    }
    #[test]
    fn separate_edits_stay_separate() {
        let mut h = EditHistory::default();
        h.record(0, "", "a", false, 0);
        h.record(0, "", "b", false, 5000); // too late to join
        assert_eq!(h.size(), 2);
        h.record(0, "x", "x", false, 5100); // no-op ignored
        assert_eq!(h.size(), 2);
    }
    #[test]
    fn backspacing_joins_backwards_and_breaks_do_not_join() {
        let mut h = EditHistory::default();
        h.record(5, "x", "", false, 0);
        h.record(4, "y", "", false, 100);
        assert_eq!(h.size(), 1);
        let e = h.take().unwrap();
        assert_eq!(
            (e.start, e.removed.as_str(), e.inserted.as_str()),
            (4, "yx", "")
        );
        // A whole-document entry never absorbs the next edit.
        let mut h = EditHistory::default();
        h.record(0, "old", "new", true, 0);
        h.record(3, "", "!", false, 100);
        assert_eq!(h.size(), 2);
        // Nor does an edit containing a line break join with its neighbour.
        let mut h = EditHistory::default();
        h.record(0, "", "a\n", false, 0);
        h.record(2, "", "b", false, 100);
        assert_eq!(h.size(), 2);
        assert_eq!(h.take().unwrap().inserted, "b");
        h.clear();
        assert!(!h.can_undo() && h.take().is_none());
    }
    #[test]
    fn trim_drops_the_oldest_entries_first() {
        let mut h = EditHistory {
            max_entries: 2,
            ..EditHistory::default()
        };
        h.record(0, "", "a", false, 0);
        h.record(0, "", "b", false, 5000);
        h.record(0, "", "c", false, 10000);
        assert_eq!(h.size(), 2);
        assert_eq!(h.take().unwrap().inserted, "c");
        assert_eq!(h.take().unwrap().inserted, "b");
        assert!(h.take().is_none());
        // The character budget trims the same way, but a single entry is
        // always kept however large it is.
        let mut h = EditHistory {
            max_characters: 3,
            ..EditHistory::default()
        };
        h.record(0, "", "ab", false, 0);
        h.record(0, "", "cd", false, 5000);
        assert_eq!(h.size(), 1);
        assert_eq!(h.take().unwrap().inserted, "cd");
        h.record(0, "", "0123456789", false, 10000);
        assert_eq!(h.size(), 1);
        assert_eq!(h.take().unwrap().inserted, "0123456789");
    }
}
