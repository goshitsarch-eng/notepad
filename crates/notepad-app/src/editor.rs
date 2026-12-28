//! The text editor: document model, rendering element, input handling.
//!
//! The whole document text is kept in one `String` with LF endings (the source of
//! truth for save, print, Find, Go To and the status bar). Only the lines on screen
//! are shaped, which keeps typing quick however large the file is — the GPUI
//! counterpart of the Godot build's windowed large-document mode. With word wrap on
//! and a large document the scroll bar works in line units, so its thumb is an
//! estimate, exactly as in the original.

use gpui::{
    fill, point, px, Bounds, ClipboardItem, Context, Element, ElementId, EntityInputHandler,
    FocusHandle, GlobalElementId, LayoutId, MouseButton, MouseDownEvent, MouseMoveEvent,
    MouseUpEvent, PaintQuad, Pixels, Point, ScrollEvent, ShapedLine, SharedString, Style, TextRun,
    UTF16Selection, Window,
};
use notepad_core::{EditHistory, EditorFont};
use std::ops::Range;
use unicode_segmentation::UnicodeSegmentation;

use crate::theme::Theme;

/// Tab stops are eight columns apart, as in XP.
pub const TAB_WIDTH: usize = 8;

pub struct EditorState {
    pub focus_handle: FocusHandle,
    text: String,
    line_starts: Vec<usize>,
    anchor: usize,
    head: usize,
    marked_range: Option<Range<usize>>,
    history: EditHistory,
    pub version: u64,
    pub word_wrap: bool,
    pub font: EditorFont,
    pub theme: Theme,
    /// First visible logical line.
    top_line: usize,
    /// Fractional row offset within `top_line` (soft-wrap rows).
    top_row: usize,
    scroll_left: Pixels,
    selecting: bool,
    caret_visible: bool,
    goal_x: Option<Pixels>,
    last_layout: Option<VisibleLayout>,
    last_bounds: Option<Bounds<Pixels>>,
    lines_per_wheel: usize,
    /// A (byte, char, UTF-16) triple known to name the same position, kept
    /// near the caret so offset conversions count only the text between
    /// the anchor and the target instead of rescanning from byte 0.
    offset_anchor: (usize, usize, usize),
}

/// Maps display (tab-expanded) byte offsets within one line back to source
/// byte offsets. Without tabs the display text *is* the source text and each
/// byte maps to the start of its character, so keeping the text (already
/// built for shaping) answers every query exactly — a per-byte table would
/// cost 8 bytes per byte on every frame for a huge single line.
enum SourceMap {
    Identity(std::sync::Arc<str>),
    /// display byte -> source byte offset within the line (len = display len + 1).
    Table(Vec<usize>),
}

impl SourceMap {
    fn at(&self, display: usize) -> usize {
        match self {
            SourceMap::Identity(text) => snap_to_boundary(text, display),
            SourceMap::Table(table) => table[display],
        }
    }

    fn get(&self, display: usize) -> Option<usize> {
        match self {
            SourceMap::Identity(text) => (display <= text.len()).then(|| self.at(display)),
            SourceMap::Table(table) => table.get(display).copied(),
        }
    }

    /// The source offset of the end sentinel (the line length).
    fn last(&self) -> usize {
        match self {
            SourceMap::Identity(text) => text.len(),
            SourceMap::Table(table) => table.last().copied().unwrap_or(0),
        }
    }

    /// First display index whose source offset is at least `source`.
    fn position_ge(&self, source: usize) -> Option<usize> {
        match self {
            // Entries are non-decreasing and the entry at a boundary equals
            // it, so the first index reaching `source` is the first
            // character boundary at or after it.
            SourceMap::Identity(text) => {
                if source > text.len() {
                    None
                } else {
                    let mut boundary = source;
                    while !text.is_char_boundary(boundary) {
                        boundary += 1;
                    }
                    Some(boundary)
                }
            }
            SourceMap::Table(table) => table.iter().position(|&s| s >= source),
        }
    }

    /// Last display index whose source offset equals `source`.
    fn rposition_eq(&self, source: usize) -> Option<usize> {
        match self {
            SourceMap::Identity(text) => {
                if source == text.len() {
                    Some(source)
                } else if source < text.len() && text.is_char_boundary(source) {
                    text[source..]
                        .chars()
                        .next()
                        .map(|c| source + c.len_utf8() - 1)
                } else {
                    None
                }
            }
            SourceMap::Table(table) => table.iter().rposition(|&s| s == source),
        }
    }
}

/// One shaped display row of a logical line (soft-wrap segment).
struct DisplayRow {
    /// Byte range in the *display* (tab-expanded) line text.
    display_range: Range<usize>,
    shaped: ShapedLine,
    to_source: std::sync::Arc<SourceMap>,
    /// Byte offset of the line start in the document.
    line_byte_start: usize,
}

struct VisibleLayout {
    rows: Vec<DisplayRow>,
    line_height: Pixels,
    caret: Option<PaintQuad>,
    max_line_width: Pixels,
}

/// Expands tabs to spaces up to the next 8-column stop, returning the display
/// text and the map from display bytes back to source bytes.
fn expand_tabs_mapped(line: &str) -> (String, SourceMap) {
    if !line.contains('\t') {
        return (line.to_string(), SourceMap::Identity(line.into()));
    }
    let mut out = String::new();
    let mut map: Vec<usize> = Vec::new();
    let mut column = 0usize;
    let mut source = 0usize;
    for c in line.chars() {
        if c == '\t' {
            let spaces = TAB_WIDTH - column % TAB_WIDTH;
            for _ in 0..spaces {
                out.push(' ');
                map.push(source);
            }
            column += spaces;
        } else {
            out.push(c);
            for _ in 0..c.len_utf8() {
                map.push(source);
            }
            column += 1;
        }
        source += c.len_utf8();
    }
    map.push(line.len());
    (out, SourceMap::Table(map))
}

/// Updates line starts in place after replacing `range` with `new_text`,
/// instead of copying the whole index on every keystroke: the starts inside
/// the replaced span are spliced out, the new ones spliced in, and only the
/// tail offsets shift by the length delta.
fn splice_line_starts(starts: &mut Vec<usize>, range: &Range<usize>, new_text: &str) {
    let line_of = |byte: usize| match starts.binary_search(&byte) {
        Ok(line) => line,
        Err(next) => next.saturating_sub(1),
    };
    let first_line = line_of(range.start);
    let last_old_line = line_of(range.end);
    let delta = new_text.len() as isize - (range.end - range.start) as isize;
    let inserted: Vec<usize> = new_text
        .bytes()
        .enumerate()
        .filter(|(_, b)| *b == b'\n')
        .map(|(i, _)| range.start + i + 1)
        .collect();
    let tail_start = first_line + 1 + inserted.len();
    starts.splice(first_line + 1..last_old_line + 1, inserted);
    if delta != 0 {
        for start in &mut starts[tail_start..] {
            *start = (*start as isize + delta) as usize;
        }
    }
}

