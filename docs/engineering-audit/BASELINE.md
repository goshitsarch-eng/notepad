# Baseline — XP Notepad 0.2.0 (Rust/GPUI port)

Recorded 2026-12-28 on the audit host. **Status: baseline is red on this host**
(format clean, scoped check clean, but the CI clippy gate fails and nothing
can link or fully check here). Treat every older PASS claim in
[docs/migration/](../migration/) as recorded intent, not a current result,
until the commands below are re-run in a fixed environment.

## Repository state

- Branch `main` at `cb99b52` ("Add Luna client-side window frame; verify a11y
  tree and resize matrix"), synced with `origin/main`.
- `git status --porcelain=v1 -b` → `## main...origin/main` only; clean tree
  before and during the audit. No pre-existing uncommitted changes existed to
  preserve; nothing was discarded, committed, or pushed.
- 383 tracked files. The tree is dual: the legacy Godot 4.7.2 + C++
  GDExtension build (`project.godot`, `native/`, `test/` GDScript) plus the
  Rust/GPUI port in `crates/`. No `AGENTS.md` anywhere.
- Rust: 30 files / 9,861 lines under `crates/` (verified with
  `find crates -name '*.rs' | xargs wc -l`). Workspace resolver 2, members
  `notepad-core`, `notepad-storage`, `notepad-app`, edition 2021, version
  0.2.0, no `[profile.*]`, no `[features]`, no `.cargo/config.toml`. Binary
  `xp-notepad` ← `crates/notepad-app/src/main.rs`.
- Dependencies: `Cargo.lock` has 648 `[[package]]` entries, all from
  crates.io. GPUI is `gpui` + `gpui_platform` **0.3.0** (features `wayland`,
  `x11`, `font-kit`); direct deps `serde`, `serde_json`, `anyhow`,
  `unicode-segmentation`, `time`, `libc` (unix only).

## Environment (audit host)

- Linux `aurora` 7.3.0-96.fc45, Aurora Fedora Remix 45, `aarch64`,
  `DISPLAY=:0`, `WAYLAND_DISPLAY=wayland-0`.
- Cargo is **not** on the default `PATH`; every command below ran with
  `PATH="$HOME/.cargo/bin:$PATH"` prepended.
- `cargo 1.101.0 (6b5fa4792 2026-12-16)`, `rustc 1.101.0 (4fe83d837
  2026-12-22, LLVM 23.1.8, host aarch64-unknown-linux-gnu)`, matching the
  pin in `rust-toolchain.toml` (channel `1.101.0`, components rustfmt+clippy).
- **Missing:** `cc`/`gcc`/`clang`/`c++`/`ld`, CRT objects, and the GPUI
  system `-devel` packages (fontconfig, freetype, wayland, vulkan,
  xkbcommon). Only `/usr/bin/pkg-config` is present. This single gap explains
  every exit-101 below; it is an environment failure, not a code failure.

## Commands run (fresh, this audit; corroborates Scope A)

| # | Command | Exit | Result |
|---|---------|------|--------|
| 1 | `git status --porcelain=v1 -b` | 0 | `## main...origin/main`, clean |
| 2 | `cargo --version` / `rustc --version` | 0 | 1.101.0 / 1.101.0 (see above) |
| 3 | `cargo fmt --all -- --check` | **0** | PASS, no output |
| 4 | `cargo check -p notepad-core -p notepad-storage --all-targets` | **0** | PASS; 3 manifest warnings¹ |
| 5 | `cargo check --workspace --all-targets` | 101 | FAIL (env): `yeslogic-fontconfig-sys` can't find fontconfig; `cc-rs: failed to find tool "c++"` |
| 6 | `cargo clippy -p notepad-core -p notepad-storage --all-targets` | 0 | PASS with 4 lint warnings² |
| 7 | same + `-- -D warnings` (the CI gate) | 101 | FAIL (code): 3 errors in `notepad-core`³ |
| 8 | `cargo test -p notepad-core -p notepad-storage` | 101 | FAIL (env): `error: linker 'cc' not found`; **0 tests executed** |
| 9 | `cargo build --release` | — | Not run: conditioned on check passing, which failed |

¹ `workspace.package.rust-version` unused (`Cargo.toml:9`); unused deps
`anyhow` and `time` in `crates/notepad-storage/Cargo.toml:12-13`.
² `codec.rs:200 if_same_then_else`, `search.rs:115 while_let_loop`,
`settings.rs:306 field_reassign_with_default` (core lib), plus
`tests/documents.rs:118 field_reassign_with_default` (storage test).
³ Same 3 core lints; output: `error: could not compile 'notepad-core' (lib)
due to 3 previous errors`. **The CI gate in `.github/workflows/ci-rust.yml`
would therefore fail on current code with clippy 1.101.0.** App-crate lint
results are unobtainable on this host (blocked by #5).

Static test inventory: `grep -rn '#[test]' crates | wc -l` → **35**
(core 22 incl. 9 characterization, storage 11, app 2). None ran in this
audit. The "35 passed" line in `docs/migration/testing-report.md` predates
this environment and is unverified here.

## Binaries, startup, idle

- `target/` holds **stale** prebuilt binaries (gitignored, predate the
  audit): `target/release/xp-notepad` 40,127,952 bytes (2026-12-27 19:29),
  `target/debug/xp-notepad` 626,061,160 bytes. Do not use them as
  current-code proof. `docs/migration/testing-report.md` records a different
  release size (40,602,944) for an independent build — sizes differ per build.
- GUI startup/idle were **not** measurably verified. The only probe ran the
  stale release binary without a display (`timeout 8`, empty `HOME`): exit
  124, no output, no files — platform init hangs silently with no display
  instead of failing fast (open question, see FINDINGS). Prior recorded
  numbers (≤0.8 s to first frame, ~120 MB idle RSS,
  `performance-report.md`) were not re-verified.

## CI drift

`.github/workflows/ci-rust.yml` (read in full): Linux runs fmt, check,
`clippy -- -D warnings`, test, release build after installing the system
packages; Windows/macOS native runners run `cargo check --all-targets` and
`cargo test -p notepad-core -p notepad-storage` only. Two drifts matter:
CI uses `dtolnay/rust-toolchain@stable` instead of the pinned 1.101.0, so
CI and local results can diverge (they already do for clippy); and there is
no `cargo audit` / `cargo deny` job. Whether `ci-rust.yml` has ever run
remotely was not checked.

## How to re-establish a green baseline

Install the Fedora packages from `docs/migration/technology-baseline.md`
(`gcc fontconfig-devel freetype-devel wayland-devel vulkan-loader-devel
libxkbcommon-devel libxkbcommon-x11-devel libxcb-devel libdrm-devel
mesa-libgbm-devel expat-devel`) or use the CI runner, then run, in order:
`cargo fmt --all -- --check`, `cargo check/clippy/test --workspace`
(clippy with `-- -D warnings`), `cargo build --release`. Record exit codes
and counts here; until then, "tests pass / clippy clean / binary current"
are all unconfirmed.
