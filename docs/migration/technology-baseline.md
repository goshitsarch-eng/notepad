# Technology baseline

Selected on branch `rust-gpui-migration` (baseline tag `pre-rust-baseline-0.2.0`).

## Rust

| Item | Selection |
|---|---|
| Toolchain | Rust **1.101.0** (stable, 2026-12-22), Cargo 1.101.0 — pinned in `rust-toolchain.toml` with `rustfmt` and `clippy` |
| Edition | 2021 workspace-wide (`rust-version` floor 1.85 for library crates; the pinned toolchain is what CI uses) |
| Targets verified | `aarch64-unknown-linux-gnu` (this machine: build + tests + GUI run) |
| Targets configured | Linux x86-64/arm64, Windows x86-64/arm64, macOS Apple Silicon/Intel — via GPUI backends; see `platform-compatibility.md` for what is actually verified |
| Nightly | Not used |

## GPUI

| Item | Selection |
|---|---|
| Version | **gpui 0.3.0** + **gpui_platform 0.3.0** from crates.io (Zed's GPU-accelerated UI framework, Apache-2.0). Exact versions locked in `Cargo.lock`; no moving Git dependency |
| Entry point | `gpui_platform::application().run(...)` (0.3 API) |
| Linux backends | Wayland + X11 (`gpui_platform` features `wayland`, `x11`), `font-kit` for system fonts |
| Rendering | wgpu-based renderer (`gpui_renderer_wgpu`); needs Vulkan (hardware or Mesa lavapipe software Vulkan) |
| Text/IME | `EntityInputHandler` on the editor and single-line fields (UTF-16 selection protocol, marked text) |
| Clipboard | `App::read_from_clipboard` / `write_to_clipboard` |
| Drag and drop | `ExternalPaths` drops on the root view |
| Accessibility | GPUI 0.3 ships AccessKit integration (`accesskit_unix` etc.). The original app's per-control accessibility names/roles are **not yet ported** — see `known-limitations.md` |
| Native menus/dialogs | Not used, matching the original design: menus and dialogs are drawn inside the window (XP-style), which is also what the Godot build did |

Verified against the published 0.3.0 sources in the local Cargo registry
(`gpui-0.3.0/examples/input.rs`, `hello_world.rs`, `src/text_system.rs`,
`src/window.rs`), not against memory: several 0.2-era APIs changed
(`cx.open_window` returns a `Task`, `Entity::update` is infallible,
`style.font_size.to_pixels(rem_size)`, blanket `IntoElement` for `Element`).

## Other dependencies

| Crate | Why | Notes |
|---|---|---|
| `serde`, `serde_json` | `settings.json` — the exact same file and keys as the Flutter/Godot versions | `Cargo.lock` committed |
| `unicode-segmentation` | Grapheme/word boundaries for caret movement (same role as Godot's string ops) | Also used by GPUI's own examples |
| `time` (local-offset) | Local clock for Time/Date, `.LOG`, file-list dates, print headers | Replaces Godot `Time` |
| `anyhow` | Error propagation in storage/bin glue | User-facing errors stay `FileError` |

No Electron/Chromium/WebView, no second GUI framework. The PDF writer is our own
port of `PdfBuilder` (no print crate), and the text codec is hand-ported so
byte-level behaviour (BOMs, CP1252, UTF-16 guessing) matches the C++ exactly.

## Build prerequisites (Linux)

Rust toolchain (rustup reads `rust-toolchain.toml`), a C compiler, and headers
for fontconfig, freetype, wayland, vulkan-loader, libxkbcommon (+ x11), libxcb,
libdrm, mesa-gbm. On Fedora: `gcc fontconfig-devel freetype-devel wayland-devel
vulkan-loader-devel libxkbcommon-devel libxkbcommon-x11-devel libxcb-devel
libdrm-devel mesa-libgbm-devel expat-devel`. CI installs the equivalents.
