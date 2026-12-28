# Original application audit

Baseline: commit `3614822` (merge of the C++ port), tagged
`pre-rust-baseline-0.2.0`. Working tree was clean; nothing uncommitted.

## What the original is

XP Notepad 0.2.0 — an unofficial recreation of Windows XP Notepad (Luna blue),
implemented as a Godot 4.7.2 project whose code is a C++ GDExtension:

- `native/src/` — ~18,300 lines of C++ (built with SCons against `godot-cpp`):
  - `domain/` — settings models, encodings, text search, metrics, time/date,
    header/footer codes (no engine nodes)
  - `data/` — document repository (encoding codec, atomic save, 64 MB limit),
    JSON settings, file listing, PDF printing, window service, clipboard
  - `ui/theme/` — Luna palette, gradients, metrics, fonts
  - `ui/core/` — hand-drawn XP widgets (frame, caption, menus, buttons, lists…)
  - `ui/notepad/` — view model (state + commands, coroutine dialogs), screen,
    menus, `XpTextEdit` + windowed large-document editor, all dialogs
  - `main.*` — startup: settings, window size/scale, command line (`/A /W /P`)
- `src/main.tscn` — single scene whose root is the native `NotepadMain` node.
- `test/` — 465 GDScript tests in 37 files (the behavioural oracle; a port of
  the Flutter version's 518 Dart tests).
- `packaging/` — Flatpak, Inno Setup (Windows), macOS icon/entitlements.
- `docs/handbook/` — offline HTML handbook with screenshots of every dialog.

## Baseline facts captured before any Rust code was written

- Version `0.2.0` (`project.godot`, also in export presets and packaging).
- Platforms claimed by the original: Linux x86-64/arm64, Windows x64/arm64,
  macOS universal. Runtime-verified by the original authors on macOS (Apple
  Silicon) and Linux x86-64; Windows exports header-checked only; CI `ci.yml`
  existed but "has never run" (README). No 0.2.0 downloads published.
- Settings: `settings.json` with keys `wordWrap`, `statusBarVisible`, `font`,
  `pageSetup`, `lastDirectory`, `windowWidth`, `windowHeight`, `darkMode`, plus
  optional `windowX`, `windowY`, `uiScale`. Locations: `%APPDATA%\xp_notepad\`
  (Windows), `$XDG_CONFIG_HOME/xp_notepad\` or `~/.config/xp_notepad\`
  (elsewhere), or beside the executable when `portable.txt` exists.
- File formats: ANSI (Windows-1252), Unicode (UTF-16 LE + BOM), Unicode big
  endian, UTF-8 (+ BOM), CRLF on disk; detection by BOM, then UTF-16 zero-byte
  heuristic, then valid UTF-8, else ANSI. NUL shown/saved as space; lone
  surrogates become U+FFFD. Limits: 64 MB refuse, 16M characters warn.
- Large documents (≥128k chars): edited through a window of lines because
  Godot's TextEdit shapes everything up front (1 MB ≈ 2.5 s / 277 MB in the
  original measurements).
- The original Godot build could not be run during this audit (no Godot binary
  in the environment); behaviour was taken from source + tests + README +
  handbook, and the Rust characterization tests encode the same expectations.

## Preservation

The Godot/C++ implementation is untouched and remains on `main` and under the
`pre-rust-baseline-0.2.0` tag. All Rust work happens on
`rust-gpui-migration`; no history was rewritten and nothing was force-pushed.
