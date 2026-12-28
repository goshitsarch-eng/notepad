# Findings register (work top-down)

Open unless a **Status** line says otherwise. Evidence: **Confirmed** =
body re-read in this synthesis (or
investigator body + synthesis spot-check); **Suspected** = code suggests it
but runtime/platform proof is still needed — confirm before fixing.
Severity: P1 = crash or silent document mutation/loss in normal use;
P2 = data risk under failure/edge conditions, hang, or broken workflow;
P3 = hardening/quality. No P0 was found (nothing breaks startup or data for
every user by default). Fix order within equal severity follows the ID
order. Mission rules apply: smallest correct fix, preserve functionality
and user data, no warning suppression.

## P1 — fix first

### FIND-001 · P1 · notepad-app/editor · Confirmed
- **Description:** Replace All can leave caret/selection inside a multibyte
  character; the next render panics and crashes the app (unsaved text lost).
- **Repro:** text `x`, select it (anchor 0, head 1), Replace All `x`→`é`
  (2 bytes). `head` stays 1, inside `é`; `caret_line_col` slices
  `text[0..1]` → not a char boundary → panic.
- **Root cause:** `replace_document` (`editor.rs:281-292`) reuses
  old-document byte offsets (`min(old, new.len())` only), and keeps stale
  `marked_range`/`top_line`. Slicing site: `editor.rs:235`.
- **Remediation:** in `replace_document`, reset `anchor=head=0` (or snap
  down with `is_char_boundary`), `marked_range=None`, clamp `top_line`.
- **Test:** assert `head<=len && is_char_boundary(head)` after
  ASCII→multibyte Replace All; `caret_line_col()` must not panic.
- **Status:** Fixed (FIX 1, 2026-12-28): `snap_to_boundary` in
  `replace_document` + `marked_range`/scroll reset; regression test
  `snap_keeps_offsets_on_char_boundaries` (editor.rs). App crate cannot
  compile on the audit host (no `cc`/fontconfig) — CI run still pending.

### FIND-002 · P1 · notepad-app/dispatch+GPUI · Confirmed (code + GPUI 0.3.0 source; manual run pending)
- **Description:** With a menu open, arrow keys move the caret (highlight
  frozen) and Enter inserts a newline into the document. Keyboard menu
  navigation is effectively dead.
- **Repro:** mouse-open File menu, press ↓/→/Enter. See GPUI-AUDIT script §1.
- **Root cause:** global bindings (`main.rs:86-117`) are dispatched before
  `on_key_down` and stop propagation in GPUI 0.3.0, so the menu branch
  (`dispatch.rs:503-558`) never runs for bound keys; `act_enter`
  (`dispatch.rs:212-222`) doesn't check `open_menu`.
- **Remediation:** if `open_menu`/`context_menu` is `Some`, route
  `act_left/right/up/down/enter` to the `dispatch.rs:503` logic; or scope
  editing bindings via `key_context`.
- **Test:** `#[gpui::test]` (or manual script) dispatching ↓/Enter with a
  menu open; document text must be unchanged.
- **Status:** Fixed (FIX 2, 2026-12-28): menu navigation extracted to
  `menu_key` (`dispatch.rs`), now reached from the bound-key actions
  (`act_left/right/up/down/enter`) as well as `on_key_down`; all other
  editing actions no-op while a menu is open. Context menu gained the
  same arrow/Enter navigation (it had none). Pure step math covered by
  `menu_steps_wrap_both_ways`. Runtime/`#[gpui::test]` confirmation still
  pending (app crate cannot compile on the audit host).

### FIND-003 · P1 · notepad-app/render+dispatch · Confirmed
- **Description:** Ctrl+V/X/A mutate the document behind a blocking modal.
- **Repro:** trigger "Cannot find" message, press Ctrl+V — text pastes into
  the editor behind the modal.
- **Root cause:** `render.rs:886-890` lacks the `modal_active()` guard its
  siblings (`render.rs:818-873`) have, and `act_*` (`dispatch.rs:184-211`)
  defaults to the editor with no `editor_focused` check.
- **Remediation:** add the same `modal_active()` early return (keep TextBox
  routing for Find/dialogs that own text boxes).
- **Test:** keystroke test with `Modal::Message` active: editor text,
  selection, and `version` unchanged after Ctrl+V/X/A.
- **Status:** Fixed (FIX 2): `act_cut/copy/paste/select_all` act on the
  editor only while it has focus (`editor_focused`); behind a message
  modal focus sits on the app handle, so they no-op, while dialogs that
  own a focused text box keep working via the text-box branch. Runtime
  keystroke test still pending (host cannot build the app crate).

### FIND-004 · P1 · notepad-storage/documents · Confirmed
- **Description:** If creating the temp file fails, save degrades to
  truncating the original in place; a disk-full/crash mid-write then
  destroys the previous document.
