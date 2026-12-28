//! Centralized design tokens: Luna (Windows XP blue) colours with a dark variant,
//! plus the measured XP metrics. Port of `XpColors` / `XpMetrics` / `XpFonts`.
//!
//! This module is the Phase-2 GoshUI integration point: every colour, spacing and
//! control size in the app comes from here, so a future design-system migration
//! replaces tokens and widget styling without touching application logic.

use gpui::{px, rgb, rgba, Hsla, Pixels};

fn pick(dark: bool, light: u32, dark_value: u32) -> Hsla {
    rgb(if dark { dark_value } else { light }).into()
}

/// Colour tokens. Light values come from the Luna theme and the measured reference;
/// dark values are a slate-grey version of the same roles.
#[derive(Debug, Clone, Copy)]
pub struct Theme {
    pub dark: bool,
    /// Content scale from the `uiScale` setting (0.5–4.0); 1.0 follows the
    /// display. GPUI cannot override the display scale factor outside tests,
    /// so the app scales its own metrics — the counterpart of Godot's
    /// `content_scale_factor`.
    pub scale: f32,
}

impl Theme {
    pub fn new(dark: bool) -> Self {
        Self { dark, scale: 1.0 }
    }
    pub fn with_scale(dark: bool, ui_scale: f64) -> Self {
        Self {
            dark,
            scale: if ui_scale > 0.0 { ui_scale as f32 } else { 1.0 },
        }
    }
    /// A metric value in scaled pixels.
    pub fn s(&self, value: f32) -> Pixels {
        px(value * self.scale)
    }
    /// Dialog/window background ("face").
    pub fn face(&self) -> Hsla {
        pick(self.dark, 0xECE9D8, 0x2D2D30)
    }
    /// Editor/paper background.
    pub fn paper(&self) -> Hsla {
        pick(self.dark, 0xFFFFFF, 0x1E1E1E)
    }
    pub fn text(&self) -> Hsla {
        pick(self.dark, 0x000000, 0xE6E6E6)
    }
    pub fn gray_text(&self) -> Hsla {
        pick(self.dark, 0xACA899, 0x7A7A7A)
    }
    pub fn highlight(&self) -> Hsla {
        pick(self.dark, 0x316AC5, 0x2F5F9E)
    }
    pub fn highlight_text(&self) -> Hsla {
        rgb(0xFFFFFF).into()
    }
    pub fn edit_border(&self) -> Hsla {
        pick(self.dark, 0x7F9DB9, 0x4A4A52)
    }
    pub fn rule_dark(&self) -> Hsla {
        pick(self.dark, 0xACA899, 0x4A4A52)
    }
    pub fn rule_light(&self) -> Hsla {
        pick(self.dark, 0xFFFFFF, 0x3A3A40)
    }
    pub fn menu_border(&self) -> Hsla {
        pick(self.dark, 0x919B9C, 0x5A5A62)
    }
    pub fn menu_shadow(&self) -> Hsla {
        if self.dark {
            rgba(0x00000066).into()
        } else {
            rgba(0x0000004D).into()
        }
    }
    pub fn scroll_track(&self) -> Hsla {
        pick(self.dark, 0xFBFBF9, 0x252527)
    }
    pub fn scroll_button(&self) -> Hsla {
        pick(self.dark, 0xECEBE5, 0x3E3E42)
    }
    pub fn scroll_arrow(&self) -> Hsla {
        pick(self.dark, 0xC9C9C2, 0xB5B5B5)
    }
    pub fn button_border(&self) -> Hsla {
        pick(self.dark, 0x003C74, 0x5C5C63)
    }
    pub fn button_default_ring(&self) -> Hsla {
        rgb(0x3C8FFD).into()
    }
    pub fn focus_ring(&self) -> Hsla {
        rgb(0x98B8EA).into()
    }
    pub fn check_mark(&self) -> Hsla {
        pick(self.dark, 0x21A121, 0x5FB8FF)
    }
    pub fn menu_hover(&self) -> Hsla {
        self.highlight()
    }
    pub fn scrim(&self) -> Hsla {
        rgba(0x00000033).into()
    }
    // Window frame / caption (Luna), from XpColors.
    pub fn caption_active(&self) -> Hsla {
        pick(self.dark, 0x0050EE, 0x2A5C96)
    }
    pub fn caption_inactive(&self) -> Hsla {
        pick(self.dark, 0x7A96DF, 0x3A4250)
    }
    pub fn caption_hover(&self) -> Hsla {
        pick(self.dark, 0x3F7DF6, 0x3A6FB0)
    }
    pub fn caption_pressed(&self) -> Hsla {
        pick(self.dark, 0x003DD7, 0x1B3354)
    }
    pub fn caption_gradient_top(&self, active: bool) -> Hsla {
        if active {
            pick(self.dark, 0x0997FF, 0x3D6EA8)
        } else {
            pick(self.dark, 0xA6B9E6, 0x4B5563)
        }
    }
    pub fn caption_gradient_bottom(&self, active: bool) -> Hsla {
        if active {
            pick(self.dark, 0x003DD7, 0x16345A)
        } else {
            pick(self.dark, 0x7A96DF, 0x3A4250)
        }
    }
    pub fn close_button(&self) -> Hsla {
        rgb(0xD3552F).into()
    }
    pub fn close_button_hover(&self) -> Hsla {
        rgb(0xE8704C).into()
    }
    pub fn title_text(&self, active: bool) -> Hsla {
        if active {
            rgb(0xFFFFFF).into()
        } else {
            pick(self.dark, 0xD8E4F8, 0xB9C2CF)
        }
    }
    pub fn frame_color(&self, active: bool) -> Hsla {
        if active {
            self.caption_active()
        } else {
            self.caption_inactive()
        }
    }
}

/// Sizes measured from Luna Notepad at 96 DPI, in unscaled logical pixels.
/// Apply with `Theme::s` so the `uiScale` override scales the whole UI.
pub struct Metrics;

impl Metrics {
    pub const FRAME: f32 = 4.0;
    pub const CAPTION_HEIGHT: f32 = 30.0;
    pub const CAPTION_BUTTON: f32 = 21.0;
    pub const MENU_BAR_HEIGHT: f32 = 19.0;
    pub const STATUS_BAR_HEIGHT: f32 = 19.0;
    pub const SCROLLBAR: f32 = 17.0;
    pub const DIALOG_TITLE_HEIGHT: f32 = 25.0;
    pub const MENU_ROW_HEIGHT: f32 = 21.0;
    pub const FIELD_HEIGHT: f32 = 21.0;
    pub const BUTTON_WIDTH: f32 = 75.0;
    pub const BUTTON_HEIGHT: f32 = 23.0;
    pub const DIALOG_PADDING: f32 = 11.0;
    pub const CONTROL_GAP: f32 = 6.0;
    /// Corner radius: XP controls are essentially square.
    pub const RADIUS: f32 = 2.0;
    /// UI font: Tahoma where available (platform fallback otherwise).
    pub const UI_FONT: &'static str = "Tahoma";
    pub const UI_FONT_SIZE: f32 = 11.0;
    pub const MENU_FONT_SIZE: f32 = 11.0;
}
