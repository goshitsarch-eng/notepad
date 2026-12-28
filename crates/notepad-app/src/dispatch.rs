//! Keyboard/action dispatch: routes editing keys to the focused editor or text
//! box, runs menu commands, and drives menu/dialog keyboard navigation.

use gpui::{Context, Entity, KeyDownEvent, Window};

use crate::app::{Choice, Modal, NotepadApp};
use crate::menus::{build_context_menu, build_menus, mnemonic_of, Command};
use crate::text_input::TextBox;

impl NotepadApp {
    pub fn run_command(&mut self, command: Command, window: &mut Window, cx: &mut Context<Self>) {
        self.open_menu = None;
        self.context_menu = None;
        match command {
            Command::New => self.new_document(window, cx),
            Command::Open => self.open_document(window, cx),
            Command::Save => self.save(false, window, cx),
            Command::SaveAs => self.save_as(false, window, cx),
            Command::PageSetup => self.show_page_setup(window, cx),
            Command::Print => self.print_document(window, cx),
            Command::Exit => self.request_exit(window, cx),
            Command::Undo => self.editor.update(cx, |ed, cx| ed.undo(window, cx)),
            Command::Cut => self.editor.update(cx, |ed, cx| ed.cut(window, cx)),
            Command::Copy => self.editor.update(cx, |ed, cx| ed.copy(cx)),
            Command::Paste => self.editor.update(cx, |ed, cx| ed.paste(window, cx)),
            Command::Delete => self.editor.update(cx, |ed, cx| {
                if ed.has_selection() {
                    ed.replace_selection("", window, cx);
                }
            }),
            Command::Find => self.show_find(false, window, cx),
            Command::FindNext => self.repeat_find(window, cx),
            Command::Replace => self.show_find(true, window, cx),
            Command::GoTo => {
                if !self.settings.word_wrap {
                    self.show_go_to(window, cx);
                }
            }
            Command::SelectAll => self.editor.update(cx, |ed, cx| ed.select_all(window, cx)),
            Command::TimeDate => self.insert_time_date(window, cx),
            Command::WordWrap => self.toggle_word_wrap(cx),
            Command::Font => self.show_font(window, cx),
            Command::StatusBar => self.toggle_status_bar(cx),
            Command::DarkMode => self.toggle_dark_mode(cx),
            Command::HelpTopics => self.show_help(window, cx),
            Command::About => self.show_about(window, cx),
        }
        cx.notify();
    }

    /// The text box that currently has keyboard focus, if any.
    fn focused_textbox(&self, window: &Window, cx: &Context<Self>) -> Option<Entity<TextBox>> {
        let mut candidates: Vec<Entity<TextBox>> = Vec::new();
        if let Some(panel) = &self.find {
            candidates.push(panel.find_box.clone());
            candidates.push(panel.replace_box.clone());
        }
        match &self.modal {
            Some(Modal::GoTo { box_ }) => candidates.push(box_.clone()),
            Some(Modal::FileDialog(d)) => candidates.push(d.name_box.clone()),
            Some(Modal::Font(f)) => candidates.push(f.size_box.clone()),
            Some(Modal::PageSetup(p)) => {
                candidates.push(p.header_box.clone());
                candidates.push(p.footer_box.clone());
                candidates.push(p.left_box.clone());
                candidates.push(p.right_box.clone());
                candidates.push(p.top_box.clone());
                candidates.push(p.bottom_box.clone());
            }
            _ => {}
        }
        candidates
            .into_iter()
            .find(|b| b.read(cx).focus_handle.is_focused(window))
    }

    fn editor_focused(&self, window: &Window, cx: &Context<Self>) -> bool {
        self.editor.read(cx).focus_handle.is_focused(window)
    }

    /// True when a modal dialog owns the keyboard.
    pub fn modal_active(&self) -> bool {
        self.modal.is_some()
    }

