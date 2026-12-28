# Research — GPUI 0.3.0 and Rust 1.101.0 semantics relied on by this audit

Targeted lookups only. Each item states the source, the exact version it
describes, and how applicability to this codebase (GPUI **0.3.0** locked,
rustc **1.101.0** pinned) was checked. Where the online docs track a newer
GPUI, the claim was corroborated against the vendored 0.3.0 source at
`~/.cargo/registry/src/index.crates.io-*/gpui-0.3.0/` before use; if a
post-0.3 API appeared, it is flagged as not applicable.

## GPUI — key dispatch order (load-bearing for FIND-002)

- **Source:** `gpui-0.3.0/src/window.rs`, `dispatch_key_event` /
  `finish_dispatch_key_event` / `dispatch_action_on_node_inner`, read
  directly; plus Context7 `/websites/rs_gpui` ("Action handlers stop
  propagation by default during the bubble phase… `cx.propagate()` reverses
  that", docs.rs `gpui::App::propagate`).
- **Finding:** `dispatch_key_event` resolves key bindings first and, when
  `input_preference == KeyBindings` (the default; `CharacterInput` only
  when the platform sets `prefer_character_input` and a text handler accepts
  it), dispatches each matched binding and **returns without calling
  `finish_dispatch_key_event`** once a bubble-phase action listener has run
  (bubble listeners start with `cx.propagate_event = false`). The
  `on_key_down` listeners live in `finish_dispatch_key_event`, so they never
  see bound keys. App action handlers never call `cx.propagate()`.
- **Applicability:** confirmed in 0.3.0 source, not just current docs.
  Caveat: during active IME composition the platform may prefer character
  input for some keys; that does not rescue menu navigation, which is used
  outside composition.

## GPUI — focus, tab order, mouse-up-outside (FIND-016, FIND-019)

- **Source:** Context7 `/websites/rs_gpui` (`focusable()`, `tab_stop(bool)`,
  `track_focus(&FocusHandle)`) + 0.3.0 source: `div.rs:1562 focusable`,
  `div.rs:823 tab_stop`, `div.rs:853 key_context`, `window.rs:3098
  focus_next`, `div.rs:282/1016 on_mouse_up_out`.
- **Finding:** GPUI 0.3 already has a real focus/tab model and
  `on_mouse_up_out`; pointer capture is opt-in, so a release outside the
  element does not reach its `on_mouse_up`. The app uses none of
  `focusable`/`tab_stop`/`key_context`/`on_mouse_up_out` (grep over
  `crates/` = 0 hits), hence the manual `is_focused` routing and the
  stuck-drag failure mode.

## GPUI — tasks, entities, background work (FIND-014, FIND-015)

- **Source:** Context7 `/websites/rs_gpui` (`Task::detach` runs to
  completion, dropping without detach cancels; `background_spawn` runs a
  future on a background thread) + 0.3.0 source:
  `app/context.rs:831 background_spawn`, `app/entity_map.rs:550
  Entity::downgrade -> WeakEntity`, `app/async_context.rs` /
  `entity_map.rs` update return values (per Scope C reading).
- **Finding:** the idiomatic patterns for "IO off the foreground" and
  "periodic task that dies with its entity" are `background_spawn` +
  storing the `Task`, and `WeakEntity` upgrade-checks. The app uses neither
  (grep = 0 hits); all file IO is synchronous and the blink loop holds a
  strong `Entity`. `cx.observe(..).detach()` lasting while both entities
  live is correct usage and needs no change.

## GPUI — clipboard API version trap (non-finding)

- **Source:** 0.3.0 source `app.rs:2088 read_from_clipboard`,
  `app.rs:2099 read_from_clipboard_async`.
- **Finding:** current-docs deprecations around clipboard kinds are
  **since 0.4 and do not apply**. The app's `read_from_clipboard` /
  `write_to_clipboard` usage is correct for 0.3.0. Whether the synchronous
  read reliably returns data on Wayland in 0.3 is a runtime question and is
  carried as Suspected (FIND-031), not as an API misuse.

## Rust std — arguments, boundaries, durability (FIND-001, FIND-008, FIND-005)

- **Source:** Context7 `/websites/doc_rust-lang_stable_std`
  (`std::env::args` panics during iteration on non-Unicode arguments; use
  `args_os`; `str::is_char_boundary` semantics). Std docs are version-stable
  for these long-standing APIs; behavior matches rustc 1.101.0.
- **Finding:** `std::env::args()` at `main.rs:140` is a guaranteed panic
  for a non-UTF-8 filename argument. Byte-index slicing (`&text[a..b]`)
  panics off a char boundary, which is the mechanism behind FIND-001.
  `File::flush()` is a no-op for plain files (it flushes buffered writers);
  durability requires `sync_all()` on the file and, after a rename, on the
  parent directory — neither occurs anywhere in `crates/` (grep
  `sync_all|sync_data|fsync` = 0 hits, verified).

## What was deliberately not relied on

- Any GPUI behavior documented only for post-0.3 versions (e.g. clipboard
  deprecations) without a 0.3.0 source check.
- Performance rules of thumb without a measurement on this code. The
  complexity findings cite the algorithms in the source; timings remain to
  be measured (see the measurement plan in FINDINGS appendix notes).
- Windows/macOS platform semantics (rename, `cmd /C start`, quit modes):
  inferred from code only, flagged Suspected, need native runners.