- **Repro:** make temp creation fail (full/quota/permission race) while the
  target stays writable, then fail mid-write. Existing test
  `failed_save_leaves_old_file` masks this by also chmod-444-ing the target.
- **Root cause:** `documents.rs:153-155` falls back to `write_in_place`
  (`:255-262`, `File::create` = truncate-then-write) on *any* create error.
- **Remediation:** propagate the create error as `FileError`; delete the
  fallback. (This intentionally drops Godot parity where parity is unsafe.)
- **Test:** temp-create failure must return `Err` and leave the original
  byte-identical.
- **Status:** Fixed (FIX 1): `write_in_place` deleted; create failure
  propagates as `FileError`; regression test
  `temp_create_failure_fails_without_touching_the_document`.

## P2 — data risk, hangs, broken workflows

### FIND-005 · P2 · notepad-storage · Confirmed
- **Description:** Saves are atomic vs process crash but not vs power loss:
  no `sync_all` on file or parent directory anywhere (grep = 0 hits).
- **Repro:** save, cut power before writeback → renamed file may be
  empty/truncated or the rename lost. Sites: `documents.rs:249-252`,
  `settings_repo.rs:115-119`, `printing.rs:139`.
- **Root cause:** `flush()` doesn't reach disk; rename isn't followed by a
  directory sync.
- **Remediation:** `sync_all()` the temp before rename; best-effort parent
  dir `sync_all()` after (Unix; file sync suffices on Windows).
- **Test:** fault-injection/VM snapshot crash test; at minimum assert the
  sync calls happen (strace `fsync` count on save).
- **Status:** Fixed (FIX 1) for documents + settings: temp `sync_all()`
  before rename, best-effort parent-directory `sync_all()` after (Unix).
  `printing.rs` print-cache PDFs deliberately not synced (regenerable;
  see FIND-030). Power-loss crash test still outstanding.

### FIND-006 · P2 · notepad-storage · Confirmed
- **Description:** Predictable temp names `.{name}.{pid}.{micros}.tmp`
  created with truncating `File::create` (follows symlinks, umask perms):
  a pre-planted symlink in a shared folder can redirect/truncate another
  file; new private documents sit world-readable until rename.
  Sites: `documents.rs:144-153`, `settings_repo.rs:108-115`.
- **Remediation:** `OpenOptions::create_new(true)` + unpredictable suffix +
  retry, initial mode `0600`, chmod to final mode before rename.
- **Test:** pre-planted symlink at the guessed temp path must not be
  followed; new-file temp has `0600` before content is written.
- **Status:** Fixed (FIX 1): shared `create_temp_file`
  (`create_new(true)`, pid+micros+counter suffix, retry, mode `0600`),
  final mode set through the handle before rename (old file's mode, else
  umask default via `/proc/self/status`); tests
  `temp_files_are_fresh_regular_and_distinct`,
  `saving_keeps_permissions_and_new_files_use_the_umask_default`.

### FIND-007 · P2 · notepad-app+storage · Confirmed (absence verified)
- **Description:** No external-change detection or locking: two instances /
  an external editor → silent last-writer-wins overwrite. Rename-save also
  breaks hardlinks and drops ACLs/xattrs (only unix mode is copied).
- **Repro:** open a file, modify it externally, save in XP Notepad — the
  external edit vanishes with no prompt. (Matches XP behavior; flagged
  because the mission is preserve-user-data — owner to confirm policy.)
- **Remediation:** record `(mtime, len)` at open (`set_document`), re-stat
  before `do_write`, prompt on mismatch; handle `nlink>1` explicitly.
- **Test:** external modification between open and save prompts and, on
  Cancel, leaves the external bytes intact.

### FIND-008 · P2 · notepad-app/main+files · Confirmed
- **Description:** Non-UTF-8 filenames crash at startup
  (`std::env::args()` panics, `main.rs:140`) and can't be opened from the
  Open dialog, which rebuilds the path from a lossy U+FFFD name
  (`files.rs:79`, `app.rs:876-893`) instead of `DirectoryEntry.path`.
- **Remediation:** `args_os()` + `to_str()` switch matching, path stays
  `PathBuf`; selection-driven confirm uses `entry.path` directly.
- **Test:** unix `OsStrExt` non-UTF-8 file: CLI parse doesn't panic;
  list→confirm resolves to the exact original bytes.
- **Status:** Fixed (FIX 1): `args_os()` + `to_str()` switch matching
  (`parse_command_line` takes `&[OsString]`); `file_dialog_confirm`
  uses `DirectoryEntry.path` when the name box is empty or still holds
  the selected entry's display name; tests
  `non_utf8_file_names_do_not_panic_and_stay_exact`,
  `non_utf8_file_names_keep_their_exact_bytes_in_the_listing`.
  App-crate compile pending CI (host limit).

### FIND-009 · P2 · notepad-app/editor (IME) · Confirmed (history/modified); Suspected (undo panic)
- **Description:** Undo after CJK IME input restores interim romaji instead
  of removing the committed character; cancelling a composition marks an
  unchanged document modified. A follow-on undo panic (mid-char range) is
  suspected, not confirmed.
