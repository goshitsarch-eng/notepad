//! The Notepad window: state and commands. The GPUI counterpart of
//! `NotepadViewModel` + `NotepadScreen`: document lifecycle, find/replace,
//! formatting, menus and dialogs, reaching files/settings/printing only through
//! the `notepad-storage` services.

use gpui::{prelude::*, px, Context, Entity, FocusHandle, Pixels, Point, Task, Window};
use notepad_core::{
    format_modified, EncodingChoice, FileEncoding, FileErrorKind, FileTypeFilter, NotepadSettings,
    SearchOptions,
};
use notepad_storage::{DirectoryEntry, DocumentRepository, FileSystem, JsonFileSettingsRepository};
use std::path::PathBuf;

use crate::editor::EditorState;
use crate::text_input::TextBox;
use crate::theme::Theme;

/// Documents longer than this many characters ask before they open.
pub const LARGE_DOCUMENT_CHARACTERS: usize = 16 * 1024 * 1024;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MessageIcon {
    Information,
    Warning,
    ErrorIcon,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Choice {
    Yes,
    No,
    Cancel,
    Ok,
}

impl Choice {
    pub fn label(self) -> &'static str {
        match self {
            Choice::Yes => "Yes",
            Choice::No => "No",
            Choice::Cancel => "Cancel",
            Choice::Ok => "OK",
        }
    }
}

/// What to do after a message box is answered.
#[derive(Debug, Clone)]
pub enum AfterMessage {
    Nothing,
    DiscardThen(Continuation),
    ConfirmReplace {
        path: PathBuf,
        encoding: FileEncoding,
        then_exit: bool,
    },
    AnsiWarning {
        path: PathBuf,
        encoding: FileEncoding,
        then_exit: bool,
    },
    ConfirmLarge {
        path: PathBuf,
        text: String,
        encoding: FileEncoding,
    },
}

#[derive(Debug, Clone)]
pub enum Continuation {
    New,
    OpenDialog,
    OpenPath {
        path: PathBuf,
        encoding: EncodingChoice,
    },
    Exit,
}

pub struct MessageState {
    pub title: String,
    pub text: String,
    pub icon: MessageIcon,
    pub choices: Vec<Choice>,
    pub after: AfterMessage,
}

pub struct FileDialogState {
    pub save: bool,
    pub directory: PathBuf,
    pub entries: Vec<DirectoryEntry>,
    pub error: Option<String>,
    pub selected: Option<usize>,
    pub name_box: Entity<TextBox>,
    pub filter_index: usize,
    /// Open: 0 = Detect automatically, 1.. = FileEncoding::all(). Save: 0..3.
    pub encoding_index: usize,
    pub then_exit: bool,
    pub list_scroll: usize,
}

pub struct FindPanel {
    pub replace: bool,
    pub find_box: Entity<TextBox>,
    pub replace_box: Entity<TextBox>,
    pub match_case: bool,
    pub whole_word: bool,
    pub down: bool,
}

pub struct FontState {
    pub family: String,
    pub style: notepad_core::FontFaceStyle,
    pub size_box: Entity<TextBox>,
    pub error: Option<String>,
}

pub struct PageSetupState {
    pub header_box: Entity<TextBox>,
    pub footer_box: Entity<TextBox>,
    pub left_box: Entity<TextBox>,
    pub right_box: Entity<TextBox>,
    pub top_box: Entity<TextBox>,
    pub bottom_box: Entity<TextBox>,
    pub error: Option<String>,
}

pub enum Modal {
    Message(MessageState),
    FileDialog(FileDialogState),
    GoTo { box_: Entity<TextBox> },
    Font(FontState),
    PageSetup(PageSetupState),
    About,
    Help { scroll: usize },
}

pub struct NotepadApp {
    pub focus_handle: FocusHandle,
    pub editor: Entity<EditorState>,
    pub documents: DocumentRepository,
    pub settings_repo: JsonFileSettingsRepository,
    pub file_system: FileSystem,
    pub settings: NotepadSettings,
    pub path: Option<PathBuf>,
    pub encoding: FileEncoding,
    pub(crate) clean_version: u64,
    pub(crate) modified_flag: bool,
    pub open_menu: Option<usize>,
    pub menu_highlight: Option<usize>,
    pub context_menu: Option<Point<Pixels>>,
    pub context_highlight: Option<usize>,
    pub menu_cue: bool,
    pub modal: Option<Modal>,
    pub(crate) modal_queue: Vec<Modal>,
    pub find: Option<FindPanel>,
    pub last_search: SearchOptions,
    pub clipboard_has_text: bool,
    pub(crate) exiting: bool,
    pub theme: Theme,
    pub(crate) drag_scrollbar: Option<ScrollbarDrag>,
    pub(crate) drag_hscrollbar: Option<HScrollbarDrag>,
    pub combo: Option<ComboKind>,
    /// Continuation to run after a save the user agreed to (discard prompt
    /// answered Yes). Cleared without running when the save is cancelled/fails.
    pub(crate) pending_after_save: Option<Continuation>,
    /// What the window chrome last rendered from the editor (version, caret
    /// line/col, selection, undo, has-text, scroll, line count, max width).
    /// The editor observe compares against it so a caret blink does not
    /// re-render the whole window.
    pub(crate) chrome_snapshot: ChromeSnapshot,
    /// Bumped whenever the shown document is replaced or another open
    /// starts, so a slow background read cannot land on a newer document.
    pub(crate) io_generation: u64,
    /// Bumped for every background save; completions apply in order.
    pub(crate) save_generation: u64,
    /// Highest save generation whose completion has been applied.
    pub(crate) finished_save_generation: u64,
    /// Tail of the background-save chain. Each save awaits the previous
    /// one, so renames on disk land in the order saves were requested.
    pub(crate) write_tail: Option<Task<()>>,
}