/// The largest character-boundary offset in `text` at or before `offset`.
fn snap_to_boundary(text: &str, offset: usize) -> usize {
    let mut offset = offset.min(text.len());
    while offset > 0 && !text.is_char_boundary(offset) {
        offset -= 1;
    }
    offset
}

fn compute_line_starts(text: &str) -> Vec<usize> {
    let mut starts = vec![0usize];
    for (i, b) in text.bytes().enumerate() {
        if b == b'\n' {
            starts.push(i + 1);
        }
    }
    starts
}

impl EditorState {
    pub fn new(cx: &mut Context<Self>, font: EditorFont, word_wrap: bool, theme: Theme) -> Self {
        Self {
            focus_handle: cx.focus_handle(),
            text: String::new(),
            line_starts: vec![0],
            anchor: 0,
            head: 0,
            marked_range: None,
            history: EditHistory::default(),
            version: 0,
            word_wrap,
            font,
            theme,
            top_line: 0,
            top_row: 0,
            scroll_left: px(0.0),
            selecting: false,
            caret_visible: true,
            goal_x: None,
            last_layout: None,
            last_bounds: None,
            lines_per_wheel: 3,
            offset_anchor: (0, 0, 0),
        }
    }

    pub fn text(&self) -> &str {
        &self.text
    }
    /// (char, UTF-16) counts for `byte`, counted from the anchor.
    fn counts_from_anchor(&self, byte: usize) -> (usize, usize) {
        let byte = snap_to_boundary(&self.text, byte);
        let (anchor_byte, anchor_char, anchor_utf16) = self.offset_anchor;
        if byte >= anchor_byte {
            let slice = &self.text[anchor_byte..byte];
            (
                anchor_char + slice.chars().count(),
                anchor_utf16 + slice.chars().map(|c| c.len_utf16()).sum::<usize>(),
            )
        } else {
            let slice = &self.text[byte..anchor_byte];
            (
                anchor_char - slice.chars().count(),
                anchor_utf16 - slice.chars().map(|c| c.len_utf16()).sum::<usize>(),
            )
        }
    }

    fn char_of_byte_at(&self, byte: usize) -> usize {
        self.counts_from_anchor(byte).0
    }

    fn byte_of_char_at(&self, chars: usize) -> usize {
        let (anchor_byte, anchor_char, _) = self.offset_anchor;
        if chars >= anchor_char {
            let mut byte = anchor_byte;
            for c in self.text[anchor_byte..].chars().take(chars - anchor_char) {
                byte += c.len_utf8();
            }
            byte
        } else {
            let mut byte = anchor_byte;
            for c in self.text[..anchor_byte]
                .chars()
                .rev()
                .take(anchor_char - chars)
            {
                byte -= c.len_utf8();
            }
            byte
        }
    }

    /// Records an edit's effect on the counts and moves the anchor to just
    /// past the inserted text (where the caret normally lands). `counts_at_start`
    /// must come from `counts_from_anchor(range.start)` before the edit.
    fn note_edit(
        &mut self,
        range_start: usize,
        counts_at_start: (usize, usize),
        _removed: &str,
        inserted: &str,
    ) {
        let inserted_chars = inserted.chars().count();
        let inserted_utf16: usize = inserted.chars().map(|c| c.len_utf16()).sum();
        self.offset_anchor = (
            range_start + inserted.len(),
            counts_at_start.0 + inserted_chars,
            counts_at_start.1 + inserted_utf16,
        );
    }
    pub fn line_count(&self) -> usize {
        self.line_starts.len()
    }
    pub fn selected_range(&self) -> Range<usize> {
        self.anchor.min(self.head)..self.anchor.max(self.head)
    }
    pub fn has_selection(&self) -> bool {
        self.anchor != self.head
    }
    pub fn has_text(&self) -> bool {
        !self.text.is_empty()
    }
    pub fn can_undo(&self) -> bool {
        self.history.can_undo()
    }
    pub fn selected_text(&self) -> String {
        self.text[self.selected_range()].to_string()
    }
    /// 1-based (line, column in UTF-16 units) of the caret, for the status bar.
    pub fn caret_line_col(&self) -> (usize, usize) {
        let line = self.line_of_byte(self.head);
        let col = notepad_core::utf16_length(&self.text[self.line_starts[line]..self.head]) + 1;
        (line + 1, col)
    }
    /// Selection as character offsets (start, end).
    pub fn selection_chars(&self) -> (usize, usize) {
        let r = self.selected_range();
        (self.char_of_byte_at(r.start), self.char_of_byte_at(r.end))
    }

    pub fn line_of_byte(&self, byte: usize) -> usize {
        match self.line_starts.binary_search(&byte) {
            Ok(line) => line,
            Err(next) => next.saturating_sub(1),
        }
    }

    fn line_range(&self, line: usize) -> Range<usize> {
        let start = self.line_starts[line];
        let end = if line + 1 < self.line_starts.len() {
            self.line_starts[line + 1] - 1 // exclude '\n'
        } else {
            self.text.len()
        };
        start..end
    }

    /// Replaces the whole document (open/new). Undo history is cleared.
    pub fn set_document(&mut self, text: String, cx: &mut Context<Self>) {
        self.text = text.replace("\r\n", "\n");
        self.offset_anchor = (0, 0, 0);
        self.line_starts = compute_line_starts(&self.text);
        self.anchor = 0;
        self.head = 0;
        self.marked_range = None;
        self.history.clear();
        self.version += 1;
        self.top_line = 0;
        self.top_row = 0;
        self.scroll_left = px(0.0);
        self.last_layout = None;
        cx.notify();
    }

    /// Replaces the whole document as one undoable edit (Replace All).
    pub fn replace_document(&mut self, text: String, cx: &mut Context<Self>) {
        let now = notepad_storage::now_millis();
        let new_text = text.replace("\r\n", "\n");
        let old_text = std::mem::replace(&mut self.text, new_text.clone());
        self.offset_anchor = (0, 0, 0);
        self.history.record(0, &old_text, &new_text, true, now);
        self.line_starts = compute_line_starts(&self.text);
        // Old-document byte offsets are not valid positions in the new text:
        // clamping to its length can still leave the caret inside a
        // multibyte character, which panics the next time it is sliced.
        // Snap down to a character boundary and drop composition/scroll
        // state that referred to the old text.
        self.anchor = snap_to_boundary(&self.text, self.anchor);
        self.head = snap_to_boundary(&self.text, self.head);
        self.marked_range = None;
        self.top_line = self.top_line.min(self.line_starts.len().saturating_sub(1));
        self.top_row = 0;
        self.goal_x = None;
        self.version += 1;
        self.last_layout = None;
        cx.notify();
    }

