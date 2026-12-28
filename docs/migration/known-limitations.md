# Known limitations of the Rust/GPUI build

Deliberate deviations and unfinished areas. Nothing here is hidden behind a
"complete" claim — see also the parity matrix.

1. **Window frame.** The original draws its own Luna caption (icon, gradient,
   minimize/maximize/close buttons), borderless frame with edge resizing and
   an Alt+Space window menu. The Rust build uses **native platform
   decorations**. In-window Luna styling (menus, dialogs, status bar, colours)
   is preserved. Restoring the custom frame on GPUI (client-side decorations)
   is possible future work; it needs a product decision because platform
   decorations are the accessible, expected behaviour on modern desktops.
   The Help dialog still lists `Alt+Space` (handled by the window manager).
2. **Accessibility semantics.** Controls now carry AccessKit roles, names
   and toggle states (buttons, check/radio, combos, menu items, text fields
   with their dialog labels, the editor as a multiline text input). Still
   missing versus the original: hiding the window behind modal dialogs in
   the a11y tree, list/scrollbar semantics, and any live screen-reader run
   (the original has the same untested caveat). Do not claim compliance.
3. **`uiScale` override.** Applied as a content scale through the theme
   metrics (GPUI cannot override the display scale factor outside tests),
   verified visually at 2.0×. Restored positions are clamped into the
   primary display's usable area, and maximized bounds are no longer
   persisted. Small fixed pixel details inside dialogs (gaps, icon sizes)
   do not scale, unlike Godot's uniform stretch.
4. **Selected text colour.** Selection is drawn as a highlight quad under
   normally-coloured glyphs instead of shaping the selected run in
   highlight-text colour. Readable, but not pixel-faithful.
5. **Scroll bars.** Functional (buttons, wheel, thumb drag) but simplified:
   the horizontal thumb width/position is approximate, and very long lines
   are shaped whole (like the original's documented huge-line caveat).
6. **Combo boxes** render their dropdown as an in-dialog list under the
   fields rather than a floating popup anchored to the control.
7. **Platforms.** Only Linux/arm64 has been run. Windows/macOS cells in
   `platform-compatibility.md` stay unclaimed until native runs exist.
   The original's Godot export presets/Flatpak/Inno files remain for the
   legacy build; Rust packaging currently covers a Linux tarball script.
8. **Fonts.** Tahoma/Lucida Console are used where installed with platform
   fallbacks (font-kit), as in the original. Point sizes map at 96 DPI like
   XP; GPUI line height is 1.3× the pixel size (the original used a 13 px
   pitch for 10 pt — visually equivalent, not measured identical).
9. **IME/dead keys** go through GPUI's `EntityInputHandler`; marked-text
   composition edits are applied without per-keystroke undo entries. CJK
   input has not been runtime-tested here.
