# Test results — validation run (2026-12-28)

Final validation after FIX 1–3. Every command ran fresh in this session
with `PATH="$HOME/.cargo/bin:$PATH"` (cargo/rustc 1.101.0, host
`aarch64`, `DISPLAY=:0`, `WAYLAND_DISPLAY=wayland-0`). Exit codes are
verbatim; nothing was retried under a disabled gate, and no code was
changed during validation (no validation-blocking issue caused by the
fixes was found; all failures below are environmental).

## Required commands

| Command | Exit | Result |
|---|---|---|
| `cargo fmt --all -- --check` | **0** | PASS, no output |
| `cargo check --workspace --all-targets` | 101 | FAIL (env): `cc-rs: failed to find tool "c++"` |
| `cargo clippy --workspace --all-targets -- -D warnings` | 101 | FAIL (env): same `c++` error, before app code |
| `cargo test --workspace` | 101 | FAIL (env): same; **0 tests executed** |
| `cargo build --workspace --release` | 101 | FAIL (env): same |
| `cargo check --workspace --all-targets --all-features` | 101 | FAIL (env): same |
| `cargo test --release` | 101 | FAIL (env): same |
| `cargo doc --workspace --no-deps` | 101 | FAIL (env): same (app deps) |
| `cargo audit` | 101 | NOT AVAILABLE: `error: no such command: audit` (cargo-audit not installed) |

The workspace declares no `[features]` (grep of all manifests: no
matches), so `--all-features`/`--no-default-features` are no-ops here.

## Scoped verification (crates that can type-check without a C toolchain)

| Command | Exit | Result |
|---|---|---|
| `cargo check -p notepad-core -p notepad-storage --all-targets` | **0** | PASS |
| `cargo clippy -p notepad-core -p notepad-storage --all-targets -- -D warnings` | **0** | PASS (baseline: 101, 3 lints — FIX 1 cleared them) |
| `cargo check … --all-features` / `--no-default-features` (scoped) | **0 / 0** | PASS |
| `cargo doc -p notepad-core -p notepad-storage --no-deps` | **0** | PASS, docs generated |
| `cargo test -p notepad-core -p notepad-storage` | 101 | FAIL (env): `error: linker 'cc' not found`; 0 tests executed |

Test inventory: **69** `#[test]` (baseline 35 → FIX 1: 46 → FIX 2: 55 →
FIX 3: 69), all check+clippy verified, none executed. No test has
"passed today" in this audit; see FINDINGS FIND-029/FIND-031.

## GUI validation

`cargo run -p notepad-app` → exit 101 before producing a binary
(`wayland-backend: failed to find tool "cc"`). `Xvfb`/`xvfb-run` are not
installed. The `target/{debug,release}/xp-notepad` binaries are stale
(2026-12-27), so they were intentionally not used as proof of current
code. Display env is present (`DISPLAY=:0`), but without a build the
following were **not** attempted and are all still unverified: 10×
launch/close, resize matrix, open/edit/save/find/replace/print
workflows, screenshots, IME, clipboard. **GUI is NOT claimed passed.**

## Environment fix to unblock (Fedora)

`gcc gcc-c++ fontconfig-devel freetype-devel wayland-devel
vulkan-loader-devel libxkbcommon-devel libxkbcommon-x11-devel
libxcb-devel libdrm-devel mesa-libgbm-devel expat-devel` (per
`docs/migration/technology-baseline.md` / CI), then re-run the required
commands above and the GPUI-AUDIT manual script. Until then every Fixed
status in FINDINGS.md means "fixed in code, execution unverified".

## Addendum: parent validation in a CI-mirror container (2026-12-28)

The host still has no C toolchain, so the parent ran the full suite in
a rootless Podman container (`ubuntu:24.04`, aarch64) mirroring
`ci-rust.yml` (same apt `-dev` packages, Rust 1.101.0, source mounted
read-only, `--locked`). Results on the final tree:

| Command | Exit |
|---|---|
| `cargo fmt --all -- --check` | 0 |
| `cargo check --workspace --all-targets` | 0 |
| `cargo clippy --workspace --all-targets -- -D warnings` | 0 |
| `cargo test --workspace` | 0 — **71 passed, 0 failed** (10 app + 28 core + 9 characterization + 8 storage + 16 documents) |
| `cargo test --workspace --release` | 0 — 71 passed |
| `cargo build --workspace --release` | 0 — `xp-notepad` 38,880,840 B (container; stale host pre-fix binary was 40,127,952 B, different build env) |
| `cargo doc --workspace --no-deps` | 0 |

GUI evidence (Xvfb + Mesa lavapipe software rendering, X11 backend):
`/P` printed a 919 B PDF headlessly (exit 0); the window launched 3×
and stayed alive; a root screenshot shows the Luna frame, menus and
document text rendering correctly; scripted interaction (xdotool)
opened the File menu and moved the highlight New → Save with two
Down presses without editing the document (FIND-002), typed text,
saved with Ctrl+S (file on disk updated, CRLF preserved), and exited
cleanly via Alt+F4 (exit 0, empty stderr). Wayland, native GPU,
IME/CJK, drag-and-drop and Windows/macOS runtime remain unverified
(FIND-031). `cargo audit` was not run locally; the new CI audit job
covers it on push.