    /// True while a menu-bar or context menu is open and owns the keyboard.
    pub fn menu_open(&self) -> bool {
        self.open_menu.is_some() || self.context_menu.is_some()
    }

    // ---- editing actions (routed by focus) ----

    pub fn act_left(
        &mut self,
        select: bool,
        word: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        // Bound keys reach these actions before `on_key_down` ever runs
        // (GPUI stops propagation), so menu navigation must happen here.
        if self.menu_open() {
            self.menu_key("left", window, cx);
            return;
        }
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.left(select, window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.move_left(select, word, window, cx));
        }
    }
    pub fn act_right(
        &mut self,
        select: bool,
        word: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        if self.menu_open() {
            self.menu_key("right", window, cx);
            return;
        }
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.right(select, window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.move_right(select, word, window, cx));
        }
    }
    pub fn act_up(&mut self, select: bool, window: &mut Window, cx: &mut Context<Self>) {
        if self.menu_open() {
            self.menu_key("up", window, cx);
            return;
        }
        if self.editor_focused(window, cx) && self.focused_textbox(window, cx).is_none() {
            self.editor
                .update(cx, |ed, cx| ed.move_up(select, window, cx));
        }
    }
    pub fn act_down(&mut self, select: bool, window: &mut Window, cx: &mut Context<Self>) {
        if self.menu_open() {
            self.menu_key("down", window, cx);
            return;
        }
        if self.editor_focused(window, cx) && self.focused_textbox(window, cx).is_none() {
            self.editor
                .update(cx, |ed, cx| ed.move_down(select, window, cx));
        }
    }
    pub fn act_home(
        &mut self,
        select: bool,
        document: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        if self.menu_open() {
            return;
        }
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.home(select, window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.move_home(select, document, window, cx));
        }
    }
    pub fn act_end(
        &mut self,
        select: bool,
        document: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        if self.menu_open() {
            return;
        }
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.end(select, window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.move_end(select, document, window, cx));
        }
    }
    pub fn act_page_up(&mut self, select: bool, window: &mut Window, cx: &mut Context<Self>) {
        if !self.menu_open() && self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.page_up(select, window, cx));
        }
    }
    pub fn act_page_down(&mut self, select: bool, window: &mut Window, cx: &mut Context<Self>) {
        if !self.menu_open() && self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.page_down(select, window, cx));
        }
    }
    pub fn act_backspace(&mut self, word: bool, window: &mut Window, cx: &mut Context<Self>) {
        if self.menu_open() {
            return;
        }
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.backspace(window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.backspace(word, window, cx));
        }
    }
    pub fn act_delete(&mut self, word: bool, window: &mut Window, cx: &mut Context<Self>) {
        if self.menu_open() {
            return;
        }
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.delete(window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.delete_forward(word, window, cx));
        }
    }
    // Clipboard/selection actions act on the focused text box, else on the
    // editor *only while it has focus*: behind a message modal focus sits
    // on the app handle, and these used to mutate the document anyway.
    pub fn act_select_all(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.select_all(window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor.update(cx, |ed, cx| ed.select_all(window, cx));
        }
    }
    pub fn act_cut(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.cut(window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor.update(cx, |ed, cx| ed.cut(window, cx));
        }
    }
    pub fn act_copy(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.copy(cx));
        } else if self.editor_focused(window, cx) {
            self.editor.update(cx, |ed, cx| ed.copy(cx));
        }
    }
    pub fn act_paste(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if let Some(b) = self.focused_textbox(window, cx) {
            b.update(cx, |b, cx| b.paste(window, cx));
        } else if self.editor_focused(window, cx) {
            self.editor.update(cx, |ed, cx| ed.paste(window, cx));
        }
    }
    pub fn act_undo(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        // Text boxes have no undo history; Ctrl+Z there must not reach
        // through to the document behind the Find panel.
        if self.focused_textbox(window, cx).is_none() && self.editor_focused(window, cx) {
            self.editor.update(cx, |ed, cx| ed.undo(window, cx));
        }
    }
    pub fn act_enter(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if self.menu_open() {
            self.menu_key("enter", window, cx);
        } else if self.modal_active() {
            self.dialog_default(window, cx);
        } else if self.find.is_some() && self.focused_textbox(window, cx).is_some() {
            let options = self.find_options_pub(cx);
            self.find_next(options, window, cx);
        } else if self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.replace_selection("\n", window, cx));
        }
    }
    pub fn act_tab(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.act_tab_dir(true, window, cx);
    }

    pub fn act_tab_back(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.act_tab_dir(false, window, cx);
    }

    fn act_tab_dir(&mut self, forward: bool, window: &mut Window, cx: &mut Context<Self>) {
        if self.modal_active() || self.find.is_some() {
            self.cycle_dialog_focus(forward, window, cx);
        } else if !self.menu_open() && self.editor_focused(window, cx) {
            self.editor
                .update(cx, |ed, cx| ed.replace_selection("\t", window, cx));
        }
    }

    fn cycle_dialog_focus(&mut self, forward: bool, window: &mut Window, cx: &mut Context<Self>) {
        let mut handles: Vec<gpui::FocusHandle> = Vec::new();
        if let Some(panel) = &self.find {
            handles.push(panel.find_box.read(cx).focus_handle.clone());
            if panel.replace {
                handles.push(panel.replace_box.read(cx).focus_handle.clone());
            }
        }
        match &self.modal {
            Some(Modal::GoTo { box_ }) => handles.push(box_.read(cx).focus_handle.clone()),
            Some(Modal::FileDialog(d)) => handles.push(d.name_box.read(cx).focus_handle.clone()),
            Some(Modal::Font(f)) => handles.push(f.size_box.read(cx).focus_handle.clone()),
            Some(Modal::PageSetup(p)) => {
                handles.push(p.header_box.read(cx).focus_handle.clone());
                handles.push(p.footer_box.read(cx).focus_handle.clone());
                handles.push(p.left_box.read(cx).focus_handle.clone());
                handles.push(p.right_box.read(cx).focus_handle.clone());
                handles.push(p.top_box.read(cx).focus_handle.clone());
                handles.push(p.bottom_box.read(cx).focus_handle.clone());
            }
            _ => {}
        }
        if handles.is_empty() {
            return;
        }
        let current = handles.iter().position(|h| h.is_focused(window));
        let next = handles[next_focus_index(current, handles.len(), forward)].clone();
        window.focus(&next, cx);
    }

    pub fn find_options_pub(&self, cx: &Context<Self>) -> notepad_core::SearchOptions {
        match &self.find {
            Some(panel) => notepad_core::SearchOptions {
                query: panel.find_box.read(cx).text(),
                match_case: panel.match_case,
                whole_word: panel.whole_word,
                forward: panel.replace || panel.down,
            },
            None => self.last_search.clone(),
        }
    }

    // ---- dialog default button / escape ----

    pub fn dialog_default(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        match &self.modal {
            Some(Modal::Message(state)) => {
                let first = state.choices.first().copied();
                self.answer_message(first, window, cx);
            }
            Some(Modal::FileDialog(_)) => self.file_dialog_confirm(window, cx),
            Some(Modal::GoTo { .. }) => self.go_to_confirm(window, cx),
            Some(Modal::Font(_)) => self.font_confirm(window, cx),
            Some(Modal::PageSetup(_)) => self.page_setup_confirm(window, cx),
            Some(Modal::About) | Some(Modal::Help { .. }) => self.close_modal(window, cx),
            None => {}
        }
    }

    pub fn act_escape(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if self.context_menu.is_some() {
            self.context_menu = None;
            cx.notify();
            return;
        }
        if self.open_menu.is_some() {
            self.open_menu = None;
            cx.notify();
            return;
        }
        if self.modal_active() {
            match &self.modal {
                Some(Modal::Message(state)) => {
                    let cancel = if state.choices.contains(&Choice::Cancel) {
                        Some(Choice::Cancel)
                    } else if state.choices.contains(&Choice::No) {
                        Some(Choice::No)
                    } else if state.choices.contains(&Choice::Ok) {
                        Some(Choice::Ok)
                    } else {
                        None
                    };
                    self.answer_message(cancel, window, cx);
                }
                _ => {
                    // Escaping a dialog (e.g. Save As) aborts an agreed save flow.
                    self.pending_after_save = None;
                    self.close_modal(window, cx);
                }
            }
            return;
        }
        if self.find.is_some() {
            self.close_find(window, cx);
        }
    }

    fn go_to_confirm(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let Some(Modal::GoTo { box_ }) = &self.modal else {
            return;
        };
        let text = box_.read(cx).text();
        // Empty input does nothing and very long numbers go past the end,
        // as in the original dialog; anything else unparseable bells and
        // keeps the dialog instead of silently jumping to line 1.
        if text.trim().is_empty() {
            return;
        }
        let Some(line) = parse_go_to(&text) else {
            window.play_system_bell();
            return;
        };
        let _ = self.modal.take();
        self.editor
            .update(cx, |ed, cx| ed.go_to_line(line.max(1), cx));
        self.close_modal(window, cx);
    }

    fn font_confirm(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let Some(Modal::Font(state)) = self.modal.take() else {
            return;
        };
        let size_text = state.size_box.read(cx).text();
        let parsed = size_text.trim().parse::<f64>();
        match parsed {
            Ok(size)
                if (notepad_core::EditorFont::MINIMUM_SIZE_POINTS
                    ..=notepad_core::EditorFont::MAXIMUM_SIZE_POINTS)
                    .contains(&size) =>
            {
                self.settings.font = notepad_core::EditorFont {
                    family: state.family.clone(),
                    size_points: size,
                    style: state.style,
                };
                let font = self.settings.font.clone();
                self.editor.update(cx, |ed, cx| {
                    ed.font = font;
                    cx.notify();
                });
                self.persist();
                self.close_modal(window, cx);
            }
            _ => {
                let mut state = state;
                state.error = Some(format!(
                    "Enter a size from {} to {} points.",
                    notepad_core::EditorFont::MINIMUM_SIZE_POINTS as i64,
                    notepad_core::EditorFont::MAXIMUM_SIZE_POINTS as i64
                ));
                window.play_system_bell();
                self.modal = Some(Modal::Font(state));
                cx.notify();
            }
        }
    }

    fn page_setup_confirm(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let Some(Modal::PageSetup(state)) = self.modal.take() else {
            return;
        };
        let parse = |b: &Entity<TextBox>, cx: &Context<Self>| {
            b.read(cx).text().trim().parse::<f64>().unwrap_or(f64::NAN)
        };
        let entries = [
            state.left_box.read(cx).text(),
            state.top_box.read(cx).text(),
            state.right_box.read(cx).text(),
            state.bottom_box.read(cx).text(),
        ];
        if entries.iter().any(|e| e.trim().parse::<f64>().is_err()) {
            let mut state = state;
            state.error = Some("Enter each margin as a number of inches.".to_string());
            window.play_system_bell();
            self.modal = Some(Modal::PageSetup(state));
            cx.notify();
            return;
        }
        let setup = notepad_core::PageSetup {
            header: state.header_box.read(cx).text(),
            footer: state.footer_box.read(cx).text(),
            left_inches: parse(&state.left_box, cx),
            right_inches: parse(&state.right_box, cx),
            top_inches: parse(&state.top_box, cx),
            bottom_inches: parse(&state.bottom_box, cx),
        };
        let problem = setup.margin_problem();
        if problem.is_empty() {
            self.settings.page_setup = setup;
            self.persist();
            self.close_modal(window, cx);
        } else {
            let mut state = state;
            state.error = Some(problem.to_string());
            window.play_system_bell();
            self.modal = Some(Modal::PageSetup(state));
            cx.notify();
        }
    }

    // ---- menu keyboard ----

    /// Handles Alt+letter mnemonics and menu arrow keys. Returns true when handled.
    pub fn on_key_down(
        &mut self,
        event: &KeyDownEvent,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) -> bool {
        let key = event.keystroke.key.as_str();
        let alt = event.keystroke.modifiers.alt;
        if key == "f10" && !event.keystroke.modifiers.shift {
            // F10 toggles the first menu (keyboard cues).
            if self.open_menu.is_some() {
                self.open_menu = None;
            } else if !self.modal_active() {
                self.refresh_clipboard(cx);
                self.open_menu = Some(0);
                self.menu_highlight = Some(0);
                self.menu_cue = true;
            }
            cx.notify();
            return true;
        }
        if alt && key.chars().count() == 1 && !self.modal_active() {
            let wanted = key.chars().next().map(|c| c.to_ascii_lowercase());
            if let Some(wanted) = wanted {
                if let Some(open) = self.open_menu {
                    let menus = build_menus(self, cx);
                    if let Some(menu) = menus.get(open) {
                        if let Some(def) = menu.items.iter().find(|i| {
                            !i.separator && i.enabled && mnemonic_of(&i.label) == Some(wanted)
                        }) {
                            if let Some(cmd) = def.command {
                                self.run_command(cmd, window, cx);
                                return true;
                            }
                        }
                    }
                    self.open_menu = None;
                    cx.notify();
                    return true;
                }
                let menus = build_menus(self, cx);
                for (i, menu) in menus.iter().enumerate() {
                    if mnemonic_of(&menu.label) == Some(wanted) {
                        self.refresh_clipboard(cx);
                        self.open_menu = Some(i);
                        self.menu_highlight = Some(0);
                        cx.notify();
                        return true;
                    }
                }
                // Context menu mnemonics.
                if self.context_menu.is_some() {
                    let items = build_context_menu(self, cx);
                    if let Some(def) = items.iter().find(|i| {
                        !i.separator && i.enabled && mnemonic_of(&i.label) == Some(wanted)
                    }) {
                        if let Some(cmd) = def.command {
                            self.run_command(cmd, window, cx);
                            return true;
                        }
                    }
                }
            }
        }
        // Bound keys (arrows, Enter) never arrive here — the action layer
        // consumes them first — but unbound ones (Space) still can.
        if self.menu_open() {
            return self.menu_key(key, window, cx);
        }
        false
    }

    /// Arrow/Enter/Escape handling for whichever menu is open. Shared by
    /// `on_key_down` (unbound keys) and the `act_*` actions (bound keys,
    /// which GPUI dispatches before key listeners and stops there).
    /// Returns true when the key was consumed.
    pub fn menu_key(&mut self, key: &str, window: &mut Window, cx: &mut Context<Self>) -> bool {
        if let Some(open) = self.open_menu {
            let menus = build_menus(self, cx);
            let count = menus
                .get(open)
                .map(|m| m.items.iter().filter(|i| !i.separator).count())
                .unwrap_or(0);
            match key {
                "escape" => {
                    self.open_menu = None;
                    cx.notify();
                    return true;
                }
                "left" | "right" => {
                    if menus.is_empty() {
                        return true;
                    }
                    let delta: isize = if key == "left" { -1 } else { 1 };
                    self.open_menu = Some(step_index(open, menus.len(), delta));
                    self.menu_highlight = Some(0);
                    cx.notify();
                    return true;
                }
                "down" | "up" => {
                    let delta: isize = if key == "down" { 1 } else { -1 };
                    self.menu_highlight = Some(if count == 0 {
                        0
                    } else {
                        step_index(self.menu_highlight.unwrap_or(0), count, delta)
                    });
                    cx.notify();
                    return true;
                }
                "enter" | "space" => {
                    let idx = self.menu_highlight.unwrap_or(0);
                    if let Some(menu) = menus.get(open) {
                        if let Some(def) = menu.items.iter().filter(|i| !i.separator).nth(idx) {
                            if def.enabled {
                                if let Some(cmd) = def.command {
                                    self.run_command(cmd, window, cx);
                                    return true;
                                }
                            }
                        }
                    }
                    return true;
                }
                _ => return false,
            }
        }
        if self.context_menu.is_some() {
            let items = build_context_menu(self, cx);
            let count = items.iter().filter(|i| !i.separator).count();
            match key {
                "escape" => {
                    self.context_menu = None;
                    cx.notify();
                    return true;
                }
                "down" | "up" => {
                    let delta: isize = if key == "down" { 1 } else { -1 };
                    self.context_highlight = Some(if count == 0 {
                        0
                    } else {
                        step_index(self.context_highlight.unwrap_or(0), count, delta)
                    });
                    cx.notify();
                    return true;
                }
                "enter" | "space" => {
                    let idx = self.context_highlight.unwrap_or(0);
                    if let Some(def) = items.iter().filter(|i| !i.separator).nth(idx) {
                        if def.enabled {
                            if let Some(cmd) = def.command {
                                self.run_command(cmd, window, cx);
                                return true;
                            }
                        }
                    }
                    return true;
                }
                _ => return false,
            }
        }
        false
    }
}

