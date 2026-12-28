# Rust architecture

```text
Cargo.toml                  workspace (gpui 0.3, serde, time, unicode-segmentation)
rust-toolchain.toml         pins Rust 1.101.0 + rustfmt + clippy
crates/
  notepad-core/             domain logic, NO UI dependency — fully unit-testable
    codec.rs                ANSI/UTF-16/UTF-8 read+write, detection (port of text_codec.cpp)
    encoding.rs             FileEncoding, EncodingChoice, FileTypeFilter
    search.rs               Find/Replace All (port of text_search.cpp)
    settings.rs             NotepadSettings/EditorFont/PageSetup + JSON (same keys)
    metrics.rs              UTF-16 caret/line arithmetic
    print_text.rs           &f &p &d &t &l &c &r && codes, tab expansion
    time_date.rs            XP en-US Time/Date formats
    history.rs              multi-level undo with XP joining rules (no redo, as in XP)
    error.rs                FileError with OS wording
  notepad-storage/          filesystem services (port of native/src/data/)
    documents.rs            chunked read + 64 MB limit, atomic save, symlink follow,
                            permission preservation, Windows replace retry
    settings_repo.rs        same settings.json locations incl. portable.txt, atomic write
    files.rs                directory listing (folders first, hidden skipped)
    pdf.rs                  letter-paper PDF layout (port of pdf_builder.cpp)
    printing.rs             write PDF to cache, 24 h cleanup, open system viewer
    clock.rs                local time (replaces Godot Time)
  notepad-app/              GPUI binary `xp-notepad`
    theme.rs                ALL design tokens (Luna light/dark + XP metrics) — GoshUI seam
    editor.rs               document model + custom GPUI Element (visible-lines shaping,
                            soft wrap, tabs, selection, IME, mouse/keyboard, undo)
    text_input.rs           single-line XP text box for dialogs
    app.rs                  window state + commands (counterpart of NotepadViewModel):
                            lifecycle, discard/save flows as an explicit state machine,
                            find/replace, format/view, modal queue
    menus.rs                menu/context-menu definitions (counterpart of NotepadMenus)
    render.rs               menu bar, editor + scroll bars, status bar, action wiring
    dialogs_render.rs       Find/Replace panel + Message/Open/Save/GoTo/Font/PageSetup/
                            About/Help dialogs, drawn inside the window like the original
    dispatch.rs             focus-routed editing keys, menu keyboard, dialog defaults
    widgets.rs              reusable XP controls (button, check/radio, combo, list row)
    main.rs                 CLI (/A /W /P…), window creation, key bindings, close guard,
                            caret blink
```

## Principles (and how they are kept)

- **Business logic does not depend on GPUI.** `notepad-core` has no GPUI (or
  storage) dependency; `notepad-storage` depends only on core. Both are tested
  headlessly. The GPUI layer calls them; they never call back.
- **Data compatibility first.** The codec, settings JSON and PDF layout are
  byte/behaviour ports of the C++ — an existing `settings.json` and every
  supported file keep working unchanged (verified by characterization tests).
- **One document string is the source of truth** (LF endings), as in the
  original; the editor shapes only visible lines, which replaces the Godot
  build's windowed large-document machinery. With word wrap on, the vertical
  scroll bar works in line units (thumb is an estimate) — the same documented
  trade-off the original makes.
- **No blocking the UI thread on the hot path.** File decode/encode is
  synchronous but bounded (64 MB cap); shaping is limited to the viewport.
  Long operations print a PDF via the same code path as `/P`.
- **Errors are values.** Storage returns `FileError` with the OS reason;
  dialogs show the original's exact wording. No `unwrap` on user-controlled
  paths in core/storage (reviewed; see `known-limitations.md`).
- **Dialogs are data + a continuation.** The C++ coroutines become an explicit
  `AfterMessage`/`Continuation` state machine in `app.rs` with the same modal
  queue semantics (one at a time; Find/Replace modeless).