- **Root cause:** `replace_and_mark_text_in_range` (`editor.rs:1011-1060`)
  edits without history and bumps `version` per keystroke; commit then
  records the interim text as `removed`.
- **Remediation:** remember `(range, removed)` at first mark; commit records
  one entry (original→final); cancel restores without dirtying.
- **Test:** simulate mark(`n`)→mark(`ni`)→commit(`你`), undo = original;
  mark→cancel leaves `version==clean_version`.
- **Status:** Open (partial hardening in FIX 1): `undo()` now snaps its
  range end to a char boundary, so the Suspected mid-char undo panic
  cannot slice. The history/dirty fix itself is deferred: it changes the
  GPUI IME composition state machine, which needs live CJK runtime
  verification (and the app crate cannot compile on the audit host).

### FIND-010 · P2 · notepad-storage/documents · Confirmed
- **Description:** Read path stats then opens separately (swap race:
  regular→FIFO blocks the UI thread forever); character devices are read
  to the 64 MiB cap (`/dev/zero` allocates ~65 MB then errors); no length
  pre-check or `Vec` reserve. Sites: `documents.rs:66-95`.
- **Remediation:** open first, `fstat` the handle, refuse non-regular via
  the handle, pre-refuse `len>max`, `with_capacity`; read off the UI thread
  (with FIND-015).
- **Test:** FIFO/device paths refused promptly from the handle; oversize
  regular file refused before allocating its full size.
- **Status:** Fixed (FIX 1): open first (`O_NONBLOCK` on Unix so a FIFO
  open returns at once), `fstat` via the handle, non-regular refused,
  `len > maximum_bytes` refused before reading, capped `with_capacity`;
  test `fifos_and_devices_are_refused_by_the_open_handle`. (Behaviour
  change: character devices such as `/dev/null` are now refused instead
  of read under the cap.) Background reads remain FIND-015.

### FIND-011 · P2 · notepad-storage/documents · Confirmed
- **Description:** `resolve_links` (`:35-50`) caps at 40 hops with no cycle
  detection: a symlink cycle returns a still-symlink path, so rename
  replaces the link itself; the link can also be repointed between
  resolve/probe/rename (TOCTOU).
- **Remediation:** `fs::canonicalize` when the target exists; visited-set
  cycle → error; document the residual TOCTOU.
- **Test:** cyclic links `a→b→a` produce an error, never a replaced link.
- **Status:** Fixed (FIX 1): `try_resolve_links` (visited set; cycle or
  still-a-symlink after 40 hops → error) used by document + settings
  saves; legacy `resolve_links` kept as a documented fallback wrapper.
  `fs::canonicalize` not used, to preserve relative-path semantics;
  residual repoint TOCTOU documented in code. Tests
  `resolve_links_follows_chains_and_rejects_cycles`,
  `symlink_cycle_is_refused_and_links_are_kept`.

### FIND-012 · P2 · baseline/CI · Confirmed
- **Description:** The verified baseline is red: `clippy -- -D warnings`
  (CI gate) fails on 3 core lints, and the audit host cannot link or check
  the app crate at all (no `cc`/system libs), so "35 tests pass" is
  currently unverifiable. Detail + exact exits in BASELINE.md.
- **Remediation:** fix the 3 lints as code (`codec.rs:200`,
  `search.rs:115`, `settings.rs:306`), remove/justify the manifest
  warnings, pin CI to 1.101.0, re-run the full suite in a fixed env.
- **Test:** the five CI commands green end-to-end; record counts in
  BASELINE.md.
- **Status:** Partially fixed (FIX 1 + FIX 3): the 3 core lints + the
  storage test lint fixed as code; manifest warnings removed and
  `rust-version.workspace` inherited by all crates (FIX 1). CI is now
  pinned to 1.101.0 (`dtolnay/rust-toolchain@master` +
  `toolchain: "1.101.0"`, both jobs) and a `rustsec/audit-check` job was
  added (FIX 3). FIX 3 verified: `fmt --check`, `check` and
  `clippy -- -D warnings` (core+storage, `--all-targets`) exit 0 on the
  host target and for `x86_64-pc-windows-msvc` + `aarch64-apple-darwin`;
  `--all-features` / `--no-default-features` check clean (the workspace
  declares no features). Still open: app-crate clippy/check and any test
  execution need a host with `cc` + GPUI `-devel` packages (here:
  `cargo test` exit 101, `linker cc not found`, 0 tests run; workspace
  check fails in `cc-rs`/fontconfig build scripts before app code).

### FIND-013 · P2 · notepad-storage/pdf · Confirmed
- **Description:** Printed output duplicates a character and overflows the
  column width on any spaceless token longer than the column count (URLs,
  base64). `wrap_lines("abcdef",3)` → `["abcd","def"]`.
