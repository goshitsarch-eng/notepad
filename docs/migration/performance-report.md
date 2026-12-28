# Performance report

Measured 2026-12-27 on this machine (Aurora/Fedora 45, aarch64, Wayland,
Mesa software Vulkan/lavapipe — no discrete GPU path). Rust binary:
`target/release/xp-notepad` (release profile, GPUI 0.3). Original numbers are
the README's `tools/bench_large.gd` table (Xvfb, different hardware), so
treat cross-column comparisons as indicative, not exact.

| Metric | Original (Godot/C++, README) | Rust + GPUI (measured) | Method |
|---|---|---|---|
| Startup | unavailable | process mapped ≤0.05 s (median of 5); window fully rendered ≤0.8 s | spawn → RSS ≥100 MB; launch + screenshot at 0.8 s |
| Idle RAM (1 KB file) | — | **119–122 MB RSS** | `/proc/<pid>/status` VmRSS after 4 s settle, 2 runs |
| 1 MB document | 45 ms open / 61 MB | **123–124 MB RSS**; `/P` decode+print 0.04 s | same probe; `time xp-notepad /P` |
| 60 MB document | 347 ms open / 558 MB | **135–177 MB RSS**; `/P` (16,886 pages) 1.8 s | same probe |
| Installed size | ~74 MB engine + ~3 MB library | **40,127,952 bytes (≈38 MiB)** single binary | `ls -l target/release/xp-notepad` |

Reading the table honestly: the Rust build's *base* footprint (~120 MB) is
higher than the Godot build's 61 MB at 1 MB — that is the wgpu/Vulkan +
font-stack cost on this software-rendered system, not document handling.
Where it wins is scaling: a 60 MB document adds only ~15–55 MB (text +
line index, visible-lines shaping) versus the original's ~500 MB growth.
Idle CPU is event-driven (GPUI redraws on change; the only timer is the
530 ms caret blink); no polling loops exist to measure.

Warm/cold startup split, GPU-machine numbers, and battery/thermal behaviour
remain unmeasured and are not claimed.
