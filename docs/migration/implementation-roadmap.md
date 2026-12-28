# Implementation roadmap (as executed)

1. ✅ Audit + baseline (`pre-rust-baseline-0.2.0` tag, `rust-gpui-migration` branch)
2. ✅ Technology selection (Rust 1.101.0, GPUI 0.3.0 from crates.io)
3. ✅ `notepad-core`: codec, search, settings, metrics, print text, time/date, undo
4. ✅ `notepad-storage`: documents (atomic save), settings repo, file listing, PDF + printing
5. ✅ GPUI app: editor element, menus, all dialogs, Find panel, lifecycle flows, CLI `/A /W /P`
6. ✅ Characterization tests ported from the GDScript suites (35 tests passing)
7. ✅ Runtime smoke on Wayland (launch, open file, menus/dialogs, settings write, `/P` PDF)
8. ✅ Independent review + build/CLI verification by sub-agents (blocker + majors fixed)
9. 🔄 Release build done (39 MiB); scripted performance comparison pending
10. ⏳ CI (Linux build/test + Windows/macOS check) — added, first run pending push
11. ⏳ Rust packaging: Linux tarball script; Windows Inno/macOS bundle reuse original assets
12. ⏳ Remaining parity gaps: `uiScale` application, AccessKit names, custom frame decision (see limitations)