- **Root cause:** `pdf.rs:87-90` pushes the `columns+1` lookahead window
  but resumes at `chars[columns..]`.
- **Remediation:** push `chars[..columns]` in the no-space arm.
- **Test:** `wrap_lines("abcdef",3)==["abc","def"]`; leading-space case has
  no duplicate and every line `len<=columns`.
- **Status:** Fixed (FIX 1): hard-break arm pushes `chars[..columns]`;
  `columns` clamped to ≥1; test
  `hard_wrap_neither_duplicates_nor_overflows` (incl. multibyte).

### FIND-014 · P2 · notepad-app/main · Confirmed (leak/race); Suspected (quit panic)
- **Description:** Detached blink task (`main.rs:221-264`) holds a strong
  editor `Entity` and its stop flag is constant `true` — it never ends
  cleanly; `on_window_should_close` registers only after
  `open_task.await`, so an early close skips the unsaved-changes prompt.
- **Remediation:** `downgrade()` + break on failed upgrade (or store the
  `Task` in `NotepadApp`); register `should_close` synchronously.
- **Test:** close during startup still prompts; after window close the
  blink task terminates (no further updates).
- **Status:** Fixed (FIX 2): blink task holds `editor.downgrade()` and
  breaks on failed upgrade (`main.rs`); `on_window_should_close` is
  registered inside the `open_window` closure, before the startup task.
  The Suspected quit-time panic could not be reproduced or refuted
  without a runnable build; runtime close-during-startup test pending.

### FIND-015 · P2 · notepad-app · Confirmed
- **Description:** Open/save/print/list/settings all run synchronously on
  the GPUI foreground; a 64 MiB file on a slow filesystem freezes the
  window. The >16M-char warning fires *after* the expensive read/decode.
- **Remediation:** `background_spawn` the IO with cloned inputs; apply via
  weak entity guarded by captured path+version.
- **Test:** slow-FS (or injected delay) open keeps the window responsive;
  switching documents mid-load discards the stale result.
- **Status:** Fixed (FIX 2) for open/save/print/list: reads, writes,
  PDF print and folder listings run on the background executor and apply
  via `spawn_in`/`update_in`, guarded by `io_generation` /
  `save_generation` / captured directory (`app.rs`). Settings `persist()`
  deliberately stays synchronous (tiny file; write ordering matters —
  a queued save could let an older snapshot win the rename). The >16M
  warning still needs the decoded text, but no longer blocks the UI.
  Note: a save's completion (clean flag, continuations) now lands a task
  later than the keystroke; quitting is still gated on it via
  `pending_after_save`. Addendum (parent, 2026-12-28): FINAL-REVIEW
  MF-1/MF-2 are fixed — saves are chained through `write_tail` so
  renames land in request order, and completions for a since-replaced
  document apply nothing; typing + Ctrl+S + clean Alt+F4 exit verified
  live under Xvfb (see TEST-RESULTS addendum). Slow-FS timing still
  unmeasured.

### FIND-016 · P2 · notepad-app · Confirmed
- **Description:** No keyboard focus model: buttons/checks/menus are
  keyboard-unreachable; Tab cycles text boxes only, forward only. GPUI 0.3
  already provides `focusable`/`tab_stop`/`focus_next` — unused (grep 0).
- **Remediation:** `track_focus` editor/box handles; `focusable().tab_stop(true)`
  on controls; `focus_next/prev` for Tab/Shift+Tab.
- **Test:** keyboard-only pass through Find/Page Setup reaches every
  control; AT-visible controls are all tabbable.
- **Status:** Partially fixed (FIX 2): editor area and every dialog text
  field now `track_focus` their handles (`render.rs field_pub`); Tab and
  Shift+Tab (`TabBackKey`) cycle dialog fields in both directions, and
  Tab from no focus lands on the first field (was the second, FIND-027).
  Still open: buttons/checks/radios/combos are not keyboard-activatable
  tab stops — that needs per-widget focus handles plus Enter/Space
  activation plumbing, deferred as too large to land uncompiled here.
  Dialogs remain operable via Enter (default) / Esc and mnemonics.

### FIND-017 · P2 · notepad-core/search + app · Confirmed (algorithmic)
- **Description:** Find/Replace clones the full text, builds a `Vec<char>`,
  then naive O(n·m) search with per-char `to_lowercase` (`search.rs:55-78`)
  on the UI thread — adversarial or merely large inputs hang the window.
- **Remediation:** byte-based search (`str::find` fast path for match-case;
  lowercase-once/KMP otherwise), search on `&str` without cloning,
  background execution for large docs.
- **Test:** timed tests on repetitive large inputs (`'a'×1M` vs
  `'a'×1k+'b'`) complete within a stated budget; results unchanged vs
  current implementation on the characterization corpus.
