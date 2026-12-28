# Final review — adversarial pass over the audit diff (2026-12-27)

Scope: full `git diff cb99b52` (27 files, +2289/−508) plus the untracked
`docs/engineering-audit/` set, reviewed as another engineer's work.
Every claim below was re-derived from bodies read in this pass, not from
the earlier fix summaries. Fresh commands in this pass (cargo 1.101.0,
aarch64): `cargo fmt --all -- --check` exit 0; scoped
`clippy -D warnings` Finished (exit 0); scoped `cargo test` still fails
to link (no `cc`), 0 of 69 `#[test]` executed (count re-verified: 69).

## Verdicts by area

### Feature regressions — FAIL (one new race, see MF-1/MF-2)
The synchronous save became a background write in
`crates/notepad-app/src/app.rs:788-818` (`do_write`). Two saves in
flight run concurrently on GPUI's `ThreadedDispatcher`
(`gpui-0.3.0/src/platform/threaded_dispatcher.rs:131`,
`available_parallelism` workers), and the `save_generation` guard only
protects the UI callback — it cannot order the two renames inside
`DocumentRepository::write`. An older snapshot can therefore rename
over a newer one while `finish_write` marks the document clean at the
newer `saved_version`: silent data loss that the baseline (synchronous
writes) could not produce. Separately, `finish_write`
(`app.rs:820-851`) is not guarded by `io_generation`: `set_document`
(`app.rs:438`) bumps only `io_generation`, so a save that completes
after File>New/Open overwrites `self.path`/`clean_version` for the
newly shown document.

### New panics — PASS with notes
No new `#[allow]`, `unsafe`, or production `unwrap`/`expect` was added
(diff grep clean; new indexing `handles[next_focus_index(...)]` in
`dispatch.rs:313` is guarded by the `is_empty` return at :309).
`SourceMap::Table::at` keeps the old `table[display]` indexing
contract; the new `Identity` arm snaps down (`snap_to_boundary`,
`editor.rs:295`), matching the old per-byte table. Editor anchor
counting (`counts_from_anchor`/`note_edit`, called at `editor.rs:511,
553, 1284` — all three mutation paths) is internally consistent on
inspection, but it is exactly the kind of arithmetic that needs the
un-run tests; treat as unverified, not proven.

### Data compatibility — PASS with one watch item
Settings JSON keys/defaults are unchanged (`settings.rs` diff is a
struct-literal rewrite with identical key handling, re-read in full).
Encodings and the on-disk text format are untouched semantically;
search semantics were diffed against baseline `index_of`/`find`/
`replace_all`: non-overlapping hits, resume-at-`index+length` after
rejected whole-word hits, and backward scan all match the KMP
replacement (`search.rs:70-264`). Watch item: files are now refused
unless regular (`documents.rs:112`) and settings >1 MiB load as
defaults (`settings_repo.rs` `MAX_SETTINGS_BYTES`) — intentional, but
both are behavior changes a user with a FIFO workflow or a hand-padded
settings file will feel. The symlink/hardlink notes under FIND-007
stand (still Open, correctly not claimed fixed).

### Performance regressions — UNVERIFIED (no numbers exist)
Complexity deltas are real (KMP O(n+m); in-place line-start splice;
child-view repaint), but the save path now does `sync_all` + directory
sync on every save and the editor repaint split depends on GPUI view
caching behaving as assumed. No wall-clock measurement exists on
either side (PERFORMANCE-REPORT.md is honest about this). Any "faster"
claim beyond complexity is currently unsupported.

### Platform breaks — FAIL on one sub-item (MF-3)
`new_file_mode` (`documents.rs:322-333`) reads the umask from
`/proc/self/status`, which exists only on Linux. On macOS/BSD
(`cfg(unix)` includes them; a macOS release path exists) it silently
falls back to 022, so a user running with umask 077 gets new documents
at 0644 instead of 0600 — a privacy regression vs a plain create.
Cross-target clippy (windows-msvc, aarch64-apple-darwin) passing in
FIX 3 checks types only; no non-Linux runtime has executed any of this.

