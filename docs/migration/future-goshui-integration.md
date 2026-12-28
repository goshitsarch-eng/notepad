# Future GoshUI integration (Phase 2 — not in this migration)

No GoshUI dependency exists in this codebase, by design. The Phase-1 app is
prepared so that Phase 2 replaces presentation, not logic:

- **All visual values live in `crates/notepad-app/src/theme.rs`**: Luna colour
  roles (face, paper, text, highlight, borders, scroll parts, check mark,
  focus/default rings, scrim) in light + dark, and XP metrics (menu/status
  heights, scrollbar size, field/button sizes, dialog padding, radius, UI
  font/size). Nothing outside `theme.rs` and `widgets.rs` hardcodes a colour
  or control size (editor text colour/selection also read from `Theme`).
- **Reusable controls live in `widgets.rs`** (button, check box, radio,
  combo face, list row, dialog frame, separators, message icons) and
  `text_input.rs` (single-line field), `editor.rs` (text surface). GoshUI
  components can replace these one-for-one; call sites pass data + handlers.
- **State is presentation-free**: `notepad-core` (domain) and
  `notepad-storage` (files/settings/print) have no GPUI dependency at all;
  `NotepadApp` in `app.rs` holds document/settings/dialog state and commands,
  while `render.rs`/`dialogs_render.rs` only map that state to elements.
- **Menus are data** (`menus.rs` → `MenuDef`/`MenuItemDef` with labels,
  shortcuts, enabled/checked), so a GoshUI menu component consumes the same
  definitions.

Expected Phase-2 work: swap `theme.rs` tokens for GoshUI tokens, reimplement
`widgets.rs` controls on GoshUI primitives, restyle dialog frames/menus, and
re-verify contrast/focus. No changes should be needed in `notepad-core`,
`notepad-storage`, the editor's document model, or the command flows.