- **Status:** Fixed (FIX 2): search is a single streaming KMP pass over
  `&str` (`HitIter` in `search.rs`) — no `Vec<char>` clone of the text,
  no per-position `to_lowercase`; exact old semantics kept (non-overlap
  stepping, from-restart, whole-word neighbours, lowercase-sequence
  equality). `find_next`/`replace_all_matches` also search the borrowed
  editor text instead of cloning it. Tests: existing characterization
  plus `non_overlapping_and_from_restart`,
  `unicode_case_and_multibyte_offsets`, `repetitive_input_stays_linear`
  (1M×'a' vs 999×'a'+'b' — the old scan needed ~10^9 comparisons; the
  assertion is on completion/result because this host has no linker to
  run or time it: `cargo test` exit 101, check/clippy exit 0). Before:
  O(n·m) char comparisons + O(n) `Vec<char>` + full-text clone per Find;
  after: O(n+m) comparisons, O(m) extra memory, no clone.

### FIND-018 · P2 · notepad-app/editor · Confirmed (algorithmic)
- **Description:** O(document) work per keystroke/frame/IME query:
  `char_of_byte` from byte 0, line-start vector rebuilt by copy, whole
  logical lines re-shaped per frame (a 10 MB single line allocates ~80 MB
  of tab-map per frame), `word_at`/UTF-16 conversions scan from the start.
- **Remediation:** line-local/incremental offsets, in-place `Vec::splice`
  for the index, shape only the visible window of long lines.
- **Test:** bench-style tests: 1M-line splice, typing at EOF of a large
  doc, single-huge-line frame — each within a stated budget.
