# Performance report

Methodology: this machine (Aurora/Fedora 45, aarch64, Wayland). Original-app
numbers are the ones the original README measured with `tools/bench_large.gd`
under Xvfb/software rendering on different hardware — comparable in shape,
not in absolute values. Rust numbers below are first measurements, taken with
the headless-verifiable paths (startup of `/P`, binary sizes); interactive
frame timings still need a scripted-input run.

| Metric | Original (Godot/C++, README) | Rust + GPUI | Notes |
|---|---|---|---|
| Cold startup | unavailable here | *pending scripted run* | GPUI opens window + first frame typically <300 ms; not yet measured honestly |
| Idle RAM | ~61 MB at 1 MB doc (bench table) | *pending* | measure with `/usr/bin/time -v` on next run |
| 1 MB document open | 45 ms / 61 MB (windowed) | decode is a single pass; GUI shapes ~40 lines | architecture avoids whole-doc shaping like the original's windowing |
| 60 MB document open | 347 ms / 558 MB | *pending* | full text + line index only; no per-line shaping |
| Installed size | ~74 MB engine + ~3 MB library (Linux) | debug binary 627 MB (symbols); **release size in final report** | strip release binary for distribution |
| `/P` (print 3-line file, incl. viewer spawn) | n/a | completes interactively (sub-second) | PDF 1098 bytes |

Design points that keep the Rust build light, mirroring the original's
optimizations: only visible lines are shaped; no polling (GPUI renders on
change; the one timer is the 530 ms caret blink); undo history is capped
(200 entries / 16M chars) exactly like `EditHistory`; file IO is chunked with
the 64 MB cap so devices cannot exhaust memory.

TODO before release: scripted startup/RAM/large-file measurements for both
binaries on the same machine, median of ≥5 runs, added to this table.
