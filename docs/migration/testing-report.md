# Testing report

## Automated (Rust)

`cargo test --workspace` — **35 passed, 0 failed** (Linux arm64, Rust 1.101.0):

- `notepad-core` unit tests (13): codec detection/round-trips for all four
  encodings, BOM-less UTF-16 guessing, NUL/surrogate handling, search
  forward/backward/whole-word/case, Replace All counting, caret/line metrics
  incl. astral UTF-16 columns, settings damage tolerance, undo joining,
  header/footer codes, tab expansion, XP time formats.
- `notepad-core` characterization tests (9): exact cases lifted from
  `test/domain/test_text_search.gd` etc. (same inputs, same expected spans),
  codec BOM/CRLF/CP1252 details, settings clamping (8192 max side, margin
  fallback), print codes.
- `notepad-storage` tests (11 incl. 9 integration): atomic save leaves no temp
  file, overwrite, symlink follow, folder/oversize/missing refusals,
  read-only refusal keeps old text, settings round-trip + damaged JSON +
  wrong-typed keys, portable/XDG locations, directory listing order/hidden
  rules, PDF structure + multi-page count, failed-save leaves old file + no temp file (regression), local-time honours the system timezone.
- `notepad-app` (2): XP command-line switch parsing (`/A`, `-w`, `/P`); incremental line-index splice equals a full rescan.

The original's 465 GDScript tests remain the oracle for the Godot build and
are untouched. Full 1:1 porting of every GDScript GUI test was not attempted;
the domain/data expectations with observable values were ported, and GUI
behaviour was verified by running the app (below). This gap is tracked in
`migration-progress.md`.

## Runtime verification (this machine, Wayland)

- Launch with a file argument: window titled `smoke-notes.txt - Notepad`,
  menu bar (File/Edit/Format/View/Help), document text incl. tab stop,
  scroll bar — screenshot inspected.
- About dialog renders (title bar, version 0.2.0, OK button) — screenshot.
- `settings.json` created at `~/.config/xp_notepad/` with the original keys;
  `lastDirectory` updated to the opened file's folder.
- `xp-notepad /P file` (headless): exit 0, valid 1-page PDF 1.4 written to
  `~/.cache/xp_notepad/print/`, opened by the system viewer (Papers).
- Interactive items not yet exercised by automation: typing/selection via
  synthetic input (no ydotool/xdotool in this environment), dialogs other
  than About, drag-and-drop, dark-mode screenshot pair, resize matrix.
  They are implemented and compile-verified only — listed as *Implemented*,
  not *Verified*, in the parity matrix.

## Gates

- `cargo fmt --all` applied; `--check` clean after formatting.
- `cargo check --workspace --all-targets` passes (warnings only, unused
  helpers kept for parity).
- Independent verification (sub-agent, clean tree): fmt-check PASS, clippy
  PASS (warnings only, inventoried), all tests PASS, release build PASS
  (40,602,944 bytes ≈ 39 MiB), `/P` PASS, `/P` on a missing file then fell
  back to the GUI (fixed since: same behaviour kept, deliberately), and
  every encoding round-trip PASS (BOMs, CRLF, CP1252 `?` fallback).
- Independent parity review (sub-agent): core verified faithful; 1 blocker +
  6 majors found and fixed with regression tests (temp-write fallback,
  timezone, word motion, find guards, Save As `.txt`, stale continuation).
  CI (`.github/workflows/ci-rust.yml`) enforces fmt-check, check, clippy,
  test and a release build on Linux, plus check/test of the non-GUI crates
  on Windows/macOS.