    fn apply_edit(&mut self, range: Range<usize>, new_text: &str, whole: bool) {
        let removed = self.text[range.clone()].to_string();
        let counts_at_start = self.counts_from_anchor(range.start);
        let char_start = counts_at_start.0;
        splice_line_starts(&mut self.line_starts, &range, new_text);
        self.text.replace_range(range.clone(), new_text);
        self.note_edit(range.start, counts_at_start, &removed, new_text);
        self.history.record(
            char_start,
            &removed,
            new_text,
            whole,
            notepad_storage::now_millis(),
        );
        self.version += 1;
        self.last_layout = None;
    }

    /// Replaces the selection with `value` (typing, paste, Time/Date, delete).
    pub fn replace_selection(&mut self, value: &str, window: &Window, cx: &mut Context<Self>) {
        let range = self.selected_range();
        let clean = value.replace("\r\n", "\n");
        self.apply_edit(range.clone(), &clean, false);
        let caret = range.start + clean.len();
        self.anchor = caret;
        self.head = caret;
        self.marked_range = None;
        self.goal_x = None;
        self.caret_visible = true;
        self.ensure_caret_visible();
        window.notify_text_input_changed(&self.focus_handle);
        cx.notify();
    }

    pub fn undo(&mut self, window: &Window, cx: &mut Context<Self>) {
        let Some(entry) = self.history.take() else {
            return;
        };
        let start = self.byte_of_char_at(entry.start);
        let counts_at_start = self.counts_from_anchor(start);
        let end = start + entry.inserted.len();
        // Never slice mid-character, even if the document no longer matches
        // what this entry recorded (e.g. interim IME text): undoing a
        // slightly wrong range beats panicking in replace_range.
        let end = snap_to_boundary(&self.text, end.min(self.text.len())).max(start);
        let removed_now = self.text[start..end].to_string();
        splice_line_starts(&mut self.line_starts, &(start..end), &entry.removed);
        self.text.replace_range(start..end, &entry.removed);
        self.note_edit(start, counts_at_start, &removed_now, &entry.removed);
        self.version += 1;
        let caret = start + entry.removed.len();
        self.anchor = caret;
        self.head = caret;
        self.last_layout = None;
        self.ensure_caret_visible();
        window.notify_text_input_changed(&self.focus_handle);
        cx.notify();
    }

    pub fn select_range_chars(&mut self, start: usize, end: usize, cx: &mut Context<Self>) {
        self.anchor = self.byte_of_char_at(start);
        self.head = self.byte_of_char_at(end);
        self.ensure_caret_visible();
        cx.notify();
    }

    pub fn select_all(&mut self, window: &Window, cx: &mut Context<Self>) {
        self.anchor = 0;
        self.head = self.text.len();
        window.notify_text_selection_changed(&self.focus_handle);
        cx.notify();
    }

    pub fn go_to_line(&mut self, line_1based: usize, cx: &mut Context<Self>) {
        let line = line_1based
            .saturating_sub(1)
            .min(self.line_starts.len().saturating_sub(1));
        self.head = self.line_starts[line];
        self.anchor = self.head;
        self.ensure_caret_visible();
        cx.notify();
    }

    pub fn move_caret_to_end(&mut self) {
        self.head = self.text.len();
        self.anchor = self.head;
    }

    fn move_to(&mut self, offset: usize, window: &Window, cx: &mut Context<Self>) {
        self.head = offset.min(self.text.len());
        self.anchor = self.head;
        self.goal_x = None;
        self.caret_visible = true;
        self.ensure_caret_visible();
        window.notify_text_selection_changed(&self.focus_handle);
        cx.notify();
    }

    fn select_to(&mut self, offset: usize, window: &Window, cx: &mut Context<Self>) {
        self.head = offset.min(self.text.len());
        self.goal_x = None;
        self.caret_visible = true;
        self.ensure_caret_visible();
        window.notify_text_selection_changed(&self.focus_handle);
        cx.notify();
    }

    fn grapheme_before(&self, byte: usize) -> usize {
        // Grapheme clusters never span a line feed, so scanning from the
        // line start finds the same boundary without rescanning the prefix.
        let line_start = self.line_starts[self.line_of_byte(byte)];
        if byte == line_start {
            // The line feed itself is its own one-byte grapheme.
            return byte.saturating_sub(1);
        }
        self.text[line_start..byte]
            .grapheme_indices(true)
            .next_back()
            .map(|(i, _)| line_start + i)
            .unwrap_or(line_start)
    }
    fn grapheme_after(&self, byte: usize) -> usize {
        self.text[byte..]
            .grapheme_indices(true)
            .nth(1)
            .map(|(i, _)| byte + i)
            .unwrap_or(self.text.len())
    }
    fn word_before(&self, byte: usize) -> usize {
        // Start of the word the caret is in (or at the end of), else the
        // previous word's start — Godot TextEdit lands on word beginnings.
        let line = self.line_of_byte(byte);
        let mut result = if line > 0 {
            self.line_starts[line - 1]
        } else {
            0
        };
        // Previous line fallback: last word start there is found by the scan below
        // only within this line; when nothing matches, keep scanning upward lines.
        let mut scan_line = line;
        let mut limit = byte;
        loop {
            let r = self.line_range(scan_line);
            let mut found: Option<usize> = None;
            for (i, w) in self.text[r.clone()].unicode_word_indices() {
                let s = r.start + i;
                let e = s + w.len();
                if limit <= s {
                    break;
                }
                if limit <= e {
                    return s;
                }
                found = Some(s);
            }
            if let Some(f) = found {
                return f;
            }
            if scan_line == 0 {
                return result.min(byte);
            }
            scan_line -= 1;
            limit = self.text.len();
            result = self.line_starts[scan_line];
        }
    }
    fn word_after(&self, byte: usize) -> usize {
        // Start of the next word after the caret (crossing lines if needed).
        let mut scan_line = self.line_of_byte(byte);
        loop {
            let r = self.line_range(scan_line);
            for (i, w) in self.text[r.clone()].unicode_word_indices() {
                let s = r.start + i;
                let _ = w;
                if s > byte {
                    return s;
                }
            }
            if scan_line + 1 >= self.line_starts.len() {
                return self.text.len();
            }
            scan_line += 1;
        }
    }