- **Status:** Partially fixed (FIX 2): line starts are spliced in place
  (`splice_line_starts`, no per-keystroke index copy); byte/char/UTF-16
  conversions count from a caret-near anchor triple instead of byte 0
  (`counts_from_anchor`, maintained by `note_edit` at all five mutation
  sites) and `char_count` is O(1); `grapheme_before`/`word_at` scan only
  the caret's line; tab-free lines keep no per-byte map (`SourceMap::
  Identity` answers from the text already built for shaping — the ~8×
  per-frame table for a huge line is gone; equivalence pinned by
  `identity_source_map_matches_the_built_table`). Still open: a visible
  huge line is still *shaped* whole each frame (`shape_line` on the full
  line) — visible-window shaping is a layout redesign, and no timings
  could be measured on this host (complexity deltas only).

### FIND-019 · P2 · notepad-app/editor+render · Confirmed
- **Description:** Releasing a drag-selection outside the editor leaves
  `selecting` set (next hover keeps selecting); scrollbar drag uses fake
  300/400 px track sizes and the horizontal thumb never reflects position.
- **Remediation:** `on_mouse_up_out` with the same handlers; measure the
  real track bounds; position the h-thumb proportionally.
- **Test:** manual script §3 in GPUI-AUDIT; drag sensitivity correct at two
  different window heights/`uiScale` values.
- **Status:** Fixed (FIX 2): editor and text fields handle
  `on_mouse_up_out` like `on_mouse_up`; scrollbar drags derive the track
  size from the editor's measured viewport (`viewport_size()`) instead
  of fixed 300/400px, the horizontal drag range is content−viewport, and
  the horizontal thumb is positioned/sized proportionally
  (`thumb_fractions`, unit-tested). Manual drag script still pending a
  runnable build.

### FIND-020 · P2 · notepad-app/app+render · Confirmed
- **Description:** Every editor notify (incl. the 530 ms blink) re-renders
  the whole window and rebuilds all menus (~30 allocations), even unfocused.
- **Remediation:** notify the app view only when version/caret/selection
  state relevant to chrome changes; drop the unconditional mouse-up notify.
- **Test:** idle blink does not rebuild menus (allocation/render counter or
  flamegraph); status bar still updates on caret moves.
- **Status:** Fixed (FIX 2): `EditorState` is now its own GPUI view
  (`impl Render`), embedded as a child view, so its notifies repaint
  only the text area; the app's `cx.observe` forwards a re-render only
  when a chrome snapshot (version, caret line/col, selection, undo,
  has-text, scroll, line count, max width) changes; editor mouse-up
  notifies only on the selecting→idle transition. Before: every 530ms
  blink re-ran `NotepadApp::render` incl. `build_menus`; after: blink
  repaints the editor subtree only (by construction — no frame timings
  measurable on this host). Render-counter/flamegraph check pending a
  runnable build.

### FIND-021 · P2 · notepad-app/dialogs+render · Suspected (needs visual check)
- **Description:** Fixed-size dialogs/popups likely clip at the 400×310
  minimum window and high `uiScale` (no max-size/scroll/clamping in code).
- **Remediation:** `max_w/max_h` + `overflow_y_scroll` on dialog frames;
  clamp popups to window bounds.
- **Test:** GPUI-AUDIT script §§4–5: every button reachable at min size,
  `uiScale` 2.
- **Status:** Mitigated in code (FIX 2), visual check still outstanding:
  `dialog_frame` caps at 96% of the window in both axes, the modal layer
  scrolls vertically (`overflow_y_scroll`), and menu/context popups are
  clamped into the viewport. Remains **Suspected** until GPUI-AUDIT §§4–5
  are run at 400×310 / `uiScale` 2 on a real display.

## P3 — hardening and quality

### FIND-022 · P3 · storage/settings + app · Confirmed
Settings save errors are swallowed (`app.rs:261 let _ =`), load reads with
no size cap and overwrites a transiently-unreadable file with defaults on
the next persist, `unwrap_or_default` could write an empty file
(`settings_repo.rs:86,103`), failed temp writes leak `.tmp`, and there is
no schema version (forward-version keys are dropped on downgrade; no
autosave/crash recovery for unsaved text either). Fix: cap the read,
back up corrupt files to `.bad`, surface persist failures, propagate
serialize errors, add a version key preserving unknowns. Test: full-disk/
read-only config dir leaves existing settings intact and reports once.
**Status:** Partially fixed (FIX 1): load capped at 1 MiB, serialization
errors propagated (no empty-file write), failed temp writes no longer
leak `.tmp`. Still open: surfacing persist failures in the UI
(`app.rs persist()`), corrupt-file `.bad` backup, schema version, and
the transient-read-then-overwrite policy.

### FIND-023 · P3 · notepad-app/editor+text_input · Confirmed
IME candidate window gets whole-element bounds (`editor.rs:1062`,
`text_input.rs:349`); `TextBox` ignores `new_selected_range` and clips
long input with the caret off-view. Fix: caret-rect from layout, honor the
selected range, horizontal scroll offset. Test with a live IM (runtime).
**Status:** Fixed in code (FIX 2), live-IM test pending: editor and
`TextBox` `bounds_for_range` return the caret rectangle from the last
layout; `TextBox::replace_and_mark_text_in_range` honors
`new_selected_range`; `TextBox` keeps a horizontal `scroll_offset` so
the caret stays visible (mouse mapping and field clipping updated to
match).

### FIND-024 · P3 · notepad-app/widgets+render · Confirmed (code gaps)
A11y is partial: roles without tab stops (see FIND-016), no
`Role::Dialog`, custom elements expose no text/selection, disabled state
is color-only. Fix alongside FIND-016; verify with AT-SPI + Orca speech
(never run — do not claim compliance until then).
**Status:** Partially fixed (FIX 2): dialog frames carry `Role::Dialog`
+ `aria_label`. Tab-stop, custom-element text exposure and disabled
state remain as in FIND-016's residual; still never verified with AT.

### FIND-025 · P3 · notepad-app/actions+render · Confirmed
Seven declared actions have no binding/handler (silent no-ops if
dispatched); Ctrl+Z in a Find box undoes the editor; `textbox_with_handlers`
is dead code. Fix: wire or delete; route undo by focus (bell/no-op in boxes).
**Status:** Fixed (FIX 2): handlers wired for SaveAs/PageSetup/
WordWrap/Font/StatusBar/DarkMode/About (`render.rs`, modal-guarded);
undo routes by focus (`act_undo` no-ops while a text box is focused);
`textbox_with_handlers` deleted.

### FIND-026 · P3 · core/print_text+history, app/dialogs · Confirmed
Pub `expand_tabs("a\tb",0)` panics while `("abc",0)` returns Ok
(`print_text.rs:67-70`); two `expect`s rely on caller convention. Fix:
total contract (return input / `debug_assert`) + `let-else`; add tests.
**Status:** Fixed (FIX 1): `expand_tabs(_, 0)` returns the line unchanged
(+ test `zero_tab_width_returns_the_line_unchanged`); `history.rs` and
`dialogs_render.rs` `expect`s converted to `let-else`.

### FIND-027 · P3 · notepad-app/dispatch+dialogs, app · Confirmed (NaN crash Suspected)
GoTo invalid input silently jumps to line 1; Tab-cycle starts at the second
field (`dispatch.rs:260`); Font preview feeds `px(NaN)` for input `NaN`
(crash in layout suspected, unsanitized float confirmed); `.LOG` triggers on
`.LOGFILE` (no first-line boundary check, `app.rs:391`); duplicated
refresh-list code. Fix each at its site; unit-test the parsers.
**Status:** Fixed (FIX 2): GoTo uses `parse_go_to` (invalid input bells
and keeps the dialog; unit-tested); Tab cycle starts at the first field
and runs both directions (FIND-016); the font sample rejects non-finite
sizes before `px()` (crash itself stays Suspected — never observed);
`.LOG` requires the whole first line (`starts_with_log`, unit-tested);
the duplicated refresh-list bodies are one `apply_file_list` now.

### FIND-028 · P3 · deps/CI · Confirmed (unused) / Unverified (advisories)
`anyhow` unused in app+storage, `serde/serde_json` unused in app, `serde`
unused in storage, `time` built everywhere but used only on non-Unix (where
its UTC fallback reintroduces the bug `clock.rs` documents), `libc` listed
twice; GPUI default features pull image/http/icu surface the app doesn't
use. `cargo audit/deny/machete` are absent and CI has no audit job — the
648-crate lockfile's advisory status is **unverified, not clean**. Fix:
remove/cfg-gate deps, evaluate a minimal GPUI feature set, add
`cargo audit` + `cargo deny` to CI.
**Status:** Partially fixed (FIX 1 + FIX 3): `anyhow` and `serde`
removed from `notepad-storage`, `time` cfg-gated to `cfg(not(unix))`
(FIX 1); `serde`/`serde_json`/`anyhow` removed from `notepad-app`
(0 usages in app sources, grep-verified), `anyhow` removed from
`[workspace.dependencies]`, and the duplicate unix `libc` dev-dependency
removed from storage (tests use the normal dependency) (FIX 3). App
direct deps are now exactly the five it uses (`cargo tree`); first-party
duplicates are none (`cargo tree --duplicates` scoped is empty; the
`--target all` duplicates such as `ashpd` live inside GPUI 0.3.0's tree
and cannot be deduped without upgrading GPUI, which was not done).
CI gained a `rustsec/audit-check` job (FIX 3); until its first run,
advisories stay **unverified, not clean** (`cargo audit/deny/machete`
are absent on this host). Still open: `cargo deny` (needs a license
inventory from a real run) and GPUI feature reduction — GPUI resolves
with `default,font-kit,wayland,x11`; trimming defaults cannot be
verified while the app crate does not compile on this host, so no
feature was dropped blind.

### FIND-029 · P3 · tests · Confirmed
Weak/vacuous spots: PDF tests are substring/fuzzy (`/Count 4 OR 5`);
unix-only asserts skip as root; storage temp dirs flake after a crashed
run; the TZ test races process-global env under `unsafe`; the symlink
listing test asserts unix-only names unconditionally (predicted Windows
CI failure — Suspected until a Windows run confirms). No tests cover
editor movement, IME, dispatch, dialogs, or `replace_document` (FIND-001).
Fix per test; add the regression tests named in FIND-001…021 as they land.
**Status:** Partially fixed (FIX 3). The Windows failure is now
**Confirmed** without a Windows machine: `clippy --target
x86_64-pc-windows-msvc -- -D warnings` failed on `unused variable: link`
(`tests/documents.rs`), and the unconditional names assert would fail at
runtime; fixed by cfg-gating the link and its assertions (plain
overwrite is now asserted on every platform) — Windows/macOS-target
clippy exits 0. PDF multipage test asserts the exact `/Count 4`
(54 lines/page × 200 lines), the page-object count, and that `startxref`
points at `xref`. Temp dirs are unique per call (pid + counter + nanos)
in all three test helpers, so parallel/crashed runs cannot collide.
The TZ test holds a `Mutex` and restores the previous `TZ`. The three
chmod tests assert the root outcome (save succeeds, no temp leak)
instead of passing silently as root (root branches are check-verified
only; this host runs as uid 1000). Added 14 tests (55 → 69):
`invalid_utf8_edges_fall_back_without_panicking`,
`every_ansi_byte_round_trips`, `empty_oversized_and_word_edges`,
`backspacing_joins_backwards_and_breaks_do_not_join`,
`trim_drops_the_oldest_entries_first`,
`boundary_values_are_kept_or_rejected_as_documented`,
`offsets_past_the_end_clamp`, `hour_edges_and_modified_order`,
`filter_matching_is_case_insensitive_and_needs_the_dot`,
`integer_codes_map_as_saved`, `uppercase_codes_and_tab_stop_edges`,
`empty_text_and_wrap_edges`, `empty_and_exactly_maximum_files_read_back`,
`unusable_files_load_as_defaults_and_disabled_save_is_a_noop`.
Still open: editor movement/IME/dispatch/dialogs need a `#[gpui::test]`
harness (`EditorState::new` requires a GPUI `Context`, so plain
`#[test]` cannot construct it), and **no test has executed yet** — this
host cannot link (`cargo test` exit 101); all new tests are verified by
`check` + `clippy -- -D warnings` on three targets, pending a CI run.

