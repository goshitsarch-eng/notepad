# Platform compatibility

Compile evidence and runtime evidence are kept separate throughout —
conflating them is how "supported" claims go wrong. Bottom line:
**runtime-verified only on Linux aarch64/Wayland (prior documented runs,
not re-run in this audit); everything else is compile-level design or
unrun.** CI (`.github/workflows/ci-rust.yml`) checks the full workspace on
native Windows/macOS runners but tests only core+storage there, and
whether it has ever executed remotely was not verified.

## Matrix

| Platform | Compile | Runtime | Notes |
|----------|---------|---------|-------|
| Linux aarch64, Wayland | Blocked on audit host (no `cc`/libs; prior builds exist) | Prior docs only (`performance-report.md`, lavapipe) | Audit host itself; stale Dec-27 binaries. Sync clipboard on Wayland unverified (FIND-031). |
| Linux x86_64, Wayland/X11 | CI-designed (ubuntu-latest + system deps) | Unrun | `target/` has no x86_64 runtime evidence. |
| Linux X11 (any arch) | `x11` feature on | Unrun | Flatpak manifest still targets the Godot binary (below). |
| Windows | CI-designed (`check --all-targets` + core/storage tests) | Unrun | Rename-retry sleeps (≤1 s on UI thread), named-pipe read gap (`is_pipe_or_socket` stub returns false), `cmd /C start` quoting suspect, permission-keep is a no-op, clock may fall back to UTC. Predicted symlink-test failure (FIND-029). |
| macOS | CI-designed (same as Windows) | Unrun | Settings go to `~/.config`, **not** `~/Library`; no Cmd-key idiom (shortcuts are Ctrl/Alt on every OS, grep `cmd-/super-` = 0); blink-task quit behavior under explicit quit mode inferred only (FIND-014); entitlements likely over-privileged (FIND-030). |
| 32-bit (any) | Not configured | Unrun | `clock.rs` `time_t` truncation suspected; no target triples in repo. |

## Platform seams in the code (read, not executed off-Linux)

- `storage/clock.rs`: unix `localtime_r` vs non-unix `time`-crate offset
  (`unwrap_or(UTC)` — the exact silent-UTC failure the unix path exists to
  avoid; on Windows/macOS the multithreaded-offset failure mode applies).
- `storage/documents.rs`: unix FIFO/socket refusal + mode preservation vs
  non-unix stubs; Windows-only replace retries `[50,150,300,500]` ms.
- `storage/printing.rs`: `xdg-open` / `open` / `cmd start` by `target_os`;
  cache bases differ per OS (`~/Library/Caches`, `%LOCALAPPDATA%`, XDG).
- `storage/settings_repo.rs`: `%APPDATA%` on Windows, XDG/`~/.config`
  elsewhere (including macOS), `portable.txt` beside the exe wins.
- App crate has no `cfg` outside tests and reads no `scale_factor`: GPUI
  handles display scale/Retina; the manual `uiScale` is partial (FIND-021).
  Graphics backends (Vulkan/Metal/DirectX) and windowing backends are
  GPUI 0.3's, selected upstream — `gpui_platform` features
  `wayland/x11/font-kit` are enabled unconditionally in the workspace
  manifest and their effect on Windows/macOS builds was inferred from CI
  design, not inspected in upstream cfgs.

## Packaging reality

- **Rust:** only `packaging/rust/build-linux-tarball.sh` (native-arch
  `cargo build --release`, best-effort `strip`, tarball; no signing or
  checksums). There is no Rust Flatpak/Windows/macOS packager.
- **Legacy files package the Godot binary, not `xp-notepad`:**
  `packaging/flatpak/*` (references `xp_notepad`/`libnotepad.so`,
  `--filesystem=home --socket=x11`), `packaging/windows/xp-notepad.iss`
  (references a `release.yml` workflow that doesn't exist),
  `packaging/macos/*`, `export_presets.cfg`. Treat them as historical
  until ported; do not ship them as Rust artifacts.
- Version `0.2.0` is hand-synced across `Cargo.toml`, `APP_VERSION`,
  presets, and the `.iss` — single-source it when packaging is ported.
- Toolchain drift: `rust-toolchain.toml` pins 1.101.0 but CI floats on
  `@stable`; workspace `rust-version = "1.85"` vs GPUI 0.3's real MSRV is
  unverified.

## What would close this file

Native sessions, in order: (1) green `ci-rust.yml` run recorded with its
toolchain; (2) the GPUI-AUDIT manual script on Linux Wayland **and** X11;
(3) Windows run covering rename-retry, `cmd start` with awkward paths,
named pipes, the symlink test; (4) macOS run covering quit behavior,
Retina, settings location, entitlements necessity; (5) Orca speech pass.
Until then, README/acceptance language should keep saying Windows/macOS
runtime is unverified.
