//! The Notepad menu bar, with items, shortcuts, and enabled/checked states that
//! follow the app. Port of `NotepadMenus`. A `&` marks the Alt mnemonic.

use gpui::Context;

use crate::app::NotepadApp;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Command {
    New,
    Open,
    Save,
    SaveAs,
    PageSetup,
    Print,
    Exit,
    Undo,
    Cut,
    Copy,
    Paste,
    Delete,
    Find,
    FindNext,
    Replace,
    GoTo,
    SelectAll,
    TimeDate,
    WordWrap,
    Font,
    StatusBar,
    DarkMode,
    HelpTopics,
    About,
}

#[derive(Debug, Clone)]
pub struct MenuItemDef {
    pub label: String,
    pub shortcut: String,
    pub enabled: bool,
    pub checked: bool,
    pub checkable: bool,
    pub separator: bool,
    pub command: Option<Command>,
}

fn item(label: &str, shortcut: &str, enabled: bool, command: Command) -> MenuItemDef {
    MenuItemDef {
        label: label.into(),
        shortcut: shortcut.into(),
        enabled,
        checked: false,
        checkable: false,
        separator: false,
        command: Some(command),
    }
}
fn check_item(label: &str, enabled: bool, checked: bool, command: Command) -> MenuItemDef {
    MenuItemDef {
        label: label.into(),
        shortcut: String::new(),
        enabled,
        checked,
        checkable: true,
        separator: false,
        command: Some(command),
    }
}
fn separator() -> MenuItemDef {
    MenuItemDef {
        label: String::new(),
        shortcut: String::new(),
        enabled: false,
        checked: false,
        checkable: false,
        separator: true,
        command: None,
    }
}

/// The visible text and mnemonic character of a `&`-marked label.
pub fn plain_label(label: &str) -> String {
    label
        .replace("&&", "\u{1}")
        .replace('&', "")
        .replace('\u{1}', "&")
}
pub fn mnemonic_of(label: &str) -> Option<char> {
    let mut chars = label.chars().peekable();
    while let Some(c) = chars.next() {
        if c == '&' {
            if let Some(&next) = chars.peek() {
                if next != '&' {
                    return Some(next.to_ascii_lowercase());
                }
                chars.next();
            }
        }
    }
    None
}

pub struct MenuDef {
    pub label: String,
    pub items: Vec<MenuItemDef>,
}

pub fn build_menus(app: &NotepadApp, cx: &Context<NotepadApp>) -> Vec<MenuDef> {
    let ed = app.editor.read(cx);
    let can_undo = ed.can_undo();
    let has_selection = ed.has_selection();
    let has_text = ed.has_text();
    drop(ed);
    let wrap = app.settings.word_wrap;
    vec![
        MenuDef {
            label: "&File".into(),
            items: vec![
                item("&New", "Ctrl+N", true, Command::New),
                item("&Open...", "Ctrl+O", true, Command::Open),
                item("&Save", "Ctrl+S", true, Command::Save),
                item("Save &As...", "", true, Command::SaveAs),
                separator(),
                item("Page Se&tup...", "", true, Command::PageSetup),
                item("&Print...", "Ctrl+P", true, Command::Print),
                separator(),
                item("E&xit", "", true, Command::Exit),
            ],
        },
        MenuDef {
            label: "&Edit".into(),
            items: vec![
                item("&Undo", "Ctrl+Z", can_undo, Command::Undo),
                separator(),
                item("Cu&t", "Ctrl+X", has_selection, Command::Cut),
                item("&Copy", "Ctrl+C", has_selection, Command::Copy),
                item("&Paste", "Ctrl+V", app.clipboard_has_text, Command::Paste),
                item("De&lete", "Del", has_selection, Command::Delete),
                separator(),
                item("&Find...", "Ctrl+F", true, Command::Find),
                item(
                    "Find &Next",
                    "F3",
                    !app.last_search.query.is_empty(),
                    Command::FindNext,
                ),
                item("&Replace...", "Ctrl+H", true, Command::Replace),
                item("&Go To...", "Ctrl+G", !wrap, Command::GoTo),
                separator(),
                item("Select &All", "Ctrl+A", has_text, Command::SelectAll),
                item("Time/&Date", "F5", true, Command::TimeDate),
            ],
        },
        MenuDef {
            label: "F&ormat".into(),
            items: vec![
                check_item("&Word Wrap", true, wrap, Command::WordWrap),
                item("&Font...", "", true, Command::Font),
            ],
        },
        MenuDef {
            label: "&View".into(),
            items: vec![
                check_item(
                    "&Status Bar",
                    !wrap,
                    app.settings.status_bar_visible,
                    Command::StatusBar,
                ),
                separator(),
                check_item(
                    "&Dark Mode",
                    true,
                    app.settings.dark_mode,
                    Command::DarkMode,
                ),
            ],
        },
        MenuDef {
            label: "&Help".into(),
            items: vec![
                item("&Help Topics", "F1", true, Command::HelpTopics),
                separator(),
                item("&About Notepad", "", true, Command::About),
            ],
        },
    ]
}

pub fn build_context_menu(app: &NotepadApp, cx: &Context<NotepadApp>) -> Vec<MenuItemDef> {
    let ed = app.editor.read(cx);
    let (can_undo, has_selection, has_text) = (ed.can_undo(), ed.has_selection(), ed.has_text());
    drop(ed);
    vec![
        item("&Undo", "", can_undo, Command::Undo),
        separator(),
        item("Cu&t", "", has_selection, Command::Cut),
        item("&Copy", "", has_selection, Command::Copy),
        item("&Paste", "", app.clipboard_has_text, Command::Paste),
        item("&Delete", "", has_selection, Command::Delete),
        separator(),
        item("Select &All", "", has_text, Command::SelectAll),
    ]
}