    // ---- scrolling ----

    pub fn top_line(&self) -> usize {
        self.top_line
    }
    pub fn scroll_left(&self) -> Pixels {
        self.scroll_left
    }
    pub fn max_line_width(&self) -> Pixels {
        self.last_layout
            .as_ref()
            .map(|l| l.max_line_width)
            .unwrap_or(px(0.0))
    }
    /// Size of the editor's paint area at the last frame, if known yet.
    pub fn viewport_size(&self) -> Option<(Pixels, Pixels)> {
        self.last_bounds.map(|b| (b.size.width, b.size.height))
    }

    pub fn visible_lines_estimate(&self) -> usize {
        match (self.last_layout.as_ref(), self.last_bounds) {
            (Some(l), Some(b)) if l.line_height > px(0.0) => {
                ((b.size.height / l.line_height) as usize).max(1)
            }
            _ => 25,
        }
    }

    pub fn scroll_lines(&mut self, delta: isize, cx: &mut Context<Self>) {
        let max_top = self.line_starts.len().saturating_sub(1);
        let next = (self.top_line as isize + delta).clamp(0, max_top as isize) as usize;
        if next != self.top_line {
            self.top_line = next;
            self.top_row = 0;
            cx.notify();
        }
    }

    pub fn scroll_to_line(&mut self, line: usize, cx: &mut Context<Self>) {
        let max_top = self.line_starts.len().saturating_sub(1);
        self.top_line = line.min(max_top);
        self.top_row = 0;
        cx.notify();
    }

    pub fn set_scroll_left(&mut self, value: Pixels, cx: &mut Context<Self>) {
        self.scroll_left = value.max(px(0.0));
        cx.notify();
    }

    fn ensure_caret_visible(&mut self) {
        let line = self.line_of_byte(self.head);
        let visible = self.visible_lines_estimate();
        if line < self.top_line {
            self.top_line = line;
            self.top_row = 0;
        } else if line >= self.top_line + visible {
            self.top_line = line + 1 - visible;
            self.top_row = 0;
        }
    }

    // ---- pointer ----

    fn byte_for_position(&self, position: Point<Pixels>) -> usize {
        let (Some(layout), Some(bounds)) = (self.last_layout.as_ref(), self.last_bounds) else {
            return self.head;
        };
        if layout.rows.is_empty() {
            return 0;
        }
        let y = position.y - bounds.top();
        let row_index = if y < px(0.0) {
            0
        } else {
            ((y / layout.line_height) as usize).min(layout.rows.len() - 1)
        };
        let row = &layout.rows[row_index];
        let x = position.x - bounds.left()
            + if self.word_wrap {
                px(0.0)
            } else {
                self.scroll_left
            };
        let display_idx = row.shaped.closest_index_for_x(x.max(px(0.0)));
        let display_pos = row.display_range.start + display_idx;
        let source_in_line = row
            .to_source
            .get(display_pos)
            .unwrap_or_else(|| row.to_source.last());
        (row.line_byte_start + source_in_line).min(self.text.len())
    }

    pub fn on_mouse_down(
        &mut self,
        event: &MouseDownEvent,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        if event.button != MouseButton::Left {
            return;
        }
        window.focus(&self.focus_handle, cx);
        let byte = self.byte_for_position(event.position);
        match event.click_count {
            2 => {
                let (s, e) = self.word_at(byte);
                self.anchor = s;
                self.head = e;
                self.selecting = true;
            }
            n if n >= 3 => {
                let line = self.line_of_byte(byte);
                let r = self.line_range(line);
                self.anchor = r.start;
                self.head = r.end;
                self.selecting = true;
            }
            _ => {
                if event.modifiers.shift {
                    self.select_to(byte, window, cx);
                    self.selecting = true;
                    return;
                }
                self.move_to(byte, window, cx);
                self.selecting = true;
                return;
            }
        }
        self.caret_visible = true;
        window.notify_text_selection_changed(&self.focus_handle);
        cx.notify();
    }

    pub fn on_mouse_up(
        &mut self,
        _event: &MouseUpEvent,
        _window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        // Notify only on the selecting -> idle transition; a bare release
        // changes nothing and used to rebuild the whole window.
        if self.selecting {
            self.selecting = false;
            cx.notify();
        }
    }

    pub fn on_mouse_move(
        &mut self,
        event: &MouseMoveEvent,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        if self.selecting {
            let byte = self.byte_for_position(event.position);
            self.select_to(byte, window, cx);
        }
    }

    pub fn on_scroll_wheel(
        &mut self,
        event: &ScrollEvent,
        _window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let dy = event.delta.pixel_delta(px(16.0)).y;
        let lines = (-dy / px(16.0) * self.lines_per_wheel as f32) as isize;
        if lines != 0 {
            self.scroll_lines(lines, cx);
        }
        if !self.word_wrap {
            let dx = event.delta.pixel_delta(px(16.0)).x;
            if dx != px(0.0) {
                self.set_scroll_left(self.scroll_left - dx, cx);
            }
        }
    }

    fn word_at(&self, byte: usize) -> (usize, usize) {
        // Words never span a line feed, so the containing word (if any) is on
        // the caret's own line — no need to scan the whole document.
        let range = self.line_range(self.line_of_byte(byte));
        for (i, w) in self.text[range.clone()].unicode_word_indices() {
            let start = range.start + i;
            if byte >= start && byte <= start + w.len() {
                return (start, start + w.len());
            }
        }
        (byte, self.grapheme_after(byte))
    }

    pub fn set_caret_visible(&mut self, visible: bool, cx: &mut Context<Self>) {
        if self.caret_visible != visible {
            self.caret_visible = visible;
            cx.notify();
        }
    }
    pub fn caret_visible(&self) -> bool {
        self.caret_visible
    }
    // ---- keyboard movement ----

