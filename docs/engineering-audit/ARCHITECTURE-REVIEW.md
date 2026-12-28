# Architecture review

XP Notepad 0.2.0 recreates Windows XP Notepad (Luna blue). Two builds share
the tree: the original Godot 4.7.2 + C++ GDExtension app (the behavioral
oracle) and the Rust/GPUI port. This review covers the Rust port only;
`docs/migration/final-acceptance-report.md` already rates it **INCOMPLETE**
(Windows/macOS runtime and screen-reader speech unverified). Overall
verdict: **the crate split is sound and worth keeping; the risks sit at the
seams — everything is synchronous on the UI thread, the app crate has
almost no tests, and two input paths bypass the app's own state machine.**

## Structure as built

- `notepad-core` (1,678 lines + tests) is GPUI-free domain logic: `codec`
  (ANSI/UTF-8±BOM/UTF-16, CRLF), `search`, `settings`, `history`,
  `metrics`, `print_text`, `time_date`, `error`, `encoding`. This is the
  best-tested layer (22 of the 35 tests) and the right place for new
  invariant tests.
- `notepad-storage` (1,000 lines + tests) owns the disk: `documents`
  (chunked capped reads, temp+rename saves), `settings_repo` (same
  `settings.json` keys/locations as the Godot build, so user settings carry
  over), `files` (directory listing), `pdf` + `printing` (own PDF writer,
  then hand off to the OS viewer — there is no native print dialog), and
  `clock`. Persistence has one home, which is why the durability fixes are
  small and central.
- `notepad-app` (6,789 lines) is the GPUI layer: `main` (CLI, key bindings,
  window, blink task), `app` (`NotepadApp` state, modal queue, open/save
  flows), `editor` (`EditorState` + custom `Element` + IME handler),
  `text_input` (`TextBox`), `dispatch` (action routing, menu keys),
  `render`/`dialogs_render`/`menus`/`widgets`/`theme`, `actions`.
  `EditorState` is an `Entity` but not a `Render` view; `NotepadApp` renders
  everything, so any editor `notify` repaints the whole window (FIND-020).

Data flow is simple and preserves user data by design intent: open =
`open_path` → `DocumentRepository::read` → `codec` decode →
`set_document`; save = encode → temp file beside target → rename, following
symlinks and keeping permissions; settings load is total (every key
type-checked and clamped, damaged file → defaults). No network, no
telemetry, no logging of document content. Those properties should be
kept; the findings harden them, they don't restructure them.

## Strengths to preserve

- Bounded reads: 1 MB chunks, 64 MiB cap, folders and FIFO/socket refused
  before reading (`documents.rs:64-109`), with tests.
- Incremental editor: line index maintained by splice and property-tested
  against a full rescan (`editor.rs:117-167`); only visible lines shaped.
- Small, honest unsafe surface: exactly one production `unsafe` block
  (`clock.rs:13-28 localtime_r`) with correct invariants; production
  `unwrap()`/`panic!()` count is zero.
- Coherent modal state machine (`modal_queue`, `pending_after_save`,
  unsaved-changes prompts on close via `on_window_should_close`).

## Structural weaknesses (detail in FINDINGS.md)

1. **No background execution anywhere.** Open (up to 64 MiB), save, print
   (PDF build + write + spawn), directory listing, and settings saves all
   run inside GPUI update handlers; `background_spawn` is never used.
   Large supported documents therefore freeze the window, and the naive
   O(n·m) search / O(document) per-keystroke helpers make that freeze
   reachable in normal use, not just on adversarial input.
2. **Input routing is hand-rolled around GPUI, not with it.** Global key
   bindings shadow the menu's own key handler (FIND-002), clipboard
   actions skip the modal guard every sibling command has (FIND-003), and
   there is no focus/tab model (FIND-016). Each fix is local, but together
   they say: route keys through one decision point that knows about
   menu/modal/focus state.
3. **Correctness invariants live in the untested crate.** Byte-offset
   caret/selection state (FIND-001) and IME history (FIND-009) are exactly
   the kind of logic `notepad-core` exists to hold and test; today they sit
   in `notepad-app`, which has 2 tests total and zero GPUI tests.
4. **Durability is half-finished.** Temp+rename gives crash atomicity, but
   the missing `sync_all`, the truncate-in-place fallback, predictable
   temp names, and silent last-writer-wins saves (FIND-004…007) undo it
   under power loss, disk-full, shared folders, and concurrent editors.
5. **Release story is Linux-only in practice.** The only Rust packager is
   `packaging/rust/build-linux-tarball.sh`; the Flatpak/Inno/macOS files
   package the Godot binary. Version `0.2.0` is hand-synced in several
   places. See PLATFORM-COMPATIBILITY.md.

## Recommendation

Keep the three-crate shape. Work FINDINGS.md top-down: stop the silent
document mutations and the crash first (P1), then finish the durability
story in `notepad-storage`, then move IO off the foreground and pull the
caret/history invariants down into testable core code as the fixes touch
them. No rewrite, no new framework, no behavior change beyond each
finding's stated fix.
