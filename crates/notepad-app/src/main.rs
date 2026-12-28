//! XP Notepad — Rust + GPUI port of the Godot/C++ application.
//!
//! A file can be passed as an argument: `xp-notepad notes.txt`. Windows XP
//! Notepad switches are supported: `/A <file>` (ANSI), `/W <file>` (Unicode),
//! `/P <file>` (print and exit), also `-a`, `-w`, `-p`, `--ansi`, `--unicode`,
//! `--print`.

mod actions;
mod app;
mod dialogs_render;
mod dispatch;
mod editor;
mod menus;
mod render;
mod text_input;
mod theme;
mod widgets;

use gpui::{
    point, px, size, App, AppContext, Bounds, KeyBinding, TitlebarOptions, WindowBounds,
    WindowOptions,
};
use gpui_platform::application;
use notepad_core::{EncodingChoice, FileEncoding, NotepadSettings};
use notepad_storage::JsonFileSettingsRepository;
use std::path::PathBuf;

use actions::*;
use app::NotepadApp;

struct CliOptions {
    path: Option<PathBuf>,
    encoding: EncodingChoice,
    print: bool,
}

/// Port of `NotepadMain::parse_command_line`.
/// Takes `OsString`s so a non-UTF-8 file name cannot panic the process
/// (`std::env::args` panics on such arguments); only ASCII switches are
/// matched as text, everything else stays an exact `PathBuf`.
fn parse_command_line(args: &[std::ffi::OsString]) -> CliOptions {
    let mut path: Option<PathBuf> = None;
    let mut encoding = EncodingChoice::Detect;
    let mut print = false;
    for argument in args {
        match argument.to_str().map(|s| s.to_lowercase()).as_deref() {
            Some("/a" | "-a" | "--ansi") => encoding = EncodingChoice::Fixed(FileEncoding::Ansi),
            Some("/w" | "-w" | "--unicode") => {
                encoding = EncodingChoice::Fixed(FileEncoding::Unicode)
            }
            Some("/p" | "-p" | "--print") => print = true,
            Some(other) => {
                if !other.starts_with('-') && path.is_none() {
                    // Godot passed the executable/arguments through; skip argv[0]-likes
                    // handled by the caller (first arg is the program name).
                    path = Some(PathBuf::from(argument));
                }
            }
            None => {
                // Not valid UTF-8, so not a switch: a file name to keep exact.
                if path.is_none() {
                    path = Some(PathBuf::from(argument));
                }
            }
        }
    }
    CliOptions {
        path,
        encoding,
        print,
    }
}

