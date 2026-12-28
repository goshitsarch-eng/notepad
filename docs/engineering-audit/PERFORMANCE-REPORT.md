# Performance report — validation run (2026-12-28)

## Headline: no runtime numbers could be measured

This host cannot build the app (`cc`/`c++`/`ld` absent; every workspace
build exits 101 in build scripts), so startup time, idle CPU/RSS, frame
times, and throughput were **not measured**. No numbers are invented
below. Recorded historical numbers in `docs/migration/` (≤0.8 s first
frame, ~120 MB idle RSS) remain **unverified** — see BASELINE.md.

## Binary size vs BASELINE (stale artifacts only)

| Artifact | Bytes | Note |
|---|---|---|
| `target/release/xp-notepad` | 40,127,952 | built 2026-12-27 19:29, **pre-fixes** (= BASELINE) |
| `target/debug/xp-notepad` | 626,061,160 | built 2026-12-27 19:34, pre-fixes |
| Post-fix release binary | — | cannot build on this host; delta unknown |

No startup/idle re-measurement was possible; the stale binaries were
not launched as current-code proof.

## Algorithmic deltas shipped (complexity only, no wall-clock claims)

| Finding | Before | After |
|---|---|---|
| FIND-017 search (`crates/notepad-core/src/search.rs`) | `Vec<char>` clone of document + O(n·m) scan per query | Streaming KMP `HitIter` over `&str`: O(n+m), O(m) extra memory, no document clone |
| FIND-018 editor indexing (`crates/notepad-app/src/editor.rs`) | Line starts rebuilt wholesale; whole-doc offset conversions | In-place line-start splice; anchor-triple offset conversion; Identity source map for tab-free lines (the O(1) char-total added here proved unread and was removed in the parent pass, which also drops two whole-document recounts on open/replace-all) |
| FIND-020 repaint scope (`render.rs`/`app.rs`/`editor.rs`) | 530 ms caret blink rebuilt entire window incl. menus | `EditorState` is its own view; blink repaints editor subtree only (by construction) |

## What to run on a working host (planned, not yet run)

1. Hyperfine cold/warm start on 1 KB / 1 MB / 16 MB / 60 MB files plus
   a 10 MB single-line file; record first-frame time.
2. 60 s idle CPU/RSS sample (before/after FIND-020 split).
3. Criterion benches for `search`/`codec` (none exist yet).
4. Flamegraph: typing at EOF, whole-line shaping hot spots (FIND-018
   remainder: a visible huge line is still shaped whole each frame).

Percent/latency improvements cannot be stated until (1)–(4) run.

Addendum (2026-12-28): a post-fix release binary now exists —
38,880,840 B built in the CI-mirror container (Ubuntu 24.04 aarch64,
Rust 1.101.0) vs the 40,127,952 B stale host-built pre-fix binary.
Different build environments, so treat this as a size datapoint, not
a precise delta. Startup/idle/frame measurements (1)–(4) are still
unrun; no timing claim is made.
