# Feature verification

Honest status per feature: **Tested** = an automated test body exists (read
in this audit; execution is currently blocked — see BASELINE.md, 0 tests
ran), **Code-read** = behavior verified by reading, no test, **Runtime-only**
= needs a GUI session to claim anything. Nothing here was executed against
a running build. The Godot/GDScript suite (465 tests) covers the *Godot*
build and is an oracle for intent, not evidence for the Rust port.

## Matrix

| ID | Feature | Implementation | Evidence |
|----|---------|----------------|----------|
| F-01 | Title `"{name} - Notepad"` | `app.rs:241-255` | Code-read. No-file-name path → Untitled. |
| F-02 | Window size/pos restore+clamp | `settings.rs`, `main.rs:159-217` | Settings math Tested; bounds logic Code-read. Min 400×310. |
| F-03 | Luna client frame (move/zoom/resize/menu) | `render.rs`, `theme.rs` | Runtime-only; compositor may ignore requests. |
| F-04–06 | Menus, mnemonics, context menu | `menus.rs`, `dispatch.rs:439+` | Code-read. **Broken for bound keys — FIND-002.** |
| F-07 | Editing (grapheme/word/mouse/IME) | `editor.rs` | Only line-splice Tested (8 cases); rest Code-read. |
| F-08 | Undo (join ≤64 ch/600 ms, cap 200/16M) | `core/history.rs` | 2 tests. IME path broken — FIND-009. |
| F-09 | Clipboard cut/copy/paste | `editor.rs`, `dispatch.rs` | Code-read. Modal bypass — FIND-003. Wayland sync read unverified. |
| F-10 | Tab insert vs dialog cycling | `dispatch.rs:223-263` | Code-read. Forward-only; off-by-one FIND-027. |
| F-11 | Time/Date (F5) | `core/time_date.rs` | Tested incl. midnight/noon. |
| F-12 | `.LOG` auto-stamp | `app.rs:391` | Code-read. Fires on `.LOGFILE` too — FIND-027. |
| F-13–15 | Find / Find Next / Replace(All) | `core/search.rs`, `app.rs` | Tested (unit+characterization). No wrap; perf FIND-017; panic FIND-001. |
| F-16 | Go To Line | `dispatch.rs`, `menus.rs:148` | Code-read. Disabled under wrap (3 guards); invalid input → line 1 FIND-027. |
| F-17 | Open/Save dialogs | `dialogs_render.rs`, `app.rs:869+`, `files.rs` | Listing Tested; confirm flow Code-read. Non-UTF-8 FIND-008. |
| F-18–19 | Encodings (ANSI/UTF-8/UTF-16, BOM, CRLF) | `core/codec.rs` | Tested (5 unit + characterization). Lone CR kept; BOM-less CJK UTF-16 undetected by design. |
| F-20–23 | Save safety, discard prompts, 64 MiB/16M limits | `storage/documents.rs`, `app.rs` | 9 integration tests (partial). Gaps FIND-004…007, FIND-010. |
| F-24 | Drag & drop (first path only) | `render.rs on_drop` | Code-read/Runtime-only. Extra paths silently ignored. |
| F-25 | CLI `/A /W /P` (+`-a/-w/-p`, long forms) | `main.rs:39-63,140` | 1 test. Non-UTF-8 panic FIND-008; `-x` files unopenable; no `--help/--version`. |
| F-26–28 | Page Setup, Print→PDF→viewer | `settings.rs`, `storage/pdf.rs`, `printing.rs` | Weak tests only (substring/fuzzy). Wrap bug FIND-013; cache FIND-030. |
| F-29 | Settings persistence (12+3 keys, portable mode) | `settings_repo.rs`, `core/settings.rs` | Tested (round-trip/damage). Silent-loss paths FIND-022. |
| F-30 | Word wrap | `editor.rs wrap_display_line` | Code-read only. |
| F-31 | Status bar Ln/Col (UTF-16 col) | `editor.rs:233-237`, `render.rs` | `metrics` Tested; render Code-read. Hidden under wrap. |
| F-32 | Font dialog (13 families/16 sizes) | `dialogs_render.rs`, `dispatch.rs` | Code-read. NaN preview FIND-027. |
| F-33 | Dark mode | `theme.rs` | Code-read only. |
| F-34 | `uiScale` | `theme.rs:30` | Partial: many raw `px()` don't scale (admitted limitation); clipping FIND-021. |
| F-35 | Help topics | `dialogs_render.rs` | Code-read. Shortcut table disagrees with Tab behavior. |
| F-36 | About (version string) | `core/lib.rs APP_VERSION` | Hand-duplicated `0.2.0` — drift risk. |
| F-37 | Large documents | editor+search+codec | Incremental index Tested; whole-doc paths Code-read. Perf FIND-017/018. |
| F-38 | Accessibility tree | `widgets.rs`, `render.rs` (22 role hits) | Runtime-only. Speech never run; gaps FIND-024. |
| F-39–40 | Linux tarball; other packaging | `packaging/rust/` | Linux script exists; everything else packages Godot. See PLATFORM. |

Edges verified by reading (empty/invalid/repeat/cancel/restart): empty
file → ANSI/`""`; empty Find query → silent no-op; overwrite prompt except
for the current path; Cancel clears `pending_after_save`; `/P` with no file
opens an empty window and `/P` failure falls through to the GUI error;
settings restart persistence reuses the Godot keys/locations; exit/close
prompts are idempotent (`exiting` guard). Dead surface: seven actions in
`actions.rs` have no binding/handler (features work via menus only) —
FIND-025.

## Test inventory and gaps

35 tests (core 22, storage 11, app 2), 133 assert lines, no
`#[ignore]`/`should_panic`/TODO. Weak or vacuous items and the coverage
holes that matter (all of `app.rs`/`dispatch`/`menus`/`render`, editor
movement, IME, printing) are listed in FIND-029. Until the environment in
BASELINE.md is fixed and `cargo test --workspace` runs green, every
"Tested" above means "a test exists and reads correctly", **not** "passed
today".

## Validation addendum (2026-12-28)

The post-fix validation run (69 `#[test]`, up from the 35 counted
above: FIX 1 +11, FIX 2 +9, FIX 3 +14) still executed zero tests and
zero GUI workflows — the host lacks `cc`/`c++`/`ld`, so `cargo run`
fails before a window can open (TEST-RESULTS.md). Every feature above
keeps its Tested/Code-read/Runtime-only label with the same caveat:
"Tested" means a test body exists and type-checks, never "passed
today". No feature was exercised through the real UI in this audit.

## Parent addendum (2026-12-28)

Superseded in part: all 71 tests now pass in the CI-mirror container
(debug + release), so "Tested" rows backed by unit/integration tests
have executed green. Through the real UI (Xvfb/X11, scripted):
launch, File-menu keyboard navigation, typing, Ctrl+S save,
`/P` print-to-PDF, and Alt+F4 exit are verified; the remaining
Runtime-only rows (IME, DnD, dialogs beyond render, resize matrix,
Wayland/Windows/macOS) are still unexercised — see TEST-RESULTS.md.