fn bind_keys(cx: &mut App) {
    cx.bind_keys([
        KeyBinding::new("ctrl-n", NewDocument, None),
        KeyBinding::new("ctrl-o", OpenDocument, None),
        KeyBinding::new("ctrl-s", SaveDocument, None),
        KeyBinding::new("ctrl-p", PrintDocument, None),
        KeyBinding::new("alt-f4", ExitApp, None),
        KeyBinding::new("ctrl-z", UndoEdit, None),
        KeyBinding::new("alt-backspace", UndoEdit, None),
        KeyBinding::new("ctrl-x", CutSel, None),
        KeyBinding::new("ctrl-c", CopySel, None),
        KeyBinding::new("ctrl-insert", CopySel, None),
        KeyBinding::new("ctrl-v", PasteClip, None),
        KeyBinding::new("shift-insert", PasteClip, None),
        KeyBinding::new("ctrl-a", SelectAllText, None),
        KeyBinding::new("ctrl-f", FindCmd, None),
        KeyBinding::new("f3", FindNextCmd, None),
        KeyBinding::new("ctrl-h", ReplaceCmd, None),
        KeyBinding::new("ctrl-g", GoToCmd, None),
        KeyBinding::new("f5", TimeDateCmd, None),
        KeyBinding::new("f1", HelpCmd, None),
        KeyBinding::new("left", MoveLeft, None),
        KeyBinding::new("right", MoveRight, None),
        KeyBinding::new("up", MoveUp, None),
        KeyBinding::new("down", MoveDown, None),
        KeyBinding::new("shift-left", SelectLeft, None),
        KeyBinding::new("shift-right", SelectRight, None),
        KeyBinding::new("shift-up", SelectUp, None),
        KeyBinding::new("shift-down", SelectDown, None),
        KeyBinding::new("ctrl-left", WordLeft, None),
        KeyBinding::new("ctrl-right", WordRight, None),
        KeyBinding::new("ctrl-shift-left", SelectWordLeft, None),
        KeyBinding::new("ctrl-shift-right", SelectWordRight, None),
        KeyBinding::new("home", HomeKey, None),
        KeyBinding::new("end", EndKey, None),
        KeyBinding::new("shift-home", SelectHome, None),
        KeyBinding::new("shift-end", SelectEnd, None),
        KeyBinding::new("ctrl-home", DocHome, None),
        KeyBinding::new("ctrl-end", DocEnd, None),
        KeyBinding::new("ctrl-shift-home", SelectDocHome, None),
        KeyBinding::new("ctrl-shift-end", SelectDocEnd, None),
        KeyBinding::new("pageup", PageUpKey, None),
        KeyBinding::new("pagedown", PageDownKey, None),
        KeyBinding::new("shift-pageup", SelectPageUp, None),
        KeyBinding::new("shift-pagedown", SelectPageDown, None),
        KeyBinding::new("backspace", BackspaceKey, None),
        KeyBinding::new("delete", DeleteKey, None),
        KeyBinding::new("ctrl-backspace", WordBackspace, None),
        KeyBinding::new("ctrl-delete", WordDelete, None),
        KeyBinding::new("enter", EnterKey, None),
        KeyBinding::new("tab", TabKey, None),
        KeyBinding::new("shift-tab", TabBackKey, None),
        KeyBinding::new("escape", EscapeKey, None),
        KeyBinding::new("shift-f10", ContextMenuKey, None),
        KeyBinding::new("alt-space", WindowMenuKey, None),
    ]);
}

/// `/P`: print the file and exit without a window. Returns false when the file
/// cannot be read or printed — the original then opens the window and shows
/// the "Cannot open" message instead, so the caller falls through to the GUI.
fn try_print(path: &std::path::Path, encoding: EncodingChoice, settings: &NotepadSettings) -> bool {
    let repo = notepad_storage::DocumentRepository::default();
    match repo.read(path, encoding) {
        Ok(file) => {
            let name = path
                .file_name()
                .map(|n| n.to_string_lossy().to_string())
                .unwrap_or_default();
            notepad_storage::print_document(&file.text, &name, &settings.page_setup).is_ok()
        }
        Err(_) => false,
    }
}