### Test gaming — PASS
No `#[allow]` added, no assertion weakened on re-read: the PDF tests
got stricter (exact `/Count`), the chmod tests assert the root branch
instead of skipping, and removed asserts in `tests/documents.rs` were
replaced by cfg-gated equivalents (the Windows `unused variable: link`
failure was genuine and is genuinely fixed). The honest limit is
execution: 34 new tests (35→69) have never run anywhere.

### Documentation accuracy — MINOR FAIL
Docs are dated 2026-12-28; today is 2026-12-27. FIND-015 is marked
"Fixed (FIX 2)" although it introduced MF-1/MF-2 — it should read
Partially fixed until saves are serialized. All other "Fixed" labels
carry the validation addendum ("fixed in code, not yet executed"),
which keeps them defensible. Counts re-checked: 31 findings, 69 tests,
diff stat +2289/−508 — all match the docs' claims.

### Unnecessary changes — PASS
The diff stays inside the findings' scope; dependency removals
(app `serde`/`serde_json`/`anyhow`, workspace `anyhow`, duplicate
storage `libc`) were grep-verified unused, and no drive-by refactors
or formatting sweeps were found outside touched files. One nit:
`.github/workflows/ci-rust.yml` now references
`dtolnay/rust-toolchain@master` and `rustsec/audit-check@v2` — mutable
refs; pin by SHA when CI next changes.

## Must-fix list

1. **MF-1 (P1)** Serialize document saves: chain each background write
   after the previous one (or single-flight with a queued latest), so
   rename order matches save order. `app.rs:do_write`. Until then
   FIND-015 is not "Fixed".
2. **MF-2 (P2)** Capture `io_generation` in `do_write` and ignore
   `finish_write` when the shown document changed mid-save.
3. **MF-3 (P2)** `new_file_mode` must not assume `/proc` on non-Linux
   Unix: use a real umask query (or create-then-stat a probe) on
   macOS/BSD, or fall back to 0600 instead of 0644 there.
4. **MF-4 (release gate)** First green CI run: `cargo test
   --workspace` (69 tests), workspace `clippy -D warnings`, release
   build, audit job triage, then the GPUI-AUDIT manual script. The app
   crate has never compiled in this audit; nothing ships before this.

Everything else suspicious was chased and cleared above (search
semantics, settings compat, focus index guard, anchor call sites,
temp-file exclusivity). Unresolved rather than passed: all runtime
behavior, all perf numbers, FIND-007/009, and the FIND-016/018/022/
024/028/029/030/031 remainders exactly as FINDINGS.md records them.

## Closure addendum (parent, 2026-12-28)

- **MF-1 fixed:** saves chain through `write_tail` in `app.rs`
  (each awaits the previous `Task`); storage regression test
  `concurrent_writes_to_one_path_never_tear`; live Ctrl+S save
  verified under Xvfb. FIND-015 is Fixed again.
- **MF-2 fixed:** `do_write` captures `io_generation`; stale
  completions apply nothing; `set_document` clears
  `pending_after_save`.
- **MF-3 fixed:** non-Linux Unix `new_file_mode` returns 0600
  (privacy-safe fallback, no new `unsafe`); unit test added.
- **MF-4 partially closed:** in a CI-mirror container the full
  suite is green — fmt/check/clippy `-D warnings`/test (71 passed,
  debug + release)/release build/doc — and the first real compile
  surfaced and fixed two GPUI 0.3 API errors (`role`,
  `overflow_y_scroll` need stateful divs) plus the pre-existing
  warning debt, with no `#[allow]` added. GUI smoke + scripted
  menu/save/exit ran under Xvfb/lavapipe. Remaining: the GitHub
  CI + audit jobs on `main`, and native Wayland/Windows/macOS runs.
- Doc dates: 2026-12-28 is correct in UTC. Mutable CI action refs
  (`@master`/`@v2`) left as a recorded nit for the next CI change.
- Parent self-review of the delta found no further must-fixes;
  the removed-as-dead O(1) `char_count` (FIX 2) took its write-only
  `char_total` field with it, deleting two whole-document recounts.