    fn vertical_target(&mut self, delta: isize) -> usize {
        // Move by display rows using the last layout when it covers the caret;
        // otherwise fall back to logical lines with the same byte column.
        if let Some(layout) = self.last_layout.as_ref() {
            let caret = self.head;
            let mut current: Option<(usize, Pixels)> = None;
            for (i, row) in layout.rows.iter().enumerate() {
                let row_start = row.line_byte_start + row.to_source.at(row.display_range.start);
                let row_end =
                    row.line_byte_start + row.to_source.get(row.display_range.end).unwrap_or(0);
                let is_last_row = i + 1 == layout.rows.len();
                if caret >= row_start
                    && (caret < row_end
                        || (caret == row_end && is_last_row)
                        || (caret == row_end && delta < 0))
                {
                    let src_in_line = caret - row.line_byte_start;
                    let disp = row
                        .to_source
                        .position_ge(src_in_line)
                        .unwrap_or(row.display_range.end);
                    let disp_in_row = disp.saturating_sub(row.display_range.start);
                    current = Some((i, row.shaped.x_for_index(disp_in_row)));
                    break;
                }
            }
            if let Some((row_idx, x_here)) = current {
                let goal = self.goal_x.unwrap_or(x_here);
                let target_idx = row_idx as isize + delta;
                if target_idx >= 0 && (target_idx as usize) < layout.rows.len() {
                    let row = &layout.rows[target_idx as usize];
                    let disp = row.shaped.closest_index_for_x(goal);
                    let display_pos = row.display_range.start + disp;
                    let src = row.to_source.get(display_pos).unwrap_or(0);
                    self.goal_x = Some(goal);
                    return (row.line_byte_start + src).min(self.text.len());
                }
            }
        }
        let line = self.line_of_byte(self.head);
        let col = self.head - self.line_starts[line];
        let target_line =
            (line as isize + delta).clamp(0, self.line_starts.len() as isize - 1) as usize;
        let r = self.line_range(target_line);
        let mut byte = (r.start + col).min(r.end);
        while byte > r.start && !self.text.is_char_boundary(byte) {
            byte -= 1;
        }
        byte
    }

    pub fn move_left(
        &mut self,
        select: bool,
        word: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let target = if !select && self.has_selection() && !word {
            self.selected_range().start
        } else if word {
            self.word_before(self.head)
        } else {
            self.grapheme_before(self.head)
        };
        if select {
            self.select_to(target, window, cx)
        } else {
            self.move_to(target, window, cx)
        }
    }
    pub fn move_right(
        &mut self,
        select: bool,
        word: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let target = if !select && self.has_selection() && !word {
            self.selected_range().end
        } else if word {
            self.word_after(self.head)
        } else {
            self.grapheme_after(self.head)
        };
        if select {
            self.select_to(target, window, cx)
        } else {
            self.move_to(target, window, cx)
        }
    }
    pub fn move_up(&mut self, select: bool, window: &mut Window, cx: &mut Context<Self>) {
        let target = self.vertical_target(-1);
        if select {
            self.head = target;
            self.ensure_caret_visible();
            window.notify_text_selection_changed(&self.focus_handle);
            cx.notify();
        } else {
            let goal = self.goal_x;
            self.move_to(target, window, cx);
            self.goal_x = goal;
        }
    }
    pub fn move_down(&mut self, select: bool, window: &mut Window, cx: &mut Context<Self>) {
        let target = self.vertical_target(1);
        if select {
            self.head = target;
            self.ensure_caret_visible();
            window.notify_text_selection_changed(&self.focus_handle);
            cx.notify();
        } else {
            let goal = self.goal_x;
            self.move_to(target, window, cx);
            self.goal_x = goal;
        }
    }
    pub fn move_home(
        &mut self,
        select: bool,
        document: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let target = if document {
            0
        } else {
            self.line_starts[self.line_of_byte(self.head)]
        };
        if select {
            self.select_to(target, window, cx)
        } else {
            self.move_to(target, window, cx)
        }
    }
    pub fn move_end(
        &mut self,
        select: bool,
        document: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let target = if document {
            self.text.len()
        } else {
            self.line_range(self.line_of_byte(self.head)).end
        };
        if select {
            self.select_to(target, window, cx)
        } else {
            self.move_to(target, window, cx)
        }
    }
    pub fn page_up(&mut self, select: bool, window: &mut Window, cx: &mut Context<Self>) {
        let page = self.visible_lines_estimate().saturating_sub(1).max(1) as isize;
        let mut target = self.head;
        for _ in 0..page {
            let saved = self.head;
            self.head = target;
            target = self.vertical_target(-1);
            self.head = saved;
            if target == saved {
                break;
            }
        }
        if select {
            self.select_to(target, window, cx)
        } else {
            self.move_to(target, window, cx)
        }
    }
    pub fn page_down(&mut self, select: bool, window: &mut Window, cx: &mut Context<Self>) {
        let page = self.visible_lines_estimate().saturating_sub(1).max(1) as isize;
        let mut target = self.head;
        for _ in 0..page {
            let saved = self.head;
            self.head = target;
            target = self.vertical_target(1);
            self.head = saved;
            if target == saved {
                break;
            }
        }
        if select {
            self.select_to(target, window, cx)
        } else {
            self.move_to(target, window, cx)
        }
    }

    pub fn backspace(&mut self, word: bool, window: &mut Window, cx: &mut Context<Self>) {
        if self.has_selection() {
            self.replace_selection("", window, cx);
            return;
        }
        let target = if word {
            self.word_before(self.head)
        } else {
            self.grapheme_before(self.head)
        };
        if target == self.head {
            window.play_system_bell();
            return;
        }
        self.anchor = target;
        self.replace_selection("", window, cx);
    }
    pub fn delete_forward(&mut self, word: bool, window: &mut Window, cx: &mut Context<Self>) {
        if self.has_selection() {
            self.replace_selection("", window, cx);
            return;
        }
        let target = if word {
            self.word_after(self.head)
        } else {
            self.grapheme_after(self.head)
        };
        if target == self.head {
            window.play_system_bell();
            return;
        }
        self.anchor = target;
        self.replace_selection("", window, cx);
    }

    pub fn cut(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if !self.has_selection() {
            return;
        }
        cx.write_to_clipboard(ClipboardItem::new_string(self.selected_text()));
        self.replace_selection("", window, cx);
    }
    pub fn copy(&mut self, cx: &mut Context<Self>) {
        if self.has_selection() {
            cx.write_to_clipboard(ClipboardItem::new_string(self.selected_text()));
        }
    }
    pub fn paste(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if let Some(text) = cx.read_from_clipboard().and_then(|item| item.text()) {
            self.replace_selection(&text, window, cx);
        }
    }

