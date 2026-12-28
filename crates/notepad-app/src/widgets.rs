//! Small reusable XP-style controls, styled only from `theme` tokens.
//! These are the presentation components a future GoshUI migration replaces.

use gpui::{div, prelude::*, px, Hsla, Role, StatefulInteractiveElement, Toggled};

use crate::theme::{Metrics, Theme};

pub fn label(text: impl Into<gpui::SharedString>, theme: Theme) -> gpui::Div {
    div()
        .text_size(theme.s(Metrics::UI_FONT_SIZE))
        .font_family(Metrics::UI_FONT)
        .text_color(theme.text())
        .child(text.into())
}

pub fn gray_label(text: impl Into<gpui::SharedString>, theme: Theme) -> gpui::Div {
    div()
        .text_size(theme.s(Metrics::UI_FONT_SIZE))
        .font_family(Metrics::UI_FONT)
        .text_color(theme.gray_text())
        .child(text.into())
}

/// An XP push button. `default` draws the default-button ring.
pub fn button(
    id: impl Into<gpui::ElementId>,
    text: &str,
    theme: Theme,
    default: bool,
    enabled: bool,
) -> gpui::Stateful<gpui::Div> {
    div()
        .id(id)
        .role(Role::Button)
        .aria_label(text.to_string())
        .w(theme.s(Metrics::BUTTON_WIDTH))
        .h(theme.s(Metrics::BUTTON_HEIGHT))
        .flex()
        .items_center()
        .justify_center()
        .bg(theme.face())
        .border_1()
        .border_color(if default {
            theme.button_default_ring()
        } else {
            theme.button_border()
        })
        .rounded(theme.s(Metrics::RADIUS))
        .text_size(theme.s(Metrics::UI_FONT_SIZE))
        .font_family(Metrics::UI_FONT)
        .text_color(if enabled {
            theme.text()
        } else {
            theme.gray_text()
        })
        .when(enabled, |d| d.cursor_pointer())
        .child(text.to_string())
}

pub fn check_box(
    id: impl Into<gpui::ElementId>,
    text: &str,
    checked: bool,
    theme: Theme,
) -> gpui::Stateful<gpui::Div> {
    div()
        .id(id)
        .role(Role::CheckBox)
        .aria_label(text.to_string())
        .aria_toggled(if checked {
            Toggled::True
        } else {
            Toggled::False
        })
        .flex()
        .flex_row()
        .items_center()
        .gap(px(4.0))
        .cursor_pointer()
        .child(
            div()
                .size(px(13.0))
                .bg(theme.paper())
                .border_1()
                .border_color(theme.rule_dark())
                .flex()
                .items_center()
                .justify_center()
                .text_size(px(10.0))
                .text_color(theme.check_mark())
                .child(if checked { "✓" } else { "" }),
        )
        .child(label(text.to_string(), theme))
}

pub fn radio_button(
    id: impl Into<gpui::ElementId>,
    text: &str,
    selected: bool,
    theme: Theme,
) -> gpui::Stateful<gpui::Div> {
    div()
        .id(id)
        .role(Role::RadioButton)
        .aria_label(text.to_string())
        .aria_toggled(if selected {
            Toggled::True
        } else {
            Toggled::False
        })
        .flex()
        .flex_row()
        .items_center()
        .gap(px(4.0))
        .cursor_pointer()
        .child(
            div()
                .size(px(13.0))
                .rounded_full()
                .bg(theme.paper())
                .border_1()
                .border_color(theme.rule_dark())
                .flex()
                .items_center()
                .justify_center()
                .child(div().size(px(5.0)).rounded_full().bg(if selected {
                    theme.text()
                } else {
                    gpui::transparent_black()
                })),
        )
        .child(label(text.to_string(), theme))
}

/// A combo box face: current value + drop arrow. Opens a popup handled by the caller.
pub fn combo_face(
    id: impl Into<gpui::ElementId>,
    value: &str,
    theme: Theme,
    width: gpui::Pixels,
) -> gpui::Stateful<gpui::Div> {
    div()
        .id(id)
        .role(Role::ComboBox)
        .aria_label(value.to_string())
        .w(width)
        .h(theme.s(Metrics::FIELD_HEIGHT))
        .flex()
        .flex_row()
        .items_center()
        .bg(theme.paper())
        .border_1()
        .border_color(theme.edit_border())
        .cursor_pointer()
        .child(
            div()
                .flex_1()
                .px(px(3.0))
                .child(label(value.to_string(), theme)),
        )
        .child(
            div()
                .w(px(17.0))
                .h_full()
                .bg(theme.scroll_button())
                .border_l_1()
                .border_color(theme.rule_dark())
                .flex()
                .items_center()
                .justify_center()
                .text_size(px(9.0))
                .text_color(theme.text())
                .child("▼"),
        )
}

pub fn list_row(text: String, selected: bool, theme: Theme) -> gpui::Div {
    div()
        .h(px(15.0))
        .px(px(2.0))
        .flex()
        .items_center()
        .text_size(theme.s(Metrics::UI_FONT_SIZE))
        .font_family(Metrics::UI_FONT)
        .bg(if selected {
            theme.highlight()
        } else {
            theme.paper()
        })
        .text_color(if selected {
            theme.highlight_text()
        } else {
            theme.text()
        })
        .child(text)
}

/// The frame of an in-window dialog: title bar + body on the face colour.
pub fn dialog_frame(title: &str, width: f32, theme: Theme) -> gpui::Stateful<gpui::Div> {
    // Role/aria live on StatefulInteractiveElement in GPUI 0.3, so the
    // frame needs an id; titles are unique among the modal dialogs.
    div()
        .id(gpui::SharedString::from(format!("dialog:{title}")))
        .role(Role::Dialog)
        .aria_label(title.to_string())
        .w(theme.s(width))
        // A fixed-width dialog must still fit the minimum window (and large
        // uiScale values): never wider than the window, and let the modal
        // layer scroll it vertically when it is taller than the window.
        .max_w(gpui::relative(0.96))
        .max_h(gpui::relative(0.96))
        .bg(theme.face())
        .border_1()
        .border_color(theme.menu_border())
        .shadow_lg()
        .flex()
        .flex_col()
        .child(
            div()
                .h(theme.s(Metrics::DIALOG_TITLE_HEIGHT))
                .bg(theme.highlight())
                .flex()
                .items_center()
                .px(px(6.0))
                .child(
                    div()
                        .text_size(theme.s(Metrics::UI_FONT_SIZE))
                        .font_family(Metrics::UI_FONT)
                        .text_color(theme.highlight_text())
                        .font_weight(gpui::FontWeight::BOLD)
                        .child(title.to_string()),
                ),
        )
}

pub fn separator(theme: Theme) -> gpui::Div {
    div().h(px(1.0)).my(px(3.0)).bg(theme.rule_dark())
}

pub fn icon_glyph(kind: &str, theme: Theme) -> gpui::Div {
    let (glyph, color): (&str, Hsla) = match kind {
        "error" => ("✕", gpui::rgb(0xC42B1C).into()),
        "warning" => ("!", gpui::rgb(0xB8860B).into()),
        _ => ("i", theme.highlight()),
    };
    div()
        .size(px(32.0))
        .rounded_full()
        .border_2()
        .border_color(color)
        .text_color(color)
        .flex()
        .items_center()
        .justify_center()
        .text_size(px(18.0))
        .font_weight(gpui::FontWeight::BOLD)
        .child(glyph.to_string())
}