pub(crate) type ChromeSnapshot = (
    u64,
    usize,
    usize,
    bool,
    bool,
    bool,
    usize,
    usize,
    Pixels,
    Pixels,
);

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ComboKind {
    FileType,
    FileEncoding,
}

pub(crate) struct ScrollbarDrag {
    pub(crate) start_y: Pixels,
    pub(crate) start_top: usize,
    pub(crate) track_height: Pixels,
    pub(crate) total: usize,
}

pub(crate) struct HScrollbarDrag {
    pub(crate) start_x: Pixels,
    pub(crate) start_left: Pixels,
    pub(crate) track_width: Pixels,
    pub(crate) max_left: Pixels,
}

/// One background save's outcome, bundled for `finish_write`.
struct FinishedWrite {
    path: PathBuf,
    encoding: FileEncoding,
    then_exit: bool,
    saved_version: u64,
    result: Result<(), notepad_core::FileError>,
}

impl NotepadApp {
    pub fn new(
        window: &mut Window,
        cx: &mut Context<Self>,
        settings: NotepadSettings,
        settings_repo: JsonFileSettingsRepository,
    ) -> Self {
        let theme = Theme::with_scale(settings.dark_mode, settings.ui_scale);
        let editor =
            cx.new(|cx| EditorState::new(cx, settings.font.clone(), settings.word_wrap, theme));
        {
            let __h = (editor.read(cx)).focus_handle.clone();
            window.focus(&__h, cx)
        };
        // Re-render the window chrome (title/status/menus/scroll bars)
        // only when something it shows actually changed. The editor is a
        // child view and repaints itself on its own notifies, so the
        // 530ms caret blink no longer rebuilds the whole window.
        cx.observe(&editor, |this: &mut Self, editor, cx| {
            let (snapshot, modified) = {
                let ed = editor.read(cx);
                let (line, col) = ed.caret_line_col();
                (
                    (
                        ed.version,
                        line,
                        col,
                        ed.has_selection(),
                        ed.can_undo(),
                        ed.has_text(),
                        ed.top_line(),
                        ed.line_count(),
                        ed.scroll_left(),
                        ed.max_line_width(),
                    ),
                    ed.version != this.clean_version,
                )
            };
            this.modified_flag = modified;
            if snapshot != this.chrome_snapshot {
                this.chrome_snapshot = snapshot;
                cx.notify();
            }
        })
        .detach();
        Self {
            focus_handle: cx.focus_handle(),
            editor,
            documents: DocumentRepository::default(),
            settings_repo,
            file_system: FileSystem,
            settings,
            path: None,
            encoding: FileEncoding::Ansi,
            clean_version: 0,
            modified_flag: false,
            open_menu: None,
            menu_highlight: None,
            context_menu: None,
            context_highlight: None,
            menu_cue: false,
            modal: None,
            modal_queue: Vec::new(),
            find: None,
            last_search: SearchOptions::default(),
            clipboard_has_text: false,
            exiting: false,
            theme,
            drag_scrollbar: None,
            drag_hscrollbar: None,
            combo: None,
            pending_after_save: None,
            chrome_snapshot: (0, 0, 0, false, false, false, 0, 0, px(0.0), px(0.0)),
            io_generation: 0,
            save_generation: 0,
            finished_save_generation: 0,
            write_tail: None,
        }
    }

    pub fn file_name(&self) -> String {
        match &self.path {
            Some(p) => p
                .file_name()
                .map(|n| n.to_string_lossy().to_string())
                .unwrap_or_else(|| "Untitled".into()),
            None => "Untitled".into(),
        }
    }
    pub fn window_title(&self) -> String {
        format!("{} - Notepad", self.file_name())
    }
    pub fn is_modified(&self, cx: &Context<Self>) -> bool {
        self.editor.read(cx).version != self.clean_version || self.modified_flag
    }
    pub fn status_bar_visible(&self) -> bool {
        self.settings.status_bar_visible && !self.settings.word_wrap
    }

    pub(crate) fn persist(&mut self) {
        // Deliberately synchronous: the settings file is tiny, and saving
        // in call order matters — a queued background save could let an
        // older snapshot win the rename over a newer one.
        let _ = self.settings_repo.save(&self.settings);
    }

    pub(crate) fn sync_title(&self, window: &mut Window) {
        window.set_window_title(&self.window_title());
    }

    pub(crate) fn editor_version(&self, cx: &Context<Self>) -> u64 {
        self.editor.read(cx).version
    }

    // ---- modal plumbing ----

    pub(crate) fn show_modal(&mut self, modal: Modal, window: &mut Window, cx: &mut Context<Self>) {
        if self.modal.is_some() {
            self.modal_queue.push(modal);
            return;
        }
        self.present_modal(modal, window, cx);
    }