    // UTF-16 helpers for EntityInputHandler. Both count from the offset
    // anchor (kept near the caret), so IME queries stay local instead of
    // rescanning the document prefix on every call.
    fn offset_from_utf16(&self, offset: usize) -> usize {
        let (anchor_byte, _, anchor_utf16) = self.offset_anchor;
        if offset >= anchor_utf16 {
            let mut utf8 = anchor_byte;
            let mut utf16 = anchor_utf16;
            for c in self.text[anchor_byte..].chars() {
                if utf16 >= offset {
                    break;
                }
                utf16 += c.len_utf16();
                utf8 += c.len_utf8();
            }
            utf8
        } else {
            let mut utf8 = anchor_byte;
            let mut utf16 = anchor_utf16;
            for c in self.text[..anchor_byte].chars().rev() {
                if utf16 <= offset {
                    break;
                }
                utf16 -= c.len_utf16();
                utf8 -= c.len_utf8();
                if utf16 < offset {
                    // The offset fell inside this character (a surrogate
                    // pair): the forward scan rounded up past it, so do the same.
                    return utf8 + c.len_utf8();
                }
            }
            utf8
        }
    }
    fn offset_to_utf16(&self, offset: usize) -> usize {
        self.counts_from_anchor(offset).1
    }
    fn range_to_utf16(&self, range: &Range<usize>) -> Range<usize> {
        self.offset_to_utf16(range.start)..self.offset_to_utf16(range.end)
    }
    fn range_from_utf16(&self, range: &Range<usize>) -> Range<usize> {
        self.offset_from_utf16(range.start)..self.offset_from_utf16(range.end)
    }
}

impl EntityInputHandler for EditorState {
    fn text_for_range(
        &mut self,
        range_utf16: Range<usize>,
        actual_range: &mut Option<Range<usize>>,
        _window: &mut Window,
        _cx: &mut Context<Self>,
    ) -> Option<String> {
        let range = self.range_from_utf16(&range_utf16);
        actual_range.replace(self.range_to_utf16(&range));
        Some(self.text[range].to_string())
    }

    fn selected_text_range(
        &mut self,
        _ignore_disabled_input: bool,
        _window: &mut Window,
        _cx: &mut Context<Self>,
    ) -> Option<UTF16Selection> {
        Some(UTF16Selection {
            range: self.range_to_utf16(&self.selected_range()),
            reversed: self.head < self.anchor,
        })
    }

    fn set_selected_text_range(
        &mut self,
        range_utf16: Range<usize>,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let range = self.range_from_utf16(&range_utf16);
        self.anchor = range.start;
        self.head = range.end;
        window.notify_text_selection_changed(&self.focus_handle);
        cx.notify();
    }

    fn text_length_utf16(
        &mut self,
        _window: &mut Window,
        _cx: &mut Context<Self>,
    ) -> Option<usize> {
        Some(self.text.encode_utf16().count())
    }

    fn marked_text_range(
        &self,
        _window: &mut Window,
        _cx: &mut Context<Self>,
    ) -> Option<Range<usize>> {
        self.marked_range.as_ref().map(|r| self.range_to_utf16(r))
    }

    fn unmark_text(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.marked_range = None;
        window.notify_text_input_changed(&self.focus_handle);
        cx.notify();
    }

    fn replace_text_in_range(
        &mut self,
        range_utf16: Option<Range<usize>>,
        new_text: &str,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let range = range_utf16
            .as_ref()
            .map(|r| self.range_from_utf16(r))
            .or_else(|| self.marked_range.clone())
            .unwrap_or_else(|| self.selected_range());
        self.anchor = range.start;
        self.head = range.end;
        self.replace_selection(new_text, window, cx);
    }

    fn replace_and_mark_text_in_range(
        &mut self,
        range_utf16: Option<Range<usize>>,
        new_text: &str,
        new_selected_range_utf16: Option<Range<usize>>,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let range = range_utf16
            .as_ref()
            .map(|r| self.range_from_utf16(r))
            .or_else(|| self.marked_range.clone())
            .unwrap_or_else(|| self.selected_range());
        self.anchor = range.start;
        self.head = range.end;
        // Marked (IME) text replaces the range without an undo entry per keystroke.
        let clean = new_text.replace("\r\n", "\n");
        let start = range.start;
        let counts_at_start = self.counts_from_anchor(start);
        let removed = self.text[range.clone()].to_string();
        splice_line_starts(&mut self.line_starts, &range, &clean);
        self.text.replace_range(range, &clean);
        self.note_edit(start, counts_at_start, &removed, &clean);
        self.version += 1;
        self.marked_range = if clean.is_empty() {
            None
        } else {
            Some(start..start + clean.len())
        };
        let caret = match new_selected_range_utf16 {
            Some(sel) => {
                start + {
                    let within = clean.clone();
                    let mut utf8 = 0usize;
                    let mut utf16 = 0usize;
                    for c in within.chars() {
                        if utf16 >= sel.start {
                            break;
                        }
                        utf16 += c.len_utf16();
                        utf8 += c.len_utf8();
                    }
                    utf8
                }
            }
            None => start + clean.len(),
        };
        self.anchor = caret;
        self.head = caret;
        self.last_layout = None;
        window.notify_text_input_changed(&self.focus_handle);
        cx.notify();
    }

    fn bounds_for_range(
        &mut self,
        _range_utf16: Range<usize>,
        bounds: Bounds<Pixels>,
        _window: &mut Window,
        _cx: &mut Context<Self>,
    ) -> Option<Bounds<Pixels>> {
        // The IME candidate window belongs at the caret, not in a corner of
        // the whole editor: reuse the caret rectangle from the last layout
        // (before the first frame there is none, so fall back as before).
        Some(
            self.last_layout
                .as_ref()
                .and_then(|layout| layout.caret.as_ref())
                .map(|caret| caret.bounds)
                .unwrap_or(bounds),
        )
    }

    fn selection_bounds_for_range(
        &mut self,
        range_utf16: Range<usize>,
        bounds: Bounds<Pixels>,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) -> Vec<Bounds<Pixels>> {
        self.bounds_for_range(range_utf16, bounds, window, cx)
            .into_iter()
            .collect()
    }

    fn character_index_for_point(
        &mut self,
        point: Point<Pixels>,
        _window: &mut Window,
        _cx: &mut Context<Self>,
    ) -> Option<usize> {
        Some(self.offset_to_utf16(self.byte_for_position(point)))
    }
}

impl gpui::Focusable for EditorState {
    fn focus_handle(&self, _cx: &gpui::App) -> FocusHandle {
        self.focus_handle.clone()
    }
}

/// The editor is its own view so a caret blink or keystroke repaints just
/// this subtree; the app view re-renders only when chrome state changes
/// (see the `cx.observe` in `NotepadApp::new`).
impl gpui::Render for EditorState {
    fn render(&mut self, _window: &mut Window, cx: &mut Context<Self>) -> impl gpui::IntoElement {
        EditorElement::new(cx.entity())
    }
}