/// Wrapping step within `count` entries (menu highlight / menu bar index).
fn step_index(current: usize, count: usize, delta: isize) -> usize {
    if count == 0 {
        return 0;
    }
    (current as isize + delta).rem_euclid(count as isize) as usize
}

/// Next dialog field for Tab / Shift+Tab: from no focus, Tab lands on the
/// first field and Shift+Tab on the last (the old code started at the second).
fn next_focus_index(current: Option<usize>, len: usize, forward: bool) -> usize {
    match (current, forward) {
        (Some(i), true) => (i + 1) % len,
        (Some(i), false) => (i + len - 1) % len,
        (None, true) => 0,
        (None, false) => len - 1,
    }
}

/// Parses the Go To line number. Empty or non-numeric input is `None` (the
/// dialog stays open and bells); very long numbers go past the end.
fn parse_go_to(text: &str) -> Option<usize> {
    let trimmed = text.trim();
    if trimmed.is_empty() {
        return None;
    }
    if trimmed.len() > 15 {
        // Only all-digit strings that long mean "past the end"; anything
        // else is invalid input, not a huge line number.
        return trimmed
            .chars()
            .all(|c| c.is_ascii_digit())
            .then_some(usize::MAX);
    }
    trimmed.parse::<usize>().ok()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn menu_steps_wrap_both_ways() {
        assert_eq!(step_index(0, 3, 1), 1);
        assert_eq!(step_index(2, 3, 1), 0);
        assert_eq!(step_index(0, 3, -1), 2);
        assert_eq!(step_index(0, 0, 1), 0);
    }

    #[test]
    fn tab_cycle_starts_at_the_first_field() {
        // FIND-027: with nothing focused the old cycle picked field two.
        assert_eq!(next_focus_index(None, 3, true), 0);
        assert_eq!(next_focus_index(None, 3, false), 2);
        assert_eq!(next_focus_index(Some(0), 3, true), 1);
        assert_eq!(next_focus_index(Some(0), 3, false), 2);
        assert_eq!(next_focus_index(Some(2), 3, true), 0);
    }

    #[test]
    fn go_to_input_parsing() {
        // FIND-027: invalid input used to jump silently to line 1.
        assert_eq!(parse_go_to(" 12 "), Some(12));
        assert_eq!(parse_go_to(""), None);
        assert_eq!(parse_go_to("abc"), None);
        assert_eq!(parse_go_to("1x"), None);
        assert_eq!(parse_go_to("9999999999999999"), Some(usize::MAX));
        assert_eq!(parse_go_to("999999999999999x"), None);
    }
}
