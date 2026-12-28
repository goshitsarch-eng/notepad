# Final report — XP Notepad (Rust/GPUI) engineering audit

## Executive summary

The audit found 31 findings (4 P1, 18 P2, 10 P3 — one ID spans two
entries in the source tally; see FINDINGS.md) in a 3-crate Rust/GPUI
notepad. The four P1s were real user-facing defects: a Replace-All
caret panic, dead menu keys with Enter editing the document behind an
open menu, clipboard actions acting behind modal dialogs, and a
truncate-in-place save fallback that could destroy a document when
temp-file creation failed. All four are fixed, along with most P2
durability, focus, and search-performance items; tests grew 35 → 71.
The parent pass then fixed the adversarial review's must-fixes
(MF-1 save ordering, MF-2 stale completion, MF-3 non-Linux umask)
and — in a CI-mirror container, since the host has no C toolchain —
compiled the app crate for the first time, fixed the two GPUI 0.3
API errors and warning debt that surfaced, and ran everything:
71/71 tests pass (debug and release), clippy `-D warnings` is clean
workspace-wide, and scripted GUI checks (menu keys, type + Ctrl+S
save, clean exit) pass under Xvfb. **Conditionally ready: ship
behind a green GitHub CI + audit run on `main`; native
Wayland/Windows/macOS runtime and FIND-007/009/031 remain open.**

## Findings by severity

| Severity | Total | Fixed in code | Partial / mitigated | Open |
|---|---|---|---|---|
| P1 | 4 (FIND-001..004) | 4 | 0 | 0 |
| P2 | 18 | 9 | 5 (012, 016, 018, 022, 024) | 4 (007, 009 + remainders) |
| P3 | 10 | 5 | 3 (028, 029, 021 mitigated) | 2 (030, 031) |

Runtime confirmation status is per-item in TEST-RESULTS.md: the
suite and the menu/save/exit GUI paths have executed (container,
Xvfb); IME, Wayland-native, and Windows/macOS paths have not. New
from final review MF-1..MF-4: MF-1/MF-2/MF-3 fixed by the parent
pass (above); MF-4 awaits the pushed CI run.

## Performance before/after (conditions stated)

No wall-clock numbers were measurable: this host cannot build the app
(no `cc`/`c++`/`ld`/fontconfig; every workspace build exits 101 in
build scripts), and stale pre-fix binaries were deliberately not
presented as current results. Complexity deltas only:

| Area | Before | After | Conditions |
|---|---|---|---|
| Search (`notepad-core/src/search.rs`) | O(n·m) scan + full `Vec<char>` clone per query | Streaming KMP O(n+m), O(m) extra memory, no clone | Code inspection; `repetitive_input_stays_linear` test written, un-run |
| Editor indexing (`editor.rs`) | Whole-index rebuild + whole-doc offset scans per keystroke | In-place line-start splice; anchor-based offset conversion | Code inspection; splice/identity tests pass |
| Repaint (`render.rs`/`app.rs`) | 530 ms caret blink rebuilt whole window incl. menus | Editor is a child view; blink repaints editor subtree only | By construction; needs frame timing on a runnable build |
| Startup / idle / binary size | Historical claims ≤0.8 s, ~120 MB (unverified); release binary 40,127,952 B pre-fix (host-built) | Binary 38,880,840 B (container-built; different env, indicative only); startup/idle still unmeasured | Hyperfine + idle-sampling plan in PERFORMANCE-REPORT.md |

## Testing summary

- `cargo fmt --all -- --check`: exit 0 (baseline: 0).
- Scoped `check`/`clippy -- -D warnings` (core+storage): exit 0
  (baseline clippy: exit 101, 3 lints — gate now green), also exit 0
  for `x86_64-pc-windows-msvc` and `aarch64-apple-darwin` targets and
  both feature combos.
- Parent container run (CI-mirror, `--locked`): fmt, check, clippy
  `-D warnings`, test, release build, doc — all exit 0; **71/71
  tests pass** in debug and release. (On the bare host these still
  exit 101 for lack of `cc`; that is an environment limit, not a
  code result.) `cargo audit` not run locally.
- GUI (Xvfb + lavapipe, X11): 3× launch-alive, screenshot inspected
  (Luna frame/menus/text correct), File-menu highlight moves with
  arrow keys without editing the document, type + Ctrl+S persists
  to disk, Alt+F4 exits 0 with empty stderr, `/P` emits a PDF.
- CI (`.github/workflows/ci-rust.yml`) now pins Rust 1.101.0 and adds a
  `rustsec/audit-check` job; first run happens on this push.

## Repository status

- Baseline commit: `cb99b52` ("Add Luna client-side window frame…").
- Audit commits on `main`: `e3225ac` fix(core), `7d49ea3`
  fix(storage), `33a1c74` fix(app), `8576f24` build (deps/CI),
  followed by this docs commit. 29 tracked files changed overall
  (+2504/−696 at parent-review time) plus the 12 audit docs.
- Push target: `origin/main` (fast-forward, no force). CI status is
  reported with the push; the audit job's first result needs triage
  if it flags advisories in the 648-crate tree.

## Limitations

Still unverified: native (non-container) runtime on Wayland and
real GPUs, Windows/macOS behavior beyond cross-target clippy,
IME/CJK end-to-end and its undo semantics (FIND-009), external-change
overwrite prompting (FIND-007), drag-and-drop, power-loss fault
injection for the fsync path, dependency advisories until the first
CI audit job reports, MSRV 1.85 (only 1.101.0 exercised), startup/
idle/frame timings, and the FIND-016/018/022/024/028/029/030/031
remainders. Suspected items stay Suspected in FINDINGS.md.

## Production-readiness assessment

**Conditionally ready for a guarded release.** Rust quality: panic
surface near-zero, errors typed, no new `unsafe` or `#[allow]`.
GPUI quality: lifecycle/render/focus issues fixed against the real
0.3.0 APIs and exercised live for menu/save/exit. Reliability: save
durability (atomic + fsync + ordered) is the strongest area now;
FIND-007/009 are the top remaining functional risks. Performance:
complexity improved (linear search, spliced index, child-view
repaint) with timings still to measure. Maintainability: changes
stayed small and in-layer; dead code pruned. Cross-platform:
compile-verified for Windows/macOS targets (core+storage), runtime
verified only on Linux/X11-software. Testing: 71 passing tests but
no `#[gpui::test]` harness yet. Release once CI + audit are green
on `main` and a native Wayland session passes the GPUI-AUDIT
manual script; do not market Windows/macOS until they run natively.