/// Greedy soft-wrap of one display line: break after the last fitting space,
/// or mid-word when there is none. Returns display-byte ranges (the breaking
/// space itself is skipped, as XP does).
fn wrap_display_line(shaped: &ShapedLine, text: &str, width: Pixels) -> Vec<Range<usize>> {
    if text.is_empty() {
        return std::iter::once(0..0).collect();
    }
    if shaped.width <= width {
        return std::iter::once(0..text.len()).collect();
    }
    let mut rows = Vec::new();
    let mut start = 0usize;
    loop {
        let rest = &text[start..];
        if rest.is_empty() {
            break;
        }
        let start_x = shaped.x_for_index(start);
        // Largest index whose x (relative to row start) fits.
        let mut fit = text.len();
        let mut idx = start;
        for (rel, _) in rest.char_indices() {
            let abs = start + rel;
            if shaped.x_for_index(abs) - start_x > width {
                fit = abs;
                break;
            }
            idx = abs;
        }
        let _ = idx;
        if fit >= text.len() {
            rows.push(start..text.len());
            break;
        }
        // Backtrack to the last space at or before `fit`.
        let mut cut = fit;
        let bytes = text.as_bytes();
        let mut space_at: Option<usize> = None;
        let mut i = start;
        while i < fit {
            if bytes[i] == b' ' {
                space_at = Some(i);
            }
            i += 1;
        }
        if let Some(sp) = space_at {
            if sp > start {
                cut = sp;
                rows.push(start..cut);
                start = sp + 1;
                continue;
            }
        }
        if cut <= start {
            cut = shaped
                .closest_index_for_x(start_x + width)
                .max(start + 1)
                .min(text.len());
            while cut < text.len() && !text.is_char_boundary(cut) {
                cut += 1;
            }
        }
        rows.push(start..cut);
        start = cut;
        if start >= text.len() {
            break;
        }
    }
    if rows.is_empty() {
        rows.push(0..text.len());
    }
    rows
}

pub struct EditorElement {
    pub editor: gpui::Entity<EditorState>,
}

impl EditorElement {
    pub fn new(editor: gpui::Entity<EditorState>) -> Self {
        Self { editor }
    }
}

pub struct EditorPrepaint {
    rows: Vec<(ShapedLine, Point<Pixels>)>,
    caret: Option<PaintQuad>,
    selection: Vec<PaintQuad>,
    focused: bool,
    caret_visible: bool,
}

impl Element for EditorElement {
    type RequestLayoutState = ();
    type PrepaintState = EditorPrepaint;

    fn id(&self) -> Option<ElementId> {
        None
    }
    fn source_location(&self) -> Option<&'static std::panic::Location<'static>> {
        None
    }

    fn request_layout(
        &mut self,
        _id: Option<&GlobalElementId>,
        _inspector_id: Option<&gpui::InspectorElementId>,
        window: &mut Window,
        cx: &mut gpui::App,
    ) -> (LayoutId, Self::RequestLayoutState) {
        let mut style = Style::default();
        style.size.width = gpui::relative(1.0).into();
        style.size.height = gpui::relative(1.0).into();
        (window.request_layout(style, [], cx), ())
    }

    fn prepaint(
        &mut self,
        _id: Option<&GlobalElementId>,
        _inspector_id: Option<&gpui::InspectorElementId>,
        bounds: Bounds<Pixels>,
        _state: &mut Self::RequestLayoutState,
        window: &mut Window,
        cx: &mut gpui::App,
    ) -> Self::PrepaintState {
        let ed = self.editor.read(cx);
        let font_size = px(ed.font.size_pixels() as f32 * ed.theme.scale);
        let line_height = font_size * 1.3;
        let theme = ed.theme;
        let text_color = theme.text();
        let selected = ed.selected_range();
        let caret_byte = ed.head;
        let focused = ed.focus_handle.is_focused(window);
        let word_wrap = ed.word_wrap;
        let scroll_left = if word_wrap { px(0.0) } else { ed.scroll_left };
        let top_line = ed.top_line;
        let top_row = ed.top_row;
        let font_family: SharedString = ed.font.family.clone().into();
        let bold = ed.font.style.is_bold();
        let italic = ed.font.style.is_italic();
        let total_lines = ed.line_starts.len();
        let max_rows = ((bounds.size.height / line_height) as usize) + 2;

        let run_for = |len: usize| TextRun {
            len,
            font: gpui::Font {
                family: font_family.clone(),
                features: gpui::FontFeatures::default(),
                weight: if bold {
                    gpui::FontWeight::BOLD
                } else {
                    gpui::FontWeight::NORMAL
                },
                style: if italic {
                    gpui::FontStyle::Italic
                } else {
                    gpui::FontStyle::Normal
                },
                fallbacks: None,
            },
            color: text_color,
            background_color: None,
            underline: None,
            strikethrough: None,
        };

        let mut display_rows: Vec<DisplayRow> = Vec::new();
        let mut paint_rows: Vec<(ShapedLine, Point<Pixels>)> = Vec::new();
        let mut max_line_width = px(0.0f32);
        let mut y = bounds.top();
        let mut line = top_line;
        let ts = window.text_system().clone();
        while line < total_lines && paint_rows.len() < max_rows {
            let lr = ed.line_range(line);
            let line_text = &ed.text[lr.clone()];
            let (display, map) = expand_tabs_mapped(line_text);
            let map = std::sync::Arc::new(map);
            let full = ts.shape_line(
                display.clone().into(),
                font_size,
                &[run_for(display.len())],
                None,
            );
            if full.width > max_line_width {
                max_line_width = full.width;
            }
            let ranges: Vec<Range<usize>> = if word_wrap {
                wrap_display_line(&full, &display, bounds.size.width)
            } else {
                std::iter::once(0..display.len()).collect()
            };
            for (row_idx, dr) in ranges.into_iter().enumerate() {
                if line == top_line && row_idx < top_row {
                    continue;
                }
                if paint_rows.len() >= max_rows {
                    break;
                }
                let row_text = &display[dr.clone()];
                let shaped = if dr.start == 0 && dr.end == display.len() {
                    full.clone()
                } else {
                    ts.shape_line(
                        row_text.to_string().into(),
                        font_size,
                        &[run_for(row_text.len())],
                        None,
                    )
                };
                paint_rows.push((shaped.clone(), point(bounds.left() - scroll_left, y)));
                display_rows.push(DisplayRow {
                    display_range: dr,
                    shaped,
                    to_source: map.clone(),
                    line_byte_start: lr.start,
                });
                y += line_height;
            }
            line += 1;
        }
        // Selection + caret quads.
        let mut selection_quads = Vec::new();
        let mut caret_quad = None;
        for (i, row) in display_rows.iter().enumerate() {
            let origin_y = bounds.top() + line_height * (i as f32);
            let row_src_start = row.line_byte_start + row.to_source.at(row.display_range.start);
            let row_src_end =
                row.line_byte_start + row.to_source.get(row.display_range.end).unwrap_or(0);
            if !selected.is_empty()
                && selected.end > row_src_start
                && selected.start < row_src_end.max(row_src_start)
            {
                let to_disp = |src_byte: usize| -> usize {
                    let in_line = src_byte.saturating_sub(row.line_byte_start);
                    row.to_source
                        .position_ge(in_line)
                        .unwrap_or(row.display_range.end)
                        .saturating_sub(row.display_range.start)
                };
                let s = selected.start.max(row_src_start);
                let e = selected.end.min(row_src_end);
                let x1 = row.shaped.x_for_index(to_disp(s));
                let x2 = row.shaped.x_for_index(to_disp(e));
                selection_quads.push(fill(
                    Bounds::from_corners(
                        point(bounds.left() - scroll_left + x1, origin_y),
                        point(bounds.left() - scroll_left + x2, origin_y + line_height),
                    ),
                    theme.highlight(),
                ));
            }
            if caret_byte >= row_src_start && caret_byte <= row_src_end {
                let in_line = caret_byte - row.line_byte_start;
                let disp = row
                    .to_source
                    .rposition_eq(in_line)
                    .unwrap_or(row.display_range.start);
                let in_row = disp.saturating_sub(row.display_range.start);
                let x = row.shaped.x_for_index(in_row);
                caret_quad = Some(fill(
                    Bounds::from_corners(
                        point(bounds.left() - scroll_left + x, origin_y),
                        point(
                            bounds.left() - scroll_left + x + px(1.0),
                            origin_y + line_height,
                        ),
                    ),
                    text_color,
                ));
            }
        }
        let caret_visible = ed.caret_visible;
        let layout = VisibleLayout {
            rows: display_rows,
            line_height,
            caret: caret_quad.clone(),
            max_line_width,
        };
        self.editor.update(cx, |ed, _| {
            ed.last_layout = Some(layout);
            ed.last_bounds = Some(bounds);
        });
        EditorPrepaint {
            rows: paint_rows,
            caret: caret_quad,
            selection: selection_quads,
            focused,
            caret_visible,
        }
    }