### FIND-030 · P3 · storage/printing+packaging · Confirmed (cmd quoting Suspected)
Print PDFs (full document text) sit in the cache 24 h with default perms,
written non-atomically; the cache base can fall back to a relative
`.cache` in the CWD (`printing.rs:62`); the viewer `Child` is never waited
on and spawn-success is reported as print-success; Windows `cmd /C start`
quoting with `&`/quotes in paths is suspect (untested); near-max-length
names can exceed the 255-byte filename limit; paste has no size cap (the
64 MiB open cap is bypassable in-memory); macOS entitlements grant
JIT/unsigned-memory/library-validation exceptions (likely Godot leftovers).
Fix: `0700` dir/`0600` files, atomic write, absolute-only cache base,
truncate the safe name, cap paste growth with a prompt, audit entitlements.
**Status:** Open. Entitlements sub-item audited (FIX 3):
`packaging/macos/entitlements.plist` is referenced only by the Godot
pipeline (`tools/release-macos.sh`; `docs/MACOS-RELEASE.md` calls them
"the entitlements Godot needs"), and Rust packaging
(`packaging/rust/`) does not use it — so the file was left untouched for
the Godot build, and any future Rust macOS signing must start from an
empty/minimal entitlement set verified on a Mac, not this plist.
All other sub-items untouched.

