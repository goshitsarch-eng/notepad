# Feature parity matrix

Statuses: Not started · In progress · Implemented · Tested (automated) ·
Verified (runtime evidence) · Blocked. "Evidence" names the test or run.

| ID | Category | Feature | Original | Rust | Status | Evidence |
|---|---|---|---|---|---|---|
| F-01 | Window | Title `name - Notepad` / `Untitled - Notepad` | view_model `window_title` | `app.rs` | Verified | smoke screenshot title |
| F-02 | Window | Min size 400×310, default 600×404, saved size/position | `NotepadSettings`, `main.cpp` | `main.rs`, settings | Implemented | settings.json written in smoke run |
| F-03 | Window | Custom Luna caption/frame: gradient caption, icon, min/max/close, drag move, edge resize, double-click zoom, Alt+Space window menu | `ui/core` frame/caption | `render.rs frame_wrap/caption_bar`, client decorations | Verified | Xvfb captures (light+dark); AT-SPI exposes Window menu/Minimize/Maximize/Close buttons; window menu via compositor `show_window_menu` |
| F-04 | Menus | File/Edit/Format/View/Help with XP order, shortcuts shown, checks, enabled states | `notepad_menus.cpp` | `menus.rs`+`render.rs` | Implemented | smoke screenshot (menu bar) |
| F-05 | Menus | Alt/F10 mnemonics, arrow navigation, Esc | screen keyboard | `dispatch.rs` | Implemented | — |
| F-06 | Menus | Editor context menu (right-click, Shift+F10) | `build_context_menu` | `render.rs` | Implemented | — |
| F-07 | Editing | Type/delete, grapheme + word movement, Home/End/PgUp/PgDn, selection | `XpTextEdit` | `editor.rs` | Implemented | launch smoke |
| F-08 | Editing | Undo (multi-level, typing runs join; no redo) | TextEdit/`EditHistory` | `core/history.rs` | Tested | unit tests |
| F-09 | Editing | Cut/Copy/Paste/Delete/Select All, clipboard | view model | editor + GPUI clipboard | Implemented | — |
| F-10 | Editing | Tab inserts a tab; tabs render at 8-column stops | editor | `editor.rs` tab mapping | Verified | smoke screenshot shows tab stop |
| F-11 | Editing | Time/Date (F5, `3:31 PM 10/7/2026`) | `TimeDate` | `core/time_date.rs` | Tested | characterization |
| F-12 | Editing | `.LOG` files append time/date on open | view model | `app.rs set_document` | Implemented | — |
| F-13 | Search | Find (modeless), Find Next F3, direction Up/Down, Match case, Whole word | `find_dialog`, `TextSearch` | core search + panel | Tested | characterization (exact GDScript cases) |
| F-14 | Search | Replace, Replace All | same | same | Tested | characterization |
| F-15 | Search | `Cannot find "x"` message; no wrap-around | `_say_cannot_find` | `app.rs` | Implemented | — |
| F-16 | Search | Go To Line (disabled with Word Wrap on) | `go_to_dialog` | dialogs_render | Implemented | — |
| F-17 | Files | Open/Save As XP-style dialogs (Look in, Up, file list, name, type filter, encoding) | `open_save_dialog` | dialogs_render | Implemented | — |
| F-18 | Files | Encodings ANSI/UTF-16 LE/BE/UTF-8, BOMs, CRLF, detection incl. BOM-less UTF-16 | `text_codec.cpp` | `core/codec.rs` | Tested | codec + characterization |
| F-19 | Files | NUL→space, lone surrogate→U+FFFD, invalid UTF-8 repair | `text_codec.cpp` | `core/codec.rs` | Tested | unit tests |
| F-20 | Files | ANSI-loss warning before lossy save | `_write_to` | `app.rs write_to` | Implemented | wording identical |
| F-21 | Files | Atomic save (temp + rename), symlink follow, perms kept, Windows retry | `document_repository.cpp` | `storage/documents.rs` | Tested | storage tests |
| F-22 | Files | Limits: >64 MB refused, >16M chars ask, folders/pipes refused | repository + view model | same split | Tested | storage tests |
| F-23 | Files | Save-changes prompt on New/Open/Exit/drop; overwrite prompt in Save As | `_confirm_discard_changes` | `app.rs` state machine | Implemented | wording identical |
| F-24 | Files | Drag-and-drop a file to open it | `on_files_dropped` | GPUI `ExternalPaths` drop | Implemented | — |
| F-25 | Files | Command line: file arg, `/A /W /P`, `-a -w -p`, `--ansi/--unicode/--print` | `NotepadMain` | `main.rs` | Verified | `/P` run produced PDF; unit tests |
| F-26 | Print | Page Setup (header/footer, margins in inches, validation) | `page_setup_dialog` | dialogs + `PageSetup` | Tested | core tests |
| F-27 | Print | Print → PDF (letter, Courier) opened in system viewer; `&f &p &d &t &l &c &r &&` | `PdfBuilder` | `storage/pdf.rs` | Verified | `/P` produced valid PDF, opened in Papers |
| F-28 | Print | Print cache `xp_notepad/print`, 24 h cleanup | `PdfPrintingService` | `printing.rs` | Verified | PDF in `~/.cache/xp_notepad/print` |
| F-29 | Settings | Same `settings.json` keys + locations + portable mode + atomic write + damaged→defaults | `JsonFileSettingsRepository` | `settings_repo.rs` | Tested+Verified | storage tests; file written in smoke run |
| F-30 | View | Word Wrap toggle + wrap rendering | `XpTextEdit` | `editor.rs` | Implemented | — |
| F-31 | View | Status bar `Ln X, Col Y` (UTF-16 cols), hidden with wrap, menu disabled with wrap | view model | `render.rs`, core metrics | Tested | metrics tests |
| F-32 | View | Font dialog (family/style/size lists, sample, size validation) | `font_dialog` | dialogs_render | Implemented | families/sizes identical |
| F-33 | View | Dark Mode (View menu), persisted | `XpColors.dark` | `theme.rs` | Verified | settings.json `darkMode` in smoke run |
| F-34 | View | UI scale override `uiScale` 0.5–4.0; HiDPI | window service | `theme.rs` scale via `Theme::s` | Verified | 2.0× screenshot (menus/editor/dialogs scaled); position clamped, maximized bounds not persisted |
| F-35 | Help | Help Topics (F1) shortcut list dialog | `help_dialog` | dialogs_render | Implemented | list identical (Alt+Space row kept; see F-03 note) |
| F-36 | Help | About dialog with version | `about_dialog` | dialogs_render | Verified | smoke screenshot |
| F-37 | Large docs | ≥128k chars stay responsive; whole-doc Find/Save/Print; wrap thumb estimate | `large_document` | visible-lines shaping | Implemented | architecture note; needs perf run |
| F-38 | A11y | Screen-reader names/roles/states (AccessKit), modal hiding | `xp_accessibility` | roles/names/toggles in `widgets.rs`, `render.rs` | Verified* | Live AT-SPI tree via pyatspi with `screen-reader-enabled`: app/frame/buttons/editor entry present; *no speech run (GNOME Orca not installed; `/usr/bin/orca` is Orca IDE) and no modal tree-hiding (no GPUI API) — see limitations |
| F-39 | Platform | Linux x86-64/arm64, Windows x64/arm64, macOS universal builds | export presets | Cargo + GPUI backends | In progress | Linux arm64 run; core+storage `cargo check` pass for windows-msvc + both macOS targets; GPUI app needs native SDKs (CI native runners) — runtime unproven |
| F-40 | Packaging | Flatpak, Inno Setup, icons, tarballs | `packaging/` | packaging files retained; Rust tarball script added | In progress | see implementation-roadmap |

F-03 was initially shipped with platform decorations and has since been
implemented as proper client-side Luna decorations (see row above).
