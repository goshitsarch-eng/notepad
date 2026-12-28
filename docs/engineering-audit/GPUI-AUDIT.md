# GPUI audit (notepad-app against GPUI 0.3.0, read-only)

Every `notepad-app` source file was read in full by Scope C and each API
claim checked against the vendored `gpui-0.3.0` source; the two P1 dispatch
claims were re-verified during synthesis (see RESEARCH.md). Nothing was
run — GPUI 0.3.0 has **zero tests in this app** (`#[gpui::test]` count 0),
so runtime confirmation steps are listed per finding. Counts observed:
`cx.notify` 83 sites, `cx.observe` 1, `subscribe`/`WeakEntity`/
`key_context`/`tab_stop`/`on_mouse_up_out`/`background_spawn` all 0,
`track_focus` 1 (root only).

## The two bugs that matter most

**FIND-002 (P1) — menu arrow/Enter keys are dead, and Enter edits the
document.** `bind_keys` (`main.rs:86-117`) binds `left/right/up/down/enter/
escape` globally. In GPUI 0.3.0, matched bindings are dispatched *before*
`on_key_down` and, once a bubble action listener runs, propagation stops
and `finish_dispatch_key_event` never fires the key listeners
(RESEARCH.md). So the entire menu branch in `dispatch.rs:503-558` is
unreachable for those keys: with a mouse-opened menu the editor keeps
focus, arrows move the caret, and `act_enter` (`dispatch.rs:212-222`,
which checks `modal_active()` but not `open_menu`) inserts a newline into
the document. F10 and Alt-mnemonics still work because they are unbound.
Smallest fix: route `act_left/right/up/down/enter` to the existing menu
logic when `open_menu`/`context_menu` is `Some`, or scope the editing
bindings with `key_context`. Confirm first with the manual script below.

**FIND-003 (P1) — clipboard actions bypass modals.** File commands in
`render.rs:818-873` all guard `if !modal_active()`; `CutSel/CopySel/
PasteClip/SelectAllText/DeleteSel` at `render.rs:886-890` don't, and
`act_cut/copy/paste/select_all` (`dispatch.rs:184-211`) default to the
editor without an `editor_focused` check. Behind a message modal (focus on
the app handle), Ctrl+V pastes into the document and Ctrl+A/X mutate it.
Fix: same `modal_active()` guard, keeping TextBox routing for dialogs
that own text boxes.

## Lifecycle and execution

- **FIND-014 (P2)** The caret-blink task (`main.rs:221-264`) is detached,
  holds a strong `Entity<EditorState>`, and its `keep_going` is the
  closure's constant `true`, so it can only end at executor teardown; it
  also registers `on_window_should_close` only *after* `open_task.await`,
  so closing during startup bypasses the unsaved-changes prompt. Fix with
  `downgrade()`/upgrade-check (or store the `Task` so drop cancels it) and
  register `should_close` synchronously. A quit-time panic is Suspected
  (race vs platform exit), not observed.
- **FIND-015 (P2)** All IO is synchronous in update handlers (`app.rs:478`
  read, `:681` write, print, directory listing, settings `persist()`).
  Use `background_spawn`, then apply results via a weak entity with a
  path+version guard so a stale result can't land on a switched document.
- **FIND-020 (P3)** `cx.observe(&editor).detach()` is itself correct, but
  it unconditionally `cx.notify()`s the only `Render` view, so blinks and
  keystrokes rebuild the whole window (including `build_menus`). Notify
  only on status-relevant changes, or split the editor into a child view.

## Focus, pointer, layout

- **FIND-016 (P2)** No focus model: only the root is `track_focus`-ed;
  editor/TextBox handles never are; Tab cycles text boxes only (forward,
  no Shift+Tab), leaving buttons/checks/menus keyboard-unreachable even
  though they carry a11y roles. Adopt `focusable`/`tab_stop` +
  `window.focus_next/prev` (all present in 0.3.0).
- **FIND-019 (P2)** Drag-select only clears on `on_mouse_up` over the same
  element; with opt-in pointer capture, releasing over the menu bar leaves
  `selecting` set and the next hover keeps extending the selection. Add
  `on_mouse_up_out`. Scrollbar drag also uses hard-coded 300/400 px track
  sizes, and the horizontal thumb never reflects scroll position.
- **Layout (FIND-021, P3):** fixed-width dialogs in a 400×310 minimum
  window at `uiScale` up to 4 have no `max_w/max_h`/scroll, so buttons can
  clip off-screen; popups aren't clamped to the window. Needs a visual
  check at minimum size.
- **IME (FIND-023, P3):** `bounds_for_range` returns the whole element
  bounds (candidate window will be misplaced); `TextBox` ignores
  `new_selected_range` and has no horizontal scroll, so long input paints
  past the field.
- **Actions surface (FIND-025, P3):** seven actions in `actions.rs` have
  no binding and no handler (menu-only by accident); Ctrl+Z in a Find text
  box undoes the *editor*; `render.rs:21 textbox_with_handlers` is dead.
- **A11y (FIND-024, P3):** roles/labels exist (22 hits), but without
  `tab_stop` the AT-visible controls are keyboard-unreachable; dialogs
  lack `Role::Dialog`; custom elements expose no text to the a11y tree.
  Do not claim compliance — speech was never run.

## Verified correct (don't "fix" these)

Clipboard calls match 0.3.0 (the `ClipboardKind` API is post-0.3);
`on_window_should_close` false-blocks semantics used correctly;
`observe().detach()` lifetime correct; `handle_input` gating and
`notify_text_input_changed` usage correct; window restore clamped to the
primary display; client-decoration move/resize/zoom calls are real 0.3
APIs. Enter/Tab do not double-insert (action consumption precedes the
text-input path) — FIND-002 is about *where* Enter lands, not duplication.

## Manual confirmation script (run before/after fixing)

1. Mouse-open File menu; press ↓/→/Enter — expect (bug) caret moves /
   newline inserted; after fix, highlight moves and Enter runs the item.
2. Trigger "Cannot find", then Ctrl+V / Ctrl+A behind the modal — document
   must not change.
3. Drag-select, release over the menu bar, hover — selection must stop.
4. Resize to 400×310 at `uiScale` 2; open File>Open and Font — all buttons
   reachable. 5. Right-click near the bottom-right corner — menu fully
   visible. 6. Tab through Find and Page Setup — every control reachable.
Prefer `#[gpui::test]` keystroke tests for 1–2 so they stay fixed.