    fn paint(
        &mut self,
        _id: Option<&GlobalElementId>,
        _inspector_id: Option<&gpui::InspectorElementId>,
        bounds: Bounds<Pixels>,
        _state: &mut Self::RequestLayoutState,
        prepaint: &mut Self::PrepaintState,
        window: &mut Window,
        cx: &mut gpui::App,
    ) {
        let ed = self.editor.read(cx);
        let focus_handle = ed.focus_handle.clone();
        let theme = ed.theme;
        let line_height = px(ed.font.size_pixels() as f32 * ed.theme.scale) * 1.3;
        window.handle_input(
            &focus_handle,
            gpui::ElementInputHandler::new(bounds, self.editor.clone()),
            cx,
        );
        window.paint_quad(fill(bounds, theme.paper()));
        for quad in &prepaint.selection {
            window.paint_quad(quad.clone());
        }
        for (line, origin) in &prepaint.rows {
            let _ = line.paint(
                *origin,
                line_height,
                gpui::TextAlign::Left,
                None,
                window,
                cx,
            );
        }
        if prepaint.focused && prepaint.caret_visible {
            if let Some(caret) = &prepaint.caret {
                window.paint_quad(caret.clone());
            }
        }
    }
}

#[cfg(test)]
mod splice_tests {
    use super::*;

    #[test]
    fn splice_matches_full_rescan() {
        let cases: &[(&str, usize, usize, &str)] = &[
            ("abc\ndef\nghi", 0, 0, "x"),
            ("abc\ndef\nghi", 4, 4, "\n"),
            ("abc\ndef\nghi", 2, 6, "X\nY"),
            ("abc\ndef\nghi", 0, 11, "only"),
            ("abc", 3, 3, "\n\n"),
            ("a\nb", 1, 2, ""),
            ("a\nb\nc", 2, 4, "zz"),
            ("", 0, 0, "hi\nthere"),
        ];
        for (text, start, end, new_text) in cases {
            let mut got = compute_line_starts(text);
            splice_line_starts(&mut got, &(*start..*end), new_text);
            let mut edited = text.to_string();
            edited.replace_range(*start..*end, new_text);
            assert_eq!(
                got,
                compute_line_starts(&edited),
                "case {text:?} {start}..{end} +{new_text:?}"
            );
        }
    }

    #[test]
    fn identity_source_map_matches_the_built_table() {
        // FIND-018: lines without tabs answer map queries from the text
        // itself; every answer must equal the old per-byte table's.
        for line in ["hello", "a\u{e9}\u{1f600}b", "", "x"] {
            let mut table = Vec::new();
            let mut idx = 0;
            for c in line.chars() {
                for _ in 0..c.len_utf8() {
                    table.push(idx);
                }
                idx += c.len_utf8();
            }
            table.push(line.len());
            let map = SourceMap::Identity(line.into());
            for (disp, &expected) in table.iter().enumerate() {
                assert_eq!(map.at(disp), expected, "at {disp} in {line:?}");
                assert_eq!(map.get(disp), Some(expected));
            }
            assert_eq!(map.get(line.len() + 1), None);
            assert_eq!(map.last(), line.len());
            for src in 0..=line.len() + 1 {
                assert_eq!(
                    map.position_ge(src),
                    table.iter().position(|&s| s >= src),
                    "position_ge {src} in {line:?}"
                );
                assert_eq!(
                    map.rposition_eq(src),
                    table.iter().rposition(|&s| s == src),
                    "rposition_eq {src} in {line:?}"
                );
            }
        }
    }

    #[test]
    fn snap_keeps_offsets_on_char_boundaries() {
        // FIND-001: Replace All "x" -> "é" (2 bytes) left head=1 inside
        // "é"; caret_line_col then panicked slicing text[0..1].
        let text = "é";
        let head = snap_to_boundary(text, 1);
        assert_eq!(head, 0);
        assert!(head <= text.len() && text.is_char_boundary(head));
        // In-range boundaries and the end offset pass through untouched.
        assert_eq!(snap_to_boundary(text, 0), 0);
        assert_eq!(snap_to_boundary(text, 2), 2);
        assert_eq!(snap_to_boundary("aé😀", 99), "aé😀".len());
        assert_eq!(snap_to_boundary("aé😀", 4), 3);
        assert_eq!(snap_to_boundary("", 5), 0);
    }
}