### FIND-031 · P3 · runtime verification debt · Unverified
Nothing GUI-level was executed in this audit. Outstanding: synchronous
clipboard reads on Wayland (`read_from_clipboard` vs `_async`), Paste
enablement staleness, the no-display startup hang (exit 124, no
diagnostic — should GPUI fail fast?), X11 vs Wayland, HiDPI/Retina, DnD,
compositor window-menu/resize, IME/CJK end-to-end, Windows/macOS runtime
(compile-checked in CI design only), and all recorded perf numbers. Close
by running the GPUI-AUDIT manual script plus native Windows/macOS sessions
and recording results in FEATURE-VERIFICATION.md /
PLATFORM-COMPATIBILITY.md — not by reasoning from code.

## Fixer notes

- Suggested first batch (all small, independent): FIND-001, FIND-003,
  FIND-004, FIND-013, then FIND-002 (needs the `#[gpui::test]` harness).
- FIND-005+006+011 touch the same save path — do them as one reviewed
  storage change with the symlink/fsync tests together.
- Measurement plan for FIND-015/017/018/020: hyperfine cold/warm starts at
  1 KB/1 MB/16 MB/60 MB + a 10 MB single-line file; criterion benches for
  `search`/`codec`; flamegraph typing at EOF; 60 s idle CPU. No benches
  exist yet (`find benches` = 0). Do not invent numbers before measuring.

## Validation outcome (2026-12-28)

All Fixed/Partial statuses above were re-checked in the validation run
(see [TEST-RESULTS.md](TEST-RESULTS.md)): `cargo fmt --all -- --check`
exit 0; scoped check/clippy `-D warnings` exit 0 (baseline clippy gate
was 101); every workspace build/test command exits 101 on the missing
C toolchain — an environment failure, unchanged from BASELINE. No
finding can move from "fixed in code" to "verified at runtime" until
the suite and the GUI run on a working host; FIND-012 (end-to-end green
suite), FIND-021 (visual check) and FIND-031 (all runtime verification)
therefore remain open, along with FIND-007, FIND-009, the remainders of
FIND-016/018/022/024/028/029/030, and the suspected sub-claims noted
inline (IME-undo panic, Windows quoting, and similar).

## Parent remediation addendum (2026-12-28)

- **MF-1 (P1, save ordering) Fixed:** `do_write` chains each save after
  the previous `Task` (`write_tail` in `app.rs`); regression coverage
  `concurrent_writes_to_one_path_never_tear` (storage) plus live
  type-and-save verification. FIND-015 is Fixed again.
- **MF-2 (P2, stale save completion) Fixed:** completions check the
  captured `io_generation`; `set_document` clears stale continuations.
- **MF-3 (P2, non-Linux umask) Fixed:** `new_file_mode` yields 0600
  where the umask cannot be read (non-Linux Unix) instead of 0644;
  test `new_file_mode_is_owner_usable_and_never_broad`. Test total is
  now 71 (was 69).
- **App-crate compile errors found by first real build, fixed:**
  `role`/`overflow_y_scroll` need stateful divs in GPUI 0.3.0
  (`dialog_frame`, modal scroll wrapper); deprecated
  `ScrollWheelEvent`/`on_scroll_wheel` renamed; dead code removed so
  workspace `clippy -D warnings` passes with no new `#[allow]`.
- **MF-4 partially closed:** full workspace validation is green in a
  CI-mirror container (see TEST-RESULTS addendum); the GitHub CI run
  on `main` is the remaining half. FIND-007/009/021/031 and the other
  remainders above stay open exactly as recorded.
- **First CI run triage (2026-12-28):** Linux job green. macOS failed
  one test — `non_utf8_file_names_keep_their_exact_bytes_in_the_listing`
  cannot create its fixture on APFS (EILSEQ); the test is now gated to
  Linux, the only CI platform where byte file names exist. The audit
  job found one vulnerability, RUSTSEC-2026-0724 in transitive
  `zbus` 5.19.1 (GPUI 0.3.0 Linux a11y stack; no compatible update —
  `cargo update` locks 0 packages): ignored with rationale in
  `.cargo/audit.toml` as the FIND-028 remainder, to drop when GPUI
  moves to zbus 6. Unmaintained-crate warnings (paste, ttf-parser,
  zbus 5 family) are informational and upstream-owned.
