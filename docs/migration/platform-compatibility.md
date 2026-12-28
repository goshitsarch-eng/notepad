# Platform compatibility

Honest status per target. "Verified" means executed here, not inferred.

| OS / arch | Compiles | Runs | Packaged | Notes |
|---|---|---|---|---|
| Linux arm64 | Yes | **Yes** (Wayland session, this machine; screenshot + `/P`) | tarball script | Primary development target |
| Linux x86-64 | CI job added | Not run here (no x86-64 host) | tarball script | GPUI supports Wayland + X11 |
| Windows x86-64 | core+storage check passes from Linux; app needs Windows SDK (CI native runner) | Not run | Inno Setup script retained from original | Needs a Windows runner for runtime proof |
| Windows arm64 | Not attempted | Not run | — | GPUI 0.3 targets Windows; unproven here |
| macOS Apple Silicon + Intel | core+storage check passes from Linux; app needs Metal toolchain (CI native runner) | Not run | `.app` assembly documented | Needs macOS runner; signing/notarization need certificates |
| macOS Intel | Not attempted | Not run | — | Universal binary would need both targets + `lipo` |

Do not claim support beyond this table. The original's own matrix was similar
(Windows header-checked, macOS/Linux run) — the Rust port must earn each cell
with a native run before release notes mention it.

Platform specifics in the code: settings/print-cache locations per OS,
`xdg-open`/`open`/`cmd /C start` for the PDF viewer, Unix permission
preservation (cfg-gated), Windows replace-retry delays (cfg-gated default).
Window decorations, file drops, clipboard and IME come from GPUI's platform
backends (Wayland, X11, Win32, AppKit).
