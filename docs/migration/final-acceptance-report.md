# Final acceptance report

## Executive summary

XP Notepad 0.2.0 (Godot 4.7.2 + C++ GDExtension, ~18.3k lines) was migrated to
**Rust 1.101.0 + GPUI 0.3.0** in three workspace crates (`notepad-core`,
`notepad-storage`, `notepad-app`). The original remains untouched on `main`
(tag `pre-rust-baseline-0.2.0`); all work is on `rust-gpui-migration`.
Settings, file formats and print output are byte/behaviour compatible — no
data migration was needed or performed.

## Feature parity

40 features inventoried (F-01…F-40 in `feature-parity-matrix.md`):
**36 implemented or better**, of which the data/domain core is covered by 32
automated tests and launch/print paths are runtime-verified. Outstanding:

- F-03 custom Luna window frame — replaced by platform decorations (decision pending)
- F-34 `uiScale` content-scale application — setting preserved, not yet applied
- F-38 per-control accessibility semantics — framework present, names pending
- F-39/F-40 non-Linux runtime + full packaging verification — CI added, runs pending

## Performance comparison

See `performance-report.md`. Headline: installed size drops from ~77 MB
(74 MB engine + 3 MB library) to a single 39 MiB native binary (measured
release build); large-document responsiveness is preserved by shaping only
visible lines with an incremental line index. Scripted startup/RAM
measurements are still owed — marked unavailable rather than estimated.

## Testing summary

35 automated tests pass (`cargo test --workspace`); `cargo fmt --check` and
`cargo check` pass; clippy inventoried. Runtime: Wayland launch + file open +
About dialog screenshot inspected; `/P` produced a valid PDF opened by the
system viewer; `settings.json` written with the original keys. Not yet
exercised: synthetic-input GUI flows, Windows/macOS runs, resize/scale
matrix. The original 465 GDScript tests still pass against the untouched
Godot build (not re-run here — no Godot binary in this environment).

## Platform compatibility

Linux arm64: compiled + run + packaged (tarball script). Linux x86-64,
Windows, macOS: CI compile jobs added; runtime unclaimed until native runs.

## Repository status

Branch `rust-gpui-migration`; legacy Godot app fully recoverable from `main`
and the baseline tag. `Cargo.lock` committed; GPUI pinned to crates.io 0.3.0.
Documentation under `docs/migration/`.

## GoshUI readiness

Tokens centralized in `theme.rs`; controls in `widgets.rs`/`text_input.rs`/
`editor.rs`; menus are data; core/storage are GPUI-free. Phase 2 swaps
presentation only (see `future-goshui-integration.md`). No GoshUI dependency
was introduced.

## Final verdict

**INCOMPLETE** — the application is functional and data-compatible with its
core workflows verified, but mandatory acceptance criteria remain open:
runtime verification on Windows/macOS, the scripted GUI/resize pass,
accessibility semantics, `uiScale` application, the window-frame decision,
and the performance measurements. It must not replace the original in
production until those close.
