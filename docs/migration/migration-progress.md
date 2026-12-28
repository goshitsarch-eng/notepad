# Migration progress

Branch `rust-gpui-migration` · baseline tag `pre-rust-baseline-0.2.0` ·
original untouched on `main`.

## Done

- Repository audit, baseline tag, feature inventory (40 features, F-01…F-40).
- Rust 1.101.0 + GPUI 0.3.0 selection, pinned (`rust-toolchain.toml`, `Cargo.lock`).
- `notepad-core` ported from `native/src/domain` + `text_codec` (byte-faithful).
- `notepad-storage` ported from `native/src/data` (atomic save, settings, PDF).
- GPUI application: editor, menus/context menu, Find/Replace, Go To, Font,
  Page Setup, Open/Save As, message boxes, Help, About; lifecycle flows with
  the original wording; CLI `/A /W /P`; drag-and-drop open; dark mode.
- 35 Rust tests passing; runtime smoke on Wayland (screenshot inspected);
  `/P` verified end-to-end (PDF opened in system viewer).
- Centralized theme tokens + reusable widgets for the future GoshUI phase.

## In progress / next

- Independent sub-agent review + verification: DONE. Blocker (temp-write
  fallback could truncate) and majors (UTC timezone leak, word motion, Find
  empty-query/backward-Replace, Save As `.txt`, stale save continuation)
  fixed with regression tests. Release binary measured at 39 MiB.
- Performance table: sizes recorded; scripted startup/RAM still owed.
- Apply `uiScale` as content scale; clamp restored window position.
- Selected-text run colour; horizontal scrollbar thumb geometry.
- AccessKit names/roles for controls (port `xp_accessibility` intent).
- Native Windows/macOS runs (CI first, then hardware/VM verification).
- Scripted GUI interaction pass (menus, each dialog, find/replace, resize
  matrix 800×600…3840×2160, scaling 100–200%) — needs input injection.
- Product decision: custom Luna window frame vs platform decorations (F-03).

## Resume notes

Build locally with the project toolchain (`rust-toolchain.toml`) plus the
system packages in `technology-baseline.md`. On this development machine the
compiler/headers live in `~/gccroot` with wrappers in `~/gcc-bin`;
`source ~/cargo-env.sh` reproduces the environment. That local setup is not
part of the repository.
