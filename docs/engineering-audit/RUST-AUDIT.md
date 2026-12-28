# Rust audit (workspace code, read-only)

Scope: all 30 first-party Rust files (9,861 lines) read in full by Scope B;
the P1/P2 bodies below were re-read during synthesis. No `cargo build/test`
was possible on the audit host (see BASELINE.md), so compile/test state
comes from the scoped `check`/`clippy` runs there. **Headline: no P0; one
confirmed P1 panic; the production panic/unsafe surface is otherwise
unusually small.** Finding IDs refer to FINDINGS.md.

## Panic and unsafe surface (inventoried, then read)

Production counts: `unwrap()` 0, `panic!()` 0, `todo!/unimplemented!()` 0,
`unreachable!()` 0, `#[allow(...)]` 0; `expect` 2, `assert!` 1, `unsafe`
1. Test code accounts for the remaining 65 hits and is unobjectionable.

- `dialogs_render.rs:14 expect` — guarded only by caller convention
  (`render.rs:973 if self.find.is_some()`); safe today, convert to the
  `let-else` its sibling dialogs already use (FIND-026).
- `history.rs:118 expect` — after an `entries.last()` check with no
  intervening mutation; safe, style only.
- `print_text.rs:70 assert!(tab_width != 0)` in **pub** `expand_tabs` —
  re-read and confirmed inconsistent: `expand_tabs("abc", 0)` returns early
  (:67, no tab) while `expand_tabs("a\tb", 0)` panics. Only internal caller
  passes 8 (`pdf.rs:73`). Fix the contract, add the test (FIND-026).
- `clock.rs:13-28 unsafe localtime_r` — re-read; invariants hold (reentrant
  variant, stack `tm`, null checked, zeroed is valid for `tm`). **Keep it:**
  the alternative (`time` crate local offset) is the documented
  multithreaded-UTC bug. Residual: `as libc::time_t` truncation on 32-bit
  targets is Suspected only — no 32-bit target is configured.

## Confirmed defects (root causes)

- **FIND-001 (P1)** `editor.rs:281-292 replace_document` clamps old byte
  offsets into the new text without snapping to a char boundary (and keeps
  `marked_range`/`top_line`). Replace All `"x" → "é"` with the caret after
  the match leaves `head=1` inside `é`; `caret_line_col` (`editor.rs:235`)
  then slices `text[0..1]` and panics. Old-document byte offsets must never
  be reused in a new document.
- **FIND-009 (P2)** IME marked edits (`editor.rs:1011-1060`, re-read)
  mutate text and bump `version` with no history entry; the commit records
  the *interim* text as `removed`, so Undo restores romaji instead of
  removing the committed character, and a cancelled composition still marks
  the document modified. A stronger claim — that undo can then panic
  mid-char — is Suspected, not confirmed.
- **FIND-008 (P2)** `main.rs:140 std::env::args()` panics on any non-UTF-8
  argument (std-documented); the Open dialog also rebuilds the chosen path
  from a lossy name (`files.rs:79`, `app.rs:876-893`, re-read) instead of
  using `DirectoryEntry.path`, so non-UTF-8 files can't be opened there.
- **FIND-013 (P2)** `pdf.rs:79-90 wrap_lines` (re-read) pushes a
  `columns+1`-char lookahead window in the hard-break arm but resumes at
  `chars[columns..]`, printing one character twice and overflowing the
  column width on any long spaceless token.
- Durability items (no `sync_all`, truncate-in-place fallback, predictable
  temps) are covered in FINDINGS FIND-004…006; bodies re-read in
  `documents.rs`/`settings_repo.rs`.
- Swallowed errors: `app.rs:261 persist()` discards every settings-save
  error; `settings_repo.rs:86` reads settings with no size cap and `:103`
  would write an empty file if serialization ever failed (FIND-022).
  Smaller nits (GoTo invalid input → line 1, Tab-cycle off-by-one
  `dispatch.rs:257-261`, Font preview `NaN` reaching `px(NaN)` —
  unsanitized float confirmed, crash Suspected) are FIND-027.

## Performance shape (algorithmic reading, not measured)

Per keystroke: `char_of_byte` counts from byte 0 (`metrics.rs:61-67`), the
line-start vector is rebuilt by copy (`editor.rs:117-137`), and prepaint
re-expands/re-shapes whole logical lines. Per Find: full-text clone +
`Vec<char>` + naive O(n·m) `index_of` with per-char `to_lowercase`
(`search.rs:55-78`, re-read). Per save: the text is cloned twice
(`app.rs:653`, `:679`). Menus are rebuilt (~30 `String`s) on every render,
including the 530 ms caret blink. None of this is a correctness bug on
small files; on the explicitly supported 64 MiB / 16M-char documents it is
a hang risk (FIND-017, FIND-018). Severity will be set by measurement, not
by this reading — a bench plan is noted in FINDINGS.

## Concurrency

There is effectively none to race: five async/spawn sites total (window
task + blink timer in `main.rs`, one `cx.observe`, the Windows rename-retry
`thread::sleep` — up to 1 s on the UI thread, `documents.rs:187` — and the
viewer `Command` spawn, whose `Child` is dropped unwaited). No channels,
locks, or user threads in production. The one real hazard is test-only:
the TZ test mutates process-global env under `unsafe` while tests run in
parallel (`tests/documents.rs:213,218`) — serialize it or run it in a child
process (FIND-029).

## What is already good (don't regress it)

Typed `FileError` with kind mapping; total/clamped settings parsing with
damage tests; bounds-checked codec (BOM priority, surrogate/odd-byte →
U+FFFD, CP1252, custom UTF-8 validator equivalent to std); boundary-safe
grapheme/UTF-16 conversions; the splice property test. The clippy debt is
exactly 3 core lints + manifest warnings (BASELINE.md) — fix them as code,
never by adding `#[allow]`.