fn main() {
    let args: Vec<std::ffi::OsString> = std::env::args_os().skip(1).collect();
    let cli = parse_command_line(&args);
    let settings_repo = JsonFileSettingsRepository::standard(None, None, None);
    let settings = settings_repo.load();

    if cli.print {
        if let Some(path) = &cli.path {
            if try_print(path, cli.encoding, &settings) {
                return;
            }
            // Fall through and open the window; open_path shows why it failed.
        }
        // `/P` with no file opens an empty window, as in the original.
    }

    let initial_path = cli.path.clone();
    let initial_encoding = cli.encoding;
    application().run(move |cx: &mut App| {
        bind_keys(cx);
        let bounds = if settings.has_window_position() {
            Bounds {
                origin: point(
                    px(settings.window_x.unwrap_or(0) as f32),
                    px(settings.window_y.unwrap_or(0) as f32),
                ),
                size: size(
                    px(settings.window_width as f32),
                    px(settings.window_height as f32),
                ),
            }
        } else {
            Bounds::centered(
                None,
                size(
                    px(settings.window_width as f32),
                    px(settings.window_height as f32),
                ),
                cx,
            )
        };
        // Keep a restored window reachable: clamp it into the primary
        // display's usable area (the original grows it back on screen when
        // no display overlaps it enough).
        let bounds = match cx.primary_display() {
            Some(display) => {
                let usable = display.visible_bounds();
                let x = f32::from(bounds.origin.x).clamp(
                    f32::from(usable.left()),
                    (f32::from(usable.right()) - 80.0).max(f32::from(usable.left())),
                );
                let y = f32::from(bounds.origin.y).clamp(
                    f32::from(usable.top()),
                    (f32::from(usable.bottom()) - 48.0).max(f32::from(usable.top())),
                );
                Bounds {
                    origin: point(px(x), px(y)),
                    size: bounds.size,
                }
            }
            None => bounds,
        };
        let repo = settings_repo.clone();
        let initial_path = initial_path.clone();
        let open_task = cx.open_window(
            WindowOptions {
                window_bounds: Some(WindowBounds::Windowed(bounds)),
                titlebar: Some(TitlebarOptions {
                    title: Some("Untitled - Notepad".into()),
                    // The Luna caption is drawn by the app (client decorations).
                    appears_transparent: true,
                    ..Default::default()
                }),
                window_decorations: Some(gpui::WindowDecorations::Client),
                window_min_size: Some(size(
                    px(NotepadSettings::MINIMUM_WINDOW_WIDTH as f32),
                    px(NotepadSettings::MINIMUM_WINDOW_HEIGHT as f32),
                )),
                ..Default::default()
            },
            move |window, cx| {
                let view = cx.new(|cx| NotepadApp::new(window, cx, settings.clone(), repo));
                // Ask before closing with unsaved changes — registered now,
                // not after the startup task, so closing the window while
                // it is still opening cannot skip the prompt.
                let entity = view.clone();
                window.on_window_should_close(cx, move |window, cx| {
                    entity.update(cx, |view, cx| view.should_close(window, cx))
                });
                view
            },
        );
        cx.spawn(async move |cx| {
            let window = match open_task.await {
                Ok(window) => window,
                Err(error) => {
                    eprintln!("failed to open window: {error}");
                    return;
                }
            };
            let editor = match window.update(cx, |view, window, cx| {
                view.sync_title(window);
                if let Some(path) = initial_path.clone() {
                    view.open_path(path, initial_encoding, window, cx);
                }
                let __h = view.editor.read(cx).focus_handle.clone();
                window.focus(&__h, cx);
                view.editor.clone()
            }) {
                Ok(editor) => editor,
                Err(_) => return,
            };
            cx.update(|cx| cx.activate(true));
            // Caret blink: toggle roughly twice a second. The task holds
            // only a weak handle, so it ends as soon as the editor (and its
            // window) is gone instead of leaking for the process lifetime.
            let editor = editor.downgrade();
            loop {
                cx.background_executor()
                    .timer(std::time::Duration::from_millis(530))
                    .await;
                let keep_going = cx.update(|cx| match editor.upgrade() {
                    Some(editor) => editor.update(cx, |ed, cx| {
                        let next = !ed.caret_visible();
                        ed.set_caret_visible(next, cx);
                        true
                    }),
                    None => false,
                });
                if !keep_going {
                    break;
                }
            }
        })
        .detach();
    });
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_xp_switches() {
        let cli = parse_command_line(&["notes.txt".into()]);
        assert_eq!(cli.path, Some(PathBuf::from("notes.txt")));
        assert!(matches!(cli.encoding, EncodingChoice::Detect));
        let cli = parse_command_line(&["/A".into(), "a.txt".into()]);
        assert!(matches!(
            cli.encoding,
            EncodingChoice::Fixed(FileEncoding::Ansi)
        ));
        let cli = parse_command_line(&["-w".into(), "a.txt".into()]);
        assert!(matches!(
            cli.encoding,
            EncodingChoice::Fixed(FileEncoding::Unicode)
        ));
        let cli = parse_command_line(&["/P".into(), "a.txt".into()]);
        assert!(cli.print);
        let cli = parse_command_line(&[]);
        assert!(cli.path.is_none() && !cli.print);
    }

    #[test]
    fn non_utf8_file_names_do_not_panic_and_stay_exact() {
        // FIND-008: std::env::args() used to panic on this input.
        #[cfg(unix)]
        {
            use std::os::unix::ffi::OsStringExt;
            let raw = std::ffi::OsString::from_vec(b"bad-\xff.txt".to_vec());
            let cli = parse_command_line(std::slice::from_ref(&raw));
            assert_eq!(cli.path, Some(PathBuf::from(raw)));
            // Switches before it are still recognised.
            let cli = parse_command_line(&[
                "/A".into(),
                std::ffi::OsString::from_vec(b"bad-\xff.txt".to_vec()),
            ]);
            assert!(matches!(
                cli.encoding,
                EncodingChoice::Fixed(FileEncoding::Ansi)
            ));
            assert!(cli.path.is_some());
        }
    }
}