    pub(crate) fn present_modal(
        &mut self,
        modal: Modal,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        match &modal {
            Modal::GoTo { box_ } => {
                let __h = (box_.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            }
            Modal::FileDialog(d) => {
                let __h = (d.name_box.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            }
            Modal::Font(f) => {
                let __h = (f.size_box.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            }
            Modal::PageSetup(p) => {
                let __h = (p.header_box.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            }
            _ => {
                let __h = (self).focus_handle.clone();
                window.focus(&__h, cx)
            }
        }
        self.modal = Some(modal);
        cx.notify();
    }

    pub(crate) fn close_modal(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.modal = None;
        if !self.modal_queue.is_empty() {
            let next = self.modal_queue.remove(0);
            self.present_modal(next, window, cx);
        } else if let Some(find) = &self.find {
            {
                let __h = (find.find_box.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            };
            cx.notify();
        } else {
            {
                let __h = (self.editor.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            };
            cx.notify();
        }
    }

    pub(crate) fn message(
        &mut self,
        text: &str,
        icon: MessageIcon,
        choices: Vec<Choice>,
        after: AfterMessage,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        self.show_modal(
            Modal::Message(MessageState {
                title: "Notepad".into(),
                text: text.to_string(),
                icon,
                choices,
                after,
            }),
            window,
            cx,
        );
    }

    pub(crate) fn say_cannot_find(
        &mut self,
        query: &str,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        self.message(
            &format!("Cannot find \"{query}\""),
            MessageIcon::Information,
            vec![Choice::Ok],
            AfterMessage::Nothing,
            window,
            cx,
        );
    }

    // ---- document lifecycle ----

    pub(crate) fn set_document(
        &mut self,
        text: String,
        path: Option<PathBuf>,
        encoding: FileEncoding,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        // Whatever document this replaces, a background open still in
        // flight for the old one must not land on top of it.
        self.io_generation += 1;
        // A continuation queued for the replaced document must not run
        // against the new one if its save completes late.
        self.pending_after_save = None;
        self.editor
            .update(cx, |ed, cx| ed.set_document(text.clone(), cx));
        self.path = path;
        self.encoding = encoding;
        self.clean_version = self.editor_version(cx);
        self.modified_flag = false;
        self.sync_title(window);
        // In Windows XP Notepad, a file whose first line is exactly ".LOG"
        // automatically appends the current time and date when opened.
        if starts_with_log(&text) {
            let stamp = format!(
                "\n{}\n",
                notepad_core::format_time_date(&notepad_storage::now_local())
            );
            self.editor.update(cx, |ed, cx| {
                ed.move_caret_to_end();
                ed.replace_selection(&stamp, window, cx);
            });
        }
        cx.notify();
    }

    pub(crate) fn confirm_discard(
        &mut self,
        then: Continuation,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        if !self.is_modified(cx) {
            self.run_continuation(then, window, cx);
            return;
        }
        let text = format!(
            "The text in the {} file has changed.\n\nDo you want to save the changes?",
            self.file_name()
        );
        self.message(
            &text,
            MessageIcon::Warning,
            vec![Choice::Yes, Choice::No, Choice::Cancel],
            AfterMessage::DiscardThen(then),
            window,
            cx,
        );
    }

    pub(crate) fn run_continuation(
        &mut self,
        then: Continuation,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        match then {
            Continuation::New => {
                self.set_document(String::new(), None, FileEncoding::Ansi, window, cx)
            }
            Continuation::OpenDialog => self.open_file_dialog(window, cx),
            Continuation::OpenPath { path, encoding } => self.open_path(path, encoding, window, cx),
            Continuation::Exit => self.do_exit(window, cx),
        }
    }

    pub fn new_document(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.confirm_discard(Continuation::New, window, cx);
    }

    pub fn open_document(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.confirm_discard(Continuation::OpenDialog, window, cx);
    }

    pub fn on_files_dropped(
        &mut self,
        paths: Vec<PathBuf>,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        if let Some(first) = paths.into_iter().next() {
            self.confirm_discard(
                Continuation::OpenPath {
                    path: first,
                    encoding: EncodingChoice::Detect,
                },
                window,
                cx,
            );
        }
    }

    /// Opens a file directly (command line, drag and drop, Open dialog).
    /// The read/decode runs on a background executor so a large file on a
    /// slow filesystem cannot freeze the window; the result is applied
    /// only if no newer document replaced this one meanwhile.
    pub fn open_path(
        &mut self,
        path: PathBuf,
        encoding: EncodingChoice,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        self.io_generation += 1;
        let generation = self.io_generation;
        let documents = self.documents.clone();
        let read_path = path.clone();
        cx.spawn_in(window, async move |this, cx| {
            let result = cx
                .background_executor()
                .spawn(async move { documents.read(&read_path, encoding) })
                .await;
            let _ = this.update_in(cx, |view, window, cx| {
                if view.io_generation == generation {
                    view.finish_open(path, result, window, cx);
                }
            });
        })
        .detach();
    }

    fn finish_open(
        &mut self,
        path: PathBuf,
        result: Result<notepad_core::TextFile, notepad_core::FileError>,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        match result {
            Ok(file) => {
                let chars = file.text.chars().count();
                if chars > LARGE_DOCUMENT_CHARACTERS {
                    let millions = format!("{:.1}", chars as f64 / 1_000_000.0);
                    let name = path
                        .file_name()
                        .map(|n| n.to_string_lossy().to_string())
                        .unwrap_or_default();
                    self.message(
                        &format!("The file \"{name}\" is large ({millions} million characters).\n\nIt takes a while to open a file this size, and it uses a lot of memory.\n\nDo you want to open it anyway?"),
                        MessageIcon::Warning,
                        vec![Choice::Yes, Choice::No],
                        AfterMessage::ConfirmLarge { path, text: file.text, encoding: file.encoding },
                        window, cx,
                    );
                    return;
                }
                if let Some(dir) = path.parent() {
                    self.settings.last_directory = dir.to_string_lossy().to_string();
                    self.persist();
                }
                self.set_document(file.text, Some(path), file.encoding, window, cx);
            }
            Err(error) => {
                let name = path
                    .file_name()
                    .map(|n| n.to_string_lossy().to_string())
                    .unwrap_or_default();
                let reason = error.describe();
                let missing = error.kind == FileErrorKind::NotFound
                    || (reason.is_empty() && !self.file_system.file_exists(&path));
                let text = if missing {
                    format!("Cannot find \"{name}\". Make sure the path and file name are correct.")
                } else if reason.is_empty() {
                    format!("Cannot open \"{name}\".")
                } else {
                    format!("Cannot open \"{name}\".\n\n{reason}")
                };
                self.message(
                    &text,
                    MessageIcon::ErrorIcon,
                    vec![Choice::Ok],
                    AfterMessage::Nothing,
                    window,
                    cx,
                );
            }
        }
    }

    pub(crate) fn start_directory(&self) -> PathBuf {
        let last = &self.settings.last_directory;
        if !last.is_empty() {
            let p = PathBuf::from(last);
            if self.file_system.directory_exists(&p) {
                return p;
            }
        }
        if let Some(d) = self
            .path
            .as_ref()
            .and_then(|p| p.parent().map(|d| d.to_path_buf()))
        {
            return d;
        }
        self.file_system.home_directory()
    }

    pub(crate) fn make_file_dialog(
        &mut self,
        save: bool,
        then_exit: bool,
        cx: &mut Context<Self>,
    ) -> Modal {
        let dir = self.start_directory();
        let name_box = cx.new(|cx| TextBox::new(cx, self.theme));
        let suggested = if save {
            self.file_name()
        } else {
            String::new()
        };
        let dialog = FileDialogState {
            save,
            directory: dir,
            entries: Vec::new(),
            error: None,
            selected: None,
            name_box,
            filter_index: 0,
            encoding_index: if save {
                FileEncoding::all()
                    .iter()
                    .position(|e| *e == self.encoding)
                    .unwrap_or(0)
            } else {
                0
            },
            then_exit,
            list_scroll: 0,
        };
        // The listing fills in from the background once the dialog shows
        // (see refresh_file_list_async); a slow folder must not freeze it.
        let modal = Modal::FileDialog(dialog);
        if let Modal::FileDialog(d) = &modal {
            let input = d.name_box.clone();
            if !suggested.is_empty() && suggested != "Untitled" {
                // Set after creation; needs a window for notify, done in present step below.
                let _ = input;
            }
        }
        modal
    }

    /// Lists the open file dialog's folder on a background executor and
    /// applies the result if the dialog is still showing that folder.
    pub(crate) fn refresh_file_list_async(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let Some(Modal::FileDialog(dialog)) = &self.modal else {
            return;
        };
        let directory = dialog.directory.clone();
        let filter = if dialog.filter_index == 0 {
            FileTypeFilter::text_documents()
        } else {
            FileTypeFilter::all_files()
        };
        let file_system = self.file_system.clone();
        let list_dir = directory.clone();
        cx.spawn_in(window, async move |this, cx| {
            let result = cx
                .background_executor()
                .spawn(async move { file_system.list_directory(&list_dir, &filter) })
                .await;
            let _ = this.update_in(cx, |view, _window, cx| {
                if let Some(Modal::FileDialog(dialog)) = &mut view.modal {
                    if dialog.directory == directory {
                        Self::apply_file_list(dialog, result);
                        cx.notify();
                    }
                }
            });
        })
        .detach();
    }

    fn apply_file_list(
        dialog: &mut FileDialogState,
        result: Result<Vec<DirectoryEntry>, notepad_core::FileError>,
    ) {
        match result {
            Ok(entries) => {
                dialog.entries = entries;
                dialog.error = None;
            }
            Err(e) => {
                dialog.entries = Vec::new();
                let reason = e.describe();
                dialog.error = Some(if reason.is_empty() {
                    "This folder cannot be opened.".to_string()
                } else {
                    format!("This folder cannot be opened. {reason}.")
                });
            }
        }
        dialog.selected = None;
        dialog.list_scroll = 0;
    }

    pub(crate) fn open_file_dialog(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let modal = self.make_file_dialog(false, false, cx);
        self.show_modal(modal, window, cx);
        self.refresh_file_list_async(window, cx);
    }

    /// File > Save. Returns via dialogs when a path or a warning is needed.
    pub fn save(&mut self, then_exit: bool, window: &mut Window, cx: &mut Context<Self>) {
        match &self.path {
            Some(p) => {
                let p = p.clone();
                self.write_to(p, self.encoding, then_exit, window, cx);
            }
            None => self.save_as(then_exit, window, cx),
        }
    }

    pub fn save_as(&mut self, then_exit: bool, window: &mut Window, cx: &mut Context<Self>) {
        let modal = self.make_file_dialog(true, then_exit, cx);
        if let Modal::FileDialog(d) = &modal {
            let input = d.name_box.clone();
            let name = self.file_name();
            input.update(cx, |b, cx| {
                b.set_text(if name == "Untitled" { "" } else { &name }, window, cx)
            });
        }
        self.show_modal(modal, window, cx);
        self.refresh_file_list_async(window, cx);
    }

    pub(crate) fn write_to(
        &mut self,
        path: PathBuf,
        encoding: FileEncoding,
        then_exit: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        // XP warns before ANSI silently replaces characters Windows-1252 cannot hold.
        let text = self.editor.read(cx).text().to_string();
        if encoding == FileEncoding::Ansi && !notepad_core::can_encode_ansi(&text) {
            let name = path
                .file_name()
                .map(|n| n.to_string_lossy().to_string())
                .unwrap_or_default();
            self.message(
                &format!("{name}\nThis file contains Unicode characters which will be lost if\nyou save this file in the ANSI encoding.\nTo keep these characters, click Cancel, and then select\none of the Unicode options in the Encoding drop down list.\nContinue?"),
                MessageIcon::Warning,
                vec![Choice::Ok, Choice::Cancel],
                AfterMessage::AnsiWarning { path, encoding, then_exit },
                window, cx,
            );
            return;
        }
        self.do_write(path, encoding, then_exit, window, cx);
    }

    pub(crate) fn do_write(
        &mut self,
        path: PathBuf,
        encoding: FileEncoding,
        then_exit: bool,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        // The write runs in the background (temp file + fsync + rename can
        // block for a while on a slow disk). `saved_version` pins which
        // document state these bytes represent, so typing during the save
        // still leaves the document marked modified afterwards. Saves are
        // chained: each awaits the previous save before writing, because
        // the background executor is multi-threaded and two unchained
        // writes could rename over each other out of order, leaving stale
        // text on disk while the UI believes the newer save landed.
        let text = self.editor.read(cx).text().to_string();
        let saved_version = self.editor_version(cx);
        let io_generation = self.io_generation;
        self.save_generation += 1;
        let generation = self.save_generation;
        let documents = self.documents.clone();
        let write_path = path.clone();
        let previous = self.write_tail.take();
        self.write_tail = Some(cx.spawn_in(window, async move |this, cx| {
            if let Some(previous) = previous {
                previous.await;
            }
            let result = cx
                .background_executor()
                .spawn(async move { documents.write(&write_path, &text, encoding) })
                .await;
            let _ = this.update_in(cx, |view, window, cx| {
                if generation > view.finished_save_generation {
                    view.finished_save_generation = generation;
                    // A save for a since-replaced document has landed on
                    // disk, but path/clean state, continuations and exit
                    // now belong to the new document: apply nothing.
                    if view.io_generation == io_generation {
                        view.finish_write(
                            FinishedWrite {
                                path,
                                encoding,
                                then_exit,
                                saved_version,
                                result,
                            },
                            window,
                            cx,
                        );
                    }
                }
            });
        }));
    }

    fn finish_write(&mut self, done: FinishedWrite, window: &mut Window, cx: &mut Context<Self>) {
        let FinishedWrite {
            path,
            encoding,
            then_exit,
            saved_version,
            result,
        } = done;
        match result {
            Ok(()) => {
                if let Some(dir) = path.parent() {
                    self.settings.last_directory = dir.to_string_lossy().to_string();
                }
                self.path = Some(path);
                self.encoding = encoding;
                self.clean_version = saved_version;
                self.modified_flag = self.editor_version(cx) != saved_version;
                self.persist();
                self.sync_title(window);
                cx.notify();
                if let Some(then) = self.pending_after_save.take() {
                    // The agreed save finished; now do what was asked.
                    if self.modal.is_none() {
                        self.run_continuation(then, window, cx);
                    } else {
                        self.pending_after_save = Some(then);
                    }
                } else if then_exit {
                    self.do_exit(window, cx);
                }
            }
            Err(error) => {
                self.pending_after_save = None;
                let name = path
                    .file_name()
                    .map(|n| n.to_string_lossy().to_string())
                    .unwrap_or_default();
                let dir = path
                    .parent()
                    .map(|d| d.to_string_lossy().to_string())
                    .unwrap_or_default();
                let reason = error.describe();
                let suffix = if reason.is_empty() {
                    String::new()
                } else {
                    format!("\n\n{reason}")
                };
                self.message(
                    &format!("Cannot save \"{name}\" in \"{dir}\".{suffix}"),
                    MessageIcon::ErrorIcon,
                    vec![Choice::Ok],
                    AfterMessage::Nothing,
                    window,
                    cx,
                );
            }
        }
    }

    pub fn print_document(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        // Building the PDF and handing it to a viewer happens off the
        // foreground so printing a large document cannot freeze the window.
        let text = self.editor.read(cx).text().to_string();
        let name = self.file_name();
        let setup = self.settings.page_setup.clone();
        cx.spawn_in(window, async move |this, cx| {
            let failed = cx
                .background_executor()
                .spawn(
                    async move { notepad_storage::print_document(&text, &name, &setup).is_err() },
                )
                .await;
            if failed {
                let _ = this.update_in(cx, |view, window, cx| {
                    view.message(
                        "Notepad cannot print the document.",
                        MessageIcon::ErrorIcon,
                        vec![Choice::Ok],
                        AfterMessage::Nothing,
                        window,
                        cx,
                    );
                });
            }
        })
        .detach();
    }

    pub fn request_exit(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if self.exiting {
            return;
        }
        self.confirm_discard(Continuation::Exit, window, cx);
    }

    fn persist_window_bounds(&mut self, window: &Window) {
        if window.is_maximized() {
            return;
        }
        let bounds = window.bounds();
        self.settings.window_width = f32::from(bounds.size.width) as f64;
        self.settings.window_height = f32::from(bounds.size.height) as f64;
        self.settings.window_x = Some(f32::from(bounds.origin.x) as i64);
        self.settings.window_y = Some(f32::from(bounds.origin.y) as i64);
    }

    pub(crate) fn do_exit(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.exiting = true;
        self.persist_window_bounds(window);
        self.persist();
        cx.quit();
    }

    /// Window close button / Alt+F4: ask first when modified.
    pub fn should_close(&mut self, window: &mut Window, cx: &mut Context<Self>) -> bool {
        if self.exiting || !self.is_modified(cx) {
            if !self.exiting {
                self.persist_window_bounds(window);
                self.persist();
            }
            return true;
        }
        self.confirm_discard(Continuation::Exit, window, cx);
        false
    }

    // ---- message + file dialog answers ----

    pub(crate) fn answer_message(
        &mut self,
        choice: Option<Choice>,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) {
        let Some(Modal::Message(state)) = self.modal.take() else {
            return;
        };
        match state.after {
            AfterMessage::Nothing => self.close_modal(window, cx),
            AfterMessage::DiscardThen(then) => {
                match choice {
                    Some(Choice::Yes) => {
                        // Save first; the continuation runs only after the write
                        // actually succeeds (see do_write / pending_after_save).
                        // Cancelling Save As or the ANSI warning aborts it, as in
                        // the original where save() returning false stops the flow.
                        self.pending_after_save = Some(then);
                        if let Some(p) = self.path.clone() {
                            let encoding = self.encoding;
                            self.write_to(p, encoding, false, window, cx);
                        } else {
                            self.save_as(false, window, cx);
                        }
                    }
                    Some(Choice::No) => {
                        self.run_continuation(then, window, cx);
                        if self.modal.is_none() {
                            self.close_modal(window, cx);
                        }
                    }
                    _ => self.close_modal(window, cx),
                }
            }
            AfterMessage::ConfirmReplace {
                path,
                encoding,
                then_exit,
            } => {
                if choice == Some(Choice::Yes) {
                    self.write_to(path, encoding, then_exit, window, cx);
                } else {
                    // Declining the overwrite aborts the agreed save flow.
                    self.pending_after_save = None;
                }
                if self.modal.is_none() {
                    self.close_modal(window, cx);
                }
            }
            AfterMessage::AnsiWarning {
                path,
                encoding,
                then_exit,
            } => {
                if choice == Some(Choice::Ok) {
                    self.do_write(path, encoding, then_exit, window, cx);
                } else {
                    // Cancel at the ANSI warning aborts the agreed save flow.
                    self.pending_after_save = None;
                }
                if self.modal.is_none() {
                    self.close_modal(window, cx);
                }
            }
            AfterMessage::ConfirmLarge {
                path,
                text,
                encoding,
            } => {
                if choice == Some(Choice::Yes) {
                    if let Some(dir) = path.parent() {
                        self.settings.last_directory = dir.to_string_lossy().to_string();
                        self.persist();
                    }
                    self.set_document(text, Some(path), encoding, window, cx);
                }
                self.close_modal(window, cx);
            }
        }
    }

    pub(crate) fn file_dialog_confirm(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let Some(Modal::FileDialog(dialog)) = self.modal.take() else {
            return;
        };
        let typed = dialog.name_box.read(cx).text();
        // A list selection carries the entry's exact path: rebuilding it
        // from the (lossy) display name cannot open non-UTF-8 files. The
        // name box is filled from that display name on click, so it counts
        // as the selection whenever the text is empty or still matches it.
        let selected_path = match dialog.selected.and_then(|i| dialog.entries.get(i)) {
            Some(entry) if typed.trim().is_empty() || typed.trim() == entry.name.as_str() => {
                Some(entry.path.clone())
            }
            _ => None,
        };
        let name = if !typed.trim().is_empty() {
            typed.trim().to_string()
        } else if let Some(i) = dialog.selected {
            dialog
                .entries
                .get(i)
                .map(|e| e.name.clone())
                .unwrap_or_default()
        } else {
            String::new()
        };
        if name.is_empty() {
            self.modal = Some(Modal::FileDialog(dialog));
            window.play_system_bell();
            return;
        }
        let candidate = if let Some(path) = selected_path {
            path
        } else if PathBuf::from(&name).is_absolute() {
            PathBuf::from(&name)
        } else {
            dialog.directory.join(&name)
        };
        if self.file_system.directory_exists(&candidate) {
            let mut dialog = dialog;
            dialog.directory = candidate;
            dialog.entries = Vec::new();
            dialog.error = None;
            dialog.selected = None;
            dialog.list_scroll = 0;
            self.modal = Some(Modal::FileDialog(dialog));
            self.refresh_file_list_async(window, cx);
            cx.notify();
            return;
        }
        // With the Text Documents filter, an extensionless typed name gains
        // ".txt", as in the original dialog.
        let candidate =
            if dialog.save && dialog.filter_index == 0 && candidate.extension().is_none() {
                PathBuf::from(format!("{}.txt", candidate.to_string_lossy()))
            } else {
                candidate
            };
        if dialog.save {
            let encoding = FileEncoding::all()[dialog.encoding_index.min(3)];
            let then_exit = dialog.then_exit;
            let is_current = self.path.as_ref() == Some(&candidate);
            if !is_current && self.file_system.file_exists(&candidate) {
                let shown = candidate
                    .file_name()
                    .map(|n| n.to_string_lossy().to_string())
                    .unwrap_or_default();
                self.message(
                    &format!("{shown} already exists.\n\nDo you want to replace it?"),
                    MessageIcon::Warning,
                    vec![Choice::Yes, Choice::No],
                    AfterMessage::ConfirmReplace {
                        path: candidate,
                        encoding,
                        then_exit,
                    },
                    window,
                    cx,
                );
                return;
            }
            self.write_to(candidate, encoding, then_exit, window, cx);
            if self.modal.is_none() {
                self.close_modal(window, cx);
            }
        } else {
            let encoding = if dialog.encoding_index == 0 {
                EncodingChoice::Detect
            } else {
                EncodingChoice::Fixed(FileEncoding::all()[(dialog.encoding_index - 1).min(3)])
            };
            self.open_path(candidate, encoding, window, cx);
            if self.modal.is_none() {
                self.close_modal(window, cx);
            }
        }
    }

    // ---- find / replace / go to ----

    pub fn show_find(&mut self, replace: bool, window: &mut Window, cx: &mut Context<Self>) {
        {
            let ed = self.editor.read(cx);
            if ed.has_selection() {
                let selected = ed.selected_text();
                if !selected.contains('\n') {
                    self.last_search.query = selected;
                }
            }
        }
        if self.find.is_none() {
            let theme = self.theme;
            let find_box = cx.new(|cx| TextBox::new(cx, theme));
            let replace_box = cx.new(|cx| TextBox::new(cx, theme));
            self.find = Some(FindPanel {
                replace,
                find_box,
                replace_box,
                match_case: self.last_search.match_case,
                whole_word: self.last_search.whole_word,
                down: self.last_search.forward,
            });
        }
        if let Some(panel) = &mut self.find {
            panel.replace = replace;
            let input = panel.find_box.clone();
            let query = self.last_search.query.clone();
            input.update(cx, |b, cx| b.set_text(&query, window, cx));
            {
                let __h = (input.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            };
        }
        cx.notify();
    }

    pub fn close_find(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if self.find.take().is_some() {
            {
                let __h = (self.editor.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            };
            cx.notify();
        }
    }

    pub(crate) fn find_options(&self, cx: &Context<Self>) -> SearchOptions {
        match &self.find {
            Some(panel) => SearchOptions {
                query: panel.find_box.read(cx).text(),
                match_case: panel.match_case,
                whole_word: panel.whole_word,
                forward: panel.replace || panel.down,
            },
            None => self.last_search.clone(),
        }
    }

    pub fn find_next(
        &mut self,
        options: SearchOptions,
        window: &mut Window,
        cx: &mut Context<Self>,
    ) -> bool {
        if options.query.is_empty() {
            return false;
        }
        self.last_search = options.clone();
        // Search the borrowed text in place; the old code cloned the whole
        // document for every Find Next.
        let found = {
            let ed = self.editor.read(cx);
            let (sel_start, sel_end) = ed.selection_chars();
            let from = if options.forward { sel_end } else { sel_start };
            notepad_core::find(ed.text(), &options, from)
        };
        match found {
            Some(found) => {
                self.editor.update(cx, |ed, cx| {
                    ed.select_range_chars(found.start, found.end, cx)
                });
                cx.notify();
                true
            }
            None => {
                self.say_cannot_find(&options.query, window, cx);
                false
            }
        }
    }

    pub fn repeat_find(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        if self.last_search.query.is_empty() {
            // F3 with nothing searched yet opens Find, as in XP.
            self.show_find(false, window, cx);
            return;
        }
        let options = self.last_search.clone();
        self.find_next(options, window, cx);
    }

    pub fn replace_current(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let options = self.find_options(cx);
        if options.query.is_empty() {
            return;
        }
        let replacement = self
            .find
            .as_ref()
            .map(|p| p.replace_box.read(cx).text())
            .unwrap_or_default();
        self.last_search = options.clone();
        let selected = self.editor.read(cx).selected_text();
        if !selected.is_empty() {
            let mut probe = options.clone();
            probe.forward = true;
            if let Some(exact) = notepad_core::find(&selected, &probe, 0) {
                if exact.start == 0 && exact.end == selected.chars().count() {
                    self.editor
                        .update(cx, |ed, cx| ed.replace_selection(&replacement, window, cx));
                }
            }
        }
        self.find_next(options, window, cx);
        if let Some(panel) = &self.find {
            {
                let __h = (panel.find_box.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            };
        }
    }

    pub fn replace_all_matches(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let options = self.find_options(cx);
        if options.query.is_empty() {
            return;
        }
        let replacement = self
            .find
            .as_ref()
            .map(|p| p.replace_box.read(cx).text())
            .unwrap_or_default();
        self.last_search = options.clone();
        let result = {
            let ed = self.editor.read(cx);
            notepad_core::replace_all(ed.text(), &options, &replacement)
        };
        if result.count == 0 {
            self.say_cannot_find(&options.query, window, cx);
            return;
        }
        self.editor
            .update(cx, |ed, cx| ed.replace_document(result.text, cx));
        if let Some(panel) = &self.find {
            {
                let __h = (panel.find_box.read(cx)).focus_handle.clone();
                window.focus(&__h, cx)
            };
        }
        cx.notify();
    }

    pub fn show_go_to(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let (line, _) = self.editor.read(cx).caret_line_col();
        let box_ = cx.new(|cx| TextBox::new(cx, self.theme));
        box_.update(cx, |b, cx| b.set_text(&line.to_string(), window, cx));
        self.show_modal(Modal::GoTo { box_ }, window, cx);
    }

    // ---- format / view / help ----

    pub fn toggle_word_wrap(&mut self, cx: &mut Context<Self>) {
        self.settings.word_wrap = !self.settings.word_wrap;
        let wrap = self.settings.word_wrap;
        self.editor.update(cx, |ed, cx| {
            ed.word_wrap = wrap;
            cx.notify();
        });
        self.persist();
        cx.notify();
    }

    pub fn toggle_status_bar(&mut self, cx: &mut Context<Self>) {
        if self.settings.word_wrap {
            return;
        }
        self.settings.status_bar_visible = !self.settings.status_bar_visible;
        self.persist();
        cx.notify();
    }

    pub fn toggle_dark_mode(&mut self, cx: &mut Context<Self>) {
        self.settings.dark_mode = !self.settings.dark_mode;
        self.theme = Theme::with_scale(self.settings.dark_mode, self.settings.ui_scale);
        let theme = self.theme;
        self.editor.update(cx, |ed, cx| {
            ed.theme = theme;
            cx.notify();
        });
        self.persist();
        cx.notify();
    }

    pub fn show_font(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let size_box = cx.new(|cx| TextBox::new(cx, self.theme));
        let size = self.settings.font.size_points;
        size_box.update(cx, |b, cx| {
            // Points are shown as entered, including fractional sizes.
            let shown = if size.fract() == 0.0 {
                format!("{}", size as i64)
            } else {
                format!("{size}")
            };
            b.set_text(&shown, window, cx);
        });
        self.show_modal(
            Modal::Font(FontState {
                family: self.settings.font.family.clone(),
                style: self.settings.font.style,
                size_box,
                error: None,
            }),
            window,
            cx,
        );
    }

    pub fn show_page_setup(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let theme = self.theme;
        let make = |cx: &mut Context<NotepadApp>, value: &str, window: &mut Window| {
            let b = cx.new(|cx| TextBox::new(cx, theme));
            b.update(cx, |box_, cx| box_.set_text(value, window, cx));
            b
        };
        let ps = self.settings.page_setup.clone();
        let num = |v: f64| -> String {
            let s = format!("{v}");
            s
        };
        let state = PageSetupState {
            header_box: make(cx, &ps.header.clone(), window),
            footer_box: make(cx, &ps.footer.clone(), window),
            left_box: make(cx, &num(ps.left_inches), window),
            right_box: make(cx, &num(ps.right_inches), window),
            top_box: make(cx, &num(ps.top_inches), window),
            bottom_box: make(cx, &num(ps.bottom_inches), window),
            error: None,
        };
        self.show_modal(Modal::PageSetup(state), window, cx);
    }

    pub fn show_about(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.show_modal(Modal::About, window, cx);
    }
    pub fn show_help(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        self.show_modal(Modal::Help { scroll: 0 }, window, cx);
    }

    pub fn insert_time_date(&mut self, window: &mut Window, cx: &mut Context<Self>) {
        let stamp = notepad_core::format_time_date(&notepad_storage::now_local());
        self.editor
            .update(cx, |ed, cx| ed.replace_selection(&stamp, window, cx));
    }

    pub fn refresh_clipboard(&mut self, cx: &mut Context<Self>) {
        let available = cx
            .read_from_clipboard()
            .and_then(|i| i.text())
            .map(|t| !t.is_empty())
            .unwrap_or(false);
        if available != self.clipboard_has_text {
            self.clipboard_has_text = available;
            cx.notify();
        }
    }

    pub fn modified_text(&self, entry: &DirectoryEntry) -> String {
        format_modified(&notepad_storage::local_from_unix(entry.modified_unix))
    }
}

/// True when the document's first line is exactly `.LOG` (XP appends the
/// time and date then). A mere prefix — `.LOGFILE` — must not trigger it.
fn starts_with_log(text: &str) -> bool {
    text.lines().next() == Some(".LOG")
}

#[cfg(test)]
mod tests {
    use super::starts_with_log;

    #[test]
    fn log_marker_needs_the_whole_first_line() {
        assert!(starts_with_log(".LOG\n"));
        assert!(starts_with_log(".LOG"));
        assert!(!starts_with_log(".LOGFILE\n"));
        assert!(!starts_with_log(" .LOG\n"));
        assert!(!starts_with_log(""));
    }
}
