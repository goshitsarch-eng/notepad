//! Window rendering: menu bar, editor with scroll bars, status bar, the modeless
//! Find panel, menus/context menu popups and modal dialogs (drawn inside the
//! window, as in the original).

use gpui::{
    div, prelude::*, px, Context, Entity, MouseButton, Pixels, Role, StatefulInteractiveElement,
    Toggled, Window,
};

use crate::actions::*;
use crate::app::NotepadApp;
use crate::menus::{build_context_menu, build_menus, plain_label, MenuDef, MenuItemDef};
use crate::text_input::{TextBox, TextBoxElement};
use crate::theme::{Metrics, Theme};
use crate::widgets;

pub(crate) fn field_pub(
    input: Entity<TextBox>,
    label: &str,
    theme: Theme,
    cx: &gpui::App,
) -> gpui::Div {
    let focus = input.read(cx).focus_handle.clone();
    // XP text field: sunken box with the single-line input inside.
    div()
        .flex_1()
        .bg(theme.paper())
        .border_1()
        .border_color(theme.edit_border())
        .px(px(2.0))
        .h(theme.s(Metrics::FIELD_HEIGHT))
        .flex()
        .items_center()
        .overflow_hidden()
        .child(
            div()
                .id(gpui::ElementId::Name(
                    format!("field-{:?}", input.entity_id()).into(),
                ))
                .role(gpui::Role::TextInput)
                .aria_label(label.to_string())
                .track_focus(&focus)
                .flex_1()
                .on_mouse_down(MouseButton::Left, {
                    let e = input.clone();
                    move |ev, w, cx| {
                        e.update(cx, |s, cx| s.on_mouse_down(ev, w, cx));
                    }
                })
                .on_mouse_up(MouseButton::Left, {
                    let e = input.clone();
                    move |ev, w, cx| {
                        e.update(cx, |s, cx| s.on_mouse_up(ev, w, cx));
                    }
                })
                .on_mouse_up_out(MouseButton::Left, {
                    let e = input.clone();
                    move |ev, w, cx| {
                        e.update(cx, |s, cx| s.on_mouse_up(ev, w, cx));
                    }
                })
                .on_mouse_move({
                    let e = input.clone();
                    move |ev, w, cx| {
                        e.update(cx, |s, cx| s.on_mouse_move(ev, w, cx));
                    }
                })
                .child(TextBoxElement { input }),
        )
}

impl NotepadApp {
    fn menu_popup(
        &self,
        menu: &MenuDef,
        left: Pixels,
        theme: Theme,
        cx: &mut Context<Self>,
    ) -> gpui::Div {
        let mut popup = div()
            .absolute()
            .left(left + theme.s(Metrics::FRAME))
            .top(theme.s(Metrics::CAPTION_HEIGHT + Metrics::MENU_BAR_HEIGHT))
            .bg(theme.face())
            .border_1()
            .border_color(theme.menu_border())
            .shadow_lg()
            .py(px(2.0))
            .flex()
            .flex_col();
        let mut visual_index = 0usize;
        for item in &menu.items {
            if item.separator {
                popup = popup.child(widgets::separator(theme));
                continue;
            }
            let highlighted = self.menu_highlight == Some(visual_index);
            visual_index += 1;
            popup = popup.child(self.menu_row(item.clone(), highlighted, false, theme, cx));
        }
        popup
    }

    fn menu_row(
        &self,
        item: MenuItemDef,
        highlighted: bool,
        context: bool,
        theme: Theme,
        cx: &mut Context<Self>,
    ) -> gpui::Stateful<gpui::Div> {
        let command = item.command;
        let enabled = item.enabled;
        let text_color = if !enabled {
            theme.gray_text()
        } else if highlighted {
            theme.highlight_text()
        } else {
            theme.text()
        };
        div()
            .id(gpui::ElementId::Name(
                format!("mi-{}-{}", context as u8, plain_label(&item.label)).into(),
            ))
            .role(if item.checkable {
                Role::MenuItemCheckBox
            } else {
                Role::MenuItem
            })
            .aria_label(plain_label(&item.label))
            .when(item.checkable, |d| {
                d.aria_toggled(if item.checked {
                    Toggled::True
                } else {
                    Toggled::False
                })
            })
            .h(theme.s(Metrics::MENU_ROW_HEIGHT))
            .min_w(px(190.0))
            .flex()
            .flex_row()
            .items_center()
            .px(px(6.0))
            .gap(px(4.0))
            .bg(if highlighted && enabled {
                theme.highlight()
            } else {
                theme.face()
            })
            .on_mouse_down(
                MouseButton::Left,
                cx.listener(move |this, _e, window, cx| {
                    if enabled {
                        if let Some(cmd) = command {
                            this.run_command(cmd, window, cx);
                        }
                    } else {
                        window.play_system_bell();
                    }
                }),
            )
            .child(
                div()
                    .w(px(14.0))
                    .text_size(px(11.0))
                    .text_color(text_color)
                    .child(if item.checkable && item.checked {
                        "✓"
                    } else {
                        ""
                    }),
            )
            .child(
                div()
                    .flex_1()
                    .text_size(theme.s(Metrics::UI_FONT_SIZE))
                    .font_family(Metrics::UI_FONT)
                    .text_color(text_color)
                    .child(plain_label(&item.label)),
            )
            .child(
                div()
                    .text_size(theme.s(Metrics::UI_FONT_SIZE))
                    .font_family(Metrics::UI_FONT)
                    .text_color(text_color)
                    .child(item.shortcut.clone()),
            )
    }

    fn context_popup(
        &self,
        theme: Theme,
        viewport: gpui::Size<Pixels>,
        cx: &mut Context<Self>,
    ) -> gpui::Div {
        let items = build_context_menu(self, cx);
        // Keep the whole menu inside the window when it opens near an edge:
        // rows are at least 190px wide plus padding, and the height is the
        // row/separator heights summed.
        let height = items.iter().fold(px(4.0), |h, item| {
            h + if item.separator {
                px(7.0)
            } else {
                theme.s(Metrics::MENU_ROW_HEIGHT)
            }
        });
        let raw = self.context_menu.unwrap_or(gpui::point(px(8.0), px(40.0)));
        let position = gpui::point(
            raw.x.min((viewport.width - px(210.0)).max(px(0.0))),
            raw.y.min((viewport.height - height).max(px(0.0))),
        );
        let mut popup = div()
            .absolute()
            .left(position.x)
            .top(position.y)
            .bg(theme.face())
            .border_1()
            .border_color(theme.menu_border())
            .shadow_lg()
            .py(px(2.0))
            .flex()
            .flex_col();
        let mut visual_index = 0usize;
        for item in &items {
            if item.separator {
                popup = popup.child(widgets::separator(theme));
                continue;
            }
            let highlighted = self.context_highlight == Some(visual_index);
            visual_index += 1;
            popup = popup.child(self.menu_row(item.clone(), highlighted, true, theme, cx));
        }
        popup
    }

    fn vscrollbar(&self, theme: Theme, cx: &mut Context<Self>) -> gpui::Div {
        let ed = self.editor.read(cx);
        let total = ed.line_count().max(1);
        let visible = ed.visible_lines_estimate().max(1);
        let top = ed.top_line();
        let thumb_frac = (visible as f32 / total as f32).min(1.0);
        let pos_frac = if total > visible {
            top as f32 / (total - visible) as f32
        } else {
            0.0
        };
        div()
            .w(theme.s(Metrics::SCROLLBAR))
            .h_full()
            .bg(theme.scroll_track())
            .border_l_1()
            .border_color(theme.rule_dark())
            .flex()
            .flex_col()
            .child(
                div()
                    .id("vsb-up")
                    .h(theme.s(Metrics::SCROLLBAR))
                    .bg(theme.scroll_button())
                    .flex()
                    .items_center()
                    .justify_center()
                    .text_size(px(9.0))
                    .text_color(theme.text())
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, _w, cx| {
                            this.editor.update(cx, |ed, cx| ed.scroll_lines(-1, cx));
                        }),
                    )
                    .child("▲"),
            )
            .child(
                div()
                    .id("vsb-track")
                    .flex_1()
                    .relative()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(move |this, e: &gpui::MouseDownEvent, _window, cx| {
                            let total_now = this.editor.read(cx).line_count().max(1);
                            let visible_now = this.editor.read(cx).visible_lines_estimate().max(1);
                            // The track is the editor's height less its two
                            // arrow buttons; before the first frame there is
                            // no measurement yet, so fall back to the window.
                            let track_height = this
                                .editor
                                .read(cx)
                                .viewport_size()
                                .map(|(_, h)| h - theme.s(Metrics::SCROLLBAR) * 2.0)
                                .filter(|h| *h > px(0.0))
                                .unwrap_or(px(300.0));
                            this.drag_scrollbar = Some(crate::app::ScrollbarDrag {
                                start_y: e.position.y,
                                start_top: this.editor.read(cx).top_line(),
                                track_height,
                                total: total_now.saturating_sub(visible_now).max(1),
                            });
                            cx.notify();
                        }),
                    )
                    .child(
                        div()
                            .absolute()
                            .left(px(1.0))
                            .right(px(1.0))
                            .top(gpui::relative(pos_frac * (1.0 - thumb_frac)))
                            .h(gpui::relative(thumb_frac.max(0.05)))
                            .min_h(px(16.0))
                            .bg(theme.scroll_button())
                            .border_1()
                            .border_color(theme.rule_dark()),
                    ),
            )
            .child(
                div()
                    .id("vsb-down")
                    .h(theme.s(Metrics::SCROLLBAR))
                    .bg(theme.scroll_button())
                    .flex()
                    .items_center()
                    .justify_center()
                    .text_size(px(9.0))
                    .text_color(theme.text())
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, _w, cx| {
                            this.editor.update(cx, |ed, cx| ed.scroll_lines(1, cx));
                        }),
                    )
                    .child("▼"),
            )
    }

    fn hscrollbar(&self, theme: Theme, cx: &mut Context<Self>) -> gpui::Div {
        let (thumb_frac, pos_frac) = {
            let ed = self.editor.read(cx);
            let view = ed.viewport_size().map(|(w, _)| f32::from(w)).unwrap_or(0.0);
            thumb_fractions(
                view,
                f32::from(ed.max_line_width()),
                f32::from(ed.scroll_left()),
            )
        };
        div()
            .h(theme.s(Metrics::SCROLLBAR))
            .w_full()
            .bg(theme.scroll_track())
            .border_t_1()
            .border_color(theme.rule_dark())
            .flex()
            .flex_row()
            .child(
                div()
                    .id("hsb-left")
                    .w(theme.s(Metrics::SCROLLBAR))
                    .bg(theme.scroll_button())
                    .flex()
                    .items_center()
                    .justify_center()
                    .text_size(px(9.0))
                    .text_color(theme.text())
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, _w, cx| {
                            let cur = this.editor.read(cx).scroll_left();
                            this.editor
                                .update(cx, |ed, cx| ed.set_scroll_left(cur - px(40.0), cx));
                        }),
                    )
                    .child("◀"),
            )
            .child(
                div()
                    .id("hsb-track")
                    .flex_1()
                    .relative()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(move |this, e: &gpui::MouseDownEvent, _w, cx| {
                            let max = this.editor.read(cx).max_line_width();
                            let view = this
                                .editor
                                .read(cx)
                                .viewport_size()
                                .map(|(w, _)| w)
                                .unwrap_or(px(0.0));
                            this.drag_hscrollbar = Some(crate::app::HScrollbarDrag {
                                start_x: e.position.x,
                                start_left: this.editor.read(cx).scroll_left(),
                                track_width: (view - theme.s(Metrics::SCROLLBAR) * 2.0)
                                    .max(px(1.0)),
                                max_left: (max - view).max(px(0.0)),
                            });
                            cx.notify();
                        }),
                    )
                    .child(
                        div()
                            .absolute()
                            .top(px(1.0))
                            .bottom(px(1.0))
                            .left(gpui::relative(pos_frac * (1.0 - thumb_frac)))
                            .w(gpui::relative(thumb_frac.max(0.05)))
                            .min_w(px(16.0))
                            .bg(theme.scroll_button())
                            .border_1()
                            .border_color(theme.rule_dark()),
                    ),
            )
            .child(
                div()
                    .id("hsb-right")
                    .w(theme.s(Metrics::SCROLLBAR))
                    .bg(theme.scroll_button())
                    .flex()
                    .items_center()
                    .justify_center()
                    .text_size(px(9.0))
                    .text_color(theme.text())
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, _w, cx| {
                            let cur = this.editor.read(cx).scroll_left();
                            this.editor
                                .update(cx, |ed, cx| ed.set_scroll_left(cur + px(40.0), cx));
                        }),
                    )
                    .child("▶"),
            )
    }
}

impl NotepadApp {
    /// The Luna window frame: caption bar with icon/title/buttons plus resize
    /// borders, drawn as client-side decorations like the original. Dragging
    /// uses the compositor move/resize requests GPUI exposes.
    fn frame_wrap(
        &self,
        content: gpui::Div,
        active: bool,
        maximized: bool,
        theme: Theme,
        cx: &mut Context<Self>,
    ) -> gpui::Div {
        let frame = if maximized { 0.0 } else { Metrics::FRAME };
        let edge = |id: &'static str, resize: gpui::ResizeEdge, cx: &mut Context<Self>| {
            div().id(id).on_mouse_down(
                MouseButton::Left,
                cx.listener(move |_this, _e, window, _cx| {
                    window.start_window_resize(resize);
                }),
            )
        };
        div()
            .flex()
            .flex_col()
            .size_full()
            .bg(theme.frame_color(active))
            .child(self.caption_bar(active, maximized, theme, cx))
            .child(
                div()
                    .flex()
                    .flex_row()
                    .flex_1()
                    .child(
                        edge("frame-left", gpui::ResizeEdge::Left, cx)
                            .w(theme.s(frame))
                            .h_full()
                            .cursor_ew_resize(),
                    )
                    .child(content)
                    .child(
                        edge("frame-right", gpui::ResizeEdge::Right, cx)
                            .w(theme.s(frame))
                            .h_full()
                            .cursor_ew_resize(),
                    ),
            )
            .child(
                div()
                    .flex()
                    .flex_row()
                    .h(theme.s(frame))
                    .child(
                        edge("frame-bl", gpui::ResizeEdge::BottomLeft, cx)
                            .w(theme.s(12.0))
                            .h_full()
                            .cursor_nesw_resize(),
                    )
                    .child(
                        edge("frame-bottom", gpui::ResizeEdge::Bottom, cx)
                            .flex_1()
                            .h_full()
                            .cursor_ns_resize(),
                    )
                    .child(
                        edge("frame-br", gpui::ResizeEdge::BottomRight, cx)
                            .w(theme.s(12.0))
                            .h_full()
                            .cursor_nwse_resize(),
                    ),
            )
    }

    fn caption_button(
        &self,
        id: &'static str,
        glyph: &'static str,
        label: &'static str,
        close: bool,
        cx: &mut Context<Self>,
        action: fn(&mut Self, &mut Window, &mut Context<Self>),
    ) -> gpui::Stateful<gpui::Div> {
        let theme = self.theme;
        div()
            .id(id)
            .role(Role::Button)
            .aria_label(label.to_string())
            .w(theme.s(Metrics::CAPTION_BUTTON + 7.0))
            .h(theme.s(Metrics::CAPTION_BUTTON))
            .flex()
            .items_center()
            .justify_center()
            .rounded(theme.s(Metrics::RADIUS + 1.0))
            .border_1()
            .border_color(gpui::white())
            .bg(if close {
                theme.close_button()
            } else {
                theme.caption_active()
            })
            .hover(|d| {
                d.bg(if close {
                    theme.close_button_hover()
                } else {
                    theme.caption_hover()
                })
            })
            .text_size(theme.s(12.0))
            .font_weight(gpui::FontWeight::BOLD)
            .text_color(gpui::white())
            .cursor_pointer()
            .on_mouse_down(
                MouseButton::Left,
                cx.listener(move |this, _e, window, cx| action(this, window, cx)),
            )
            .child(glyph.to_string())
    }

    fn caption_bar(
        &self,
        active: bool,
        maximized: bool,
        theme: Theme,
        cx: &mut Context<Self>,
    ) -> gpui::Stateful<gpui::Div> {
        let title = self.window_title();
        let max_glyph = if maximized { "❐" } else { "▢" };
        div()
            .id("caption")
            .h(theme.s(Metrics::CAPTION_HEIGHT))
            .w_full()
            .flex()
            .flex_row()
            .items_center()
            .gap(theme.s(4.0))
            .px(theme.s(6.0))
            .bg(gpui::linear_gradient(
                180.0,
                gpui::linear_color_stop(theme.caption_gradient_top(active), 0.0),
                gpui::linear_color_stop(theme.caption_gradient_bottom(active), 1.0),
            ))
            .on_mouse_down(
                MouseButton::Left,
                cx.listener(|_this, e: &gpui::MouseDownEvent, window, _cx| {
                    if e.click_count >= 2 {
                        window.zoom_window();
                    } else {
                        window.start_window_move();
                    }
                }),
            )
            .child(
                // Miniature notepad icon; clicking opens the window menu.
                div()
                    .id("caption-icon")
                    .role(Role::Button)
                    .aria_label("Window menu".to_string())
                    .w(theme.s(16.0))
                    .h(theme.s(16.0))
                    .bg(gpui::white())
                    .border_1()
                    .border_color(theme.caption_pressed())
                    .flex()
                    .flex_col()
                    .justify_center()
                    .px(theme.s(2.0))
                    .gap(theme.s(2.0))
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|_this, e: &gpui::MouseDownEvent, window, _cx| {
                            window.show_window_menu(e.position);
                        }),
                    )
                    .child(div().h(px(1.5)).bg(theme.caption_active()))
                    .child(div().h(px(1.5)).bg(theme.caption_active()))
                    .child(div().h(px(1.5)).bg(theme.caption_active())),
            )
            .child(
                div()
                    .flex_1()
                    .text_size(theme.s(13.0))
                    .font_family("Franklin Gothic Medium")
                    .font_weight(gpui::FontWeight::BOLD)
                    .text_color(theme.title_text(active))
                    .child(title),
            )
            .child(
                self.caption_button("cap-min", "—", "Minimize", false, cx, |_t, w, _cx| {
                    w.minimize_window();
                }),
            )
            .child(self.caption_button(
                "cap-max",
                max_glyph,
                "Maximize",
                false,
                cx,
                |_t, w, _cx| {
                    w.zoom_window();
                },
            ))
            .child(
                self.caption_button("cap-close", "✕", "Close", true, cx, |t, w, cx| {
                    t.request_exit(w, cx);
                }),
            )
    }
}

impl gpui::Render for NotepadApp {
    fn render(&mut self, window: &mut Window, cx: &mut Context<Self>) -> impl IntoElement {
        let theme = self.theme;
        let menus = build_menus(self, cx);
        let open_menu = self.open_menu;
        let status_visible = self.status_bar_visible();
        let word_wrap = self.settings.word_wrap;
        let (caret_line, caret_col) = self.editor.read(cx).caret_line_col();
        let editor_focus = self.editor.read(cx).focus_handle.clone();
        let editor_entity = self.editor.clone();

        // Menu bar.
        let mut menu_bar = div()
            .h(theme.s(Metrics::MENU_BAR_HEIGHT))
            .bg(theme.face())
            .flex()
            .flex_row()
            .items_center()
            .px(px(2.0));
        let mut menu_left = px(2.0);
        let mut popup_left = px(2.0);
        for (i, menu) in menus.iter().enumerate() {
            let is_open = open_menu == Some(i);
            let width = px(10.0 + plain_label(&menu.label).chars().count() as f32 * 6.5);
            if is_open {
                popup_left = menu_left;
            }
            let label = plain_label(&menu.label);
            menu_bar = menu_bar.child(
                div()
                    .id(gpui::ElementId::Name(format!("menu-{i}").into()))
                    .px(px(6.0))
                    .py(px(2.0))
                    .bg(if is_open {
                        theme.highlight()
                    } else {
                        theme.face()
                    })
                    .text_size(theme.s(Metrics::MENU_FONT_SIZE))
                    .font_family(Metrics::UI_FONT)
                    .text_color(if is_open {
                        theme.highlight_text()
                    } else {
                        theme.text()
                    })
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(move |this, _e, _w, cx| {
                            this.refresh_clipboard(cx);
                            this.open_menu = if this.open_menu == Some(i) {
                                None
                            } else {
                                Some(i)
                            };
                            this.menu_highlight = Some(0);
                            cx.notify();
                        }),
                    )
                    .on_mouse_move(cx.listener(move |this, _e, _w, cx| {
                        if this.open_menu.is_some() && this.open_menu != Some(i) {
                            this.open_menu = Some(i);
                            this.menu_highlight = Some(0);
                            cx.notify();
                        }
                    }))
                    .child(label),
            );
            menu_left += width;
        }

        let editor_area = div()
            .id("editor-area")
            .role(Role::MultilineTextInput)
            .aria_label("Text editor")
            .track_focus(&editor_focus)
            .flex_1()
            .relative()
            .bg(theme.paper())
            .border_t_1()
            .border_color(theme.edit_border())
            .on_mouse_down(MouseButton::Left, {
                let e = editor_entity.clone();
                move |ev, w, cx| {
                    e.update(cx, |s, cx| s.on_mouse_down(ev, w, cx));
                }
            })
            .on_mouse_down(
                MouseButton::Right,
                cx.listener(|this, e: &gpui::MouseDownEvent, _w, cx| {
                    this.refresh_clipboard(cx);
                    this.context_menu = Some(e.position);
                    this.context_highlight = Some(0);
                    this.open_menu = None;
                    cx.notify();
                }),
            )
            .on_mouse_up(MouseButton::Left, {
                let e = editor_entity.clone();
                move |ev, w, cx| {
                    e.update(cx, |s, cx| s.on_mouse_up(ev, w, cx));
                }
            })
            // Releasing a drag-selection outside the editor (over the menu
            // bar, say) must end the selection too, or the next hover
            // keeps extending it.
            .on_mouse_up_out(MouseButton::Left, {
                let e = editor_entity.clone();
                move |ev, w, cx| {
                    e.update(cx, |s, cx| s.on_mouse_up(ev, w, cx));
                }
            })
            .on_mouse_move({
                let e = editor_entity.clone();
                move |ev, w, cx| {
                    e.update(cx, |s, cx| s.on_mouse_move(ev, w, cx));
                }
            })
            .on_scroll({
                let e = editor_entity.clone();
                move |ev, w, cx| {
                    e.update(cx, |s, cx| s.on_scroll_wheel(ev, w, cx));
                }
            })
            // The editor renders as its own child view, so its notifies
            // repaint only the text area instead of the whole window.
            .child(editor_entity.clone());

        let mut column = div()
            .flex()
            .flex_col()
            .flex_1()
            .bg(theme.face())
            .child(menu_bar)
            .child(
                div()
                    .flex()
                    .flex_row()
                    .flex_1()
                    .child(editor_area)
                    .child(self.vscrollbar(theme, cx)),
            );
        if !word_wrap {
            column = column.child(self.hscrollbar(theme, cx));
        }
        if status_visible {
            column = column.child(
                div()
                    .h(theme.s(Metrics::STATUS_BAR_HEIGHT))
                    .bg(theme.face())
                    .border_t_1()
                    .border_color(theme.rule_dark())
                    .flex()
                    .items_center()
                    .justify_end()
                    .px(px(8.0))
                    .child(widgets::label(
                        format!("Ln {caret_line}, Col {caret_col}"),
                        theme,
                    )),
            );
        }

        let mut root = div()
            .track_focus(&self.focus_handle)
            .size_full()
            .relative()
            .bg(theme.face())
            .on_key_down(cx.listener(|this, e: &gpui::KeyDownEvent, window, cx| {
                if this.on_key_down(e, window, cx) {
                    cx.stop_propagation();
                }
            }))
            .on_mouse_move(cx.listener(|this, e: &gpui::MouseMoveEvent, _w, cx| {
                if let Some(drag) = &this.drag_scrollbar {
                    let dy = e.position.y - drag.start_y;
                    let span = drag.total.max(1) as f32;
                    let per = f32::from(dy) / f32::from(drag.track_height.max(px(1.0)));
                    let target = (drag.start_top as f32 + per * span).max(0.0) as usize;
                    this.editor
                        .update(cx, |ed, cx| ed.scroll_to_line(target, cx));
                }
                if let Some(drag) = &this.drag_hscrollbar {
                    let dx = e.position.x - drag.start_x;
                    let frac = f32::from(dx) / f32::from(drag.track_width.max(px(1.0)));
                    let target = drag.start_left + drag.max_left * frac;
                    this.editor
                        .update(cx, |ed, cx| ed.set_scroll_left(target, cx));
                }
            }))
            .on_mouse_up(
                MouseButton::Left,
                cx.listener(|this, _e, _w, cx| {
                    if this.drag_scrollbar.take().is_some() || this.drag_hscrollbar.take().is_some()
                    {
                        cx.notify();
                    }
                }),
            )
            // File commands
            .on_action(cx.listener(|this, _: &NewDocument, w, cx| {
                if !this.modal_active() {
                    this.new_document(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &OpenDocument, w, cx| {
                if !this.modal_active() {
                    this.open_document(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &SaveDocument, w, cx| {
                if !this.modal_active() {
                    this.save(false, w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &PrintDocument, w, cx| {
                if !this.modal_active() {
                    this.print_document(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &ExitApp, w, cx| this.request_exit(w, cx)))
            .on_action(cx.listener(|this, _: &FindCmd, w, cx| {
                if !this.modal_active() {
                    this.show_find(false, w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &ReplaceCmd, w, cx| {
                if !this.modal_active() {
                    this.show_find(true, w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &FindNextCmd, w, cx| {
                if !this.modal_active() {
                    this.repeat_find(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &GoToCmd, w, cx| {
                if !this.modal_active() && !this.settings.word_wrap {
                    this.show_go_to(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &TimeDateCmd, w, cx| {
                if !this.modal_active() {
                    this.insert_time_date(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &HelpCmd, w, cx| {
                if !this.modal_active() {
                    this.show_help(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &UndoEdit, w, cx| {
                if !this.modal_active() {
                    this.act_undo(w, cx)
                }
            }))
            // Menu-only commands have handlers too, so dispatching them
            // (a future binding, an accessibility action) is never a no-op.
            .on_action(cx.listener(|this, _: &SaveAsDocument, w, cx| {
                if !this.modal_active() {
                    this.save_as(false, w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &PageSetupCmd, w, cx| {
                if !this.modal_active() {
                    this.show_page_setup(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &ToggleWordWrap, _w, cx| {
                if !this.modal_active() {
                    this.toggle_word_wrap(cx)
                }
            }))
            .on_action(cx.listener(|this, _: &FontCmd, w, cx| {
                if !this.modal_active() {
                    this.show_font(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &ToggleStatusBar, _w, cx| {
                if !this.modal_active() {
                    this.toggle_status_bar(cx)
                }
            }))
            .on_action(cx.listener(|this, _: &ToggleDarkMode, _w, cx| {
                if !this.modal_active() {
                    this.toggle_dark_mode(cx)
                }
            }))
            .on_action(cx.listener(|this, _: &AboutCmd, w, cx| {
                if !this.modal_active() {
                    this.show_about(w, cx)
                }
            }))
            .on_action(cx.listener(|this, _: &WindowMenuKey, w, _cx| {
                w.show_window_menu(gpui::point(px(8.0), this.theme.s(Metrics::CAPTION_HEIGHT)));
            }))
            .on_action(cx.listener(|this, _: &ContextMenuKey, _w, cx| {
                if !this.modal_active() {
                    this.refresh_clipboard(cx);
                    this.context_menu = Some(gpui::point(px(60.0), px(60.0)));
                    this.context_highlight = Some(0);
                    cx.notify();
                }
            }))
            // Clipboard / selection (routed)
            .on_action(cx.listener(|this, _: &CutSel, w, cx| this.act_cut(w, cx)))
            .on_action(cx.listener(|this, _: &CopySel, w, cx| this.act_copy(w, cx)))
            .on_action(cx.listener(|this, _: &PasteClip, w, cx| this.act_paste(w, cx)))
            .on_action(cx.listener(|this, _: &SelectAllText, w, cx| this.act_select_all(w, cx)))
            .on_action(cx.listener(|this, _: &DeleteSel, w, cx| this.act_delete(false, w, cx)))
            // Movement / editing
            .on_action(cx.listener(|this, _: &MoveLeft, w, cx| this.act_left(false, false, w, cx)))
            .on_action(
                cx.listener(|this, _: &MoveRight, w, cx| this.act_right(false, false, w, cx)),
            )
            .on_action(cx.listener(|this, _: &MoveUp, w, cx| this.act_up(false, w, cx)))
            .on_action(cx.listener(|this, _: &MoveDown, w, cx| this.act_down(false, w, cx)))
            .on_action(cx.listener(|this, _: &SelectLeft, w, cx| this.act_left(true, false, w, cx)))
            .on_action(
                cx.listener(|this, _: &SelectRight, w, cx| this.act_right(true, false, w, cx)),
            )
            .on_action(cx.listener(|this, _: &SelectUp, w, cx| this.act_up(true, w, cx)))
            .on_action(cx.listener(|this, _: &SelectDown, w, cx| this.act_down(true, w, cx)))
            .on_action(cx.listener(|this, _: &WordLeft, w, cx| this.act_left(false, true, w, cx)))
            .on_action(cx.listener(|this, _: &WordRight, w, cx| this.act_right(false, true, w, cx)))
            .on_action(
                cx.listener(|this, _: &SelectWordLeft, w, cx| this.act_left(true, true, w, cx)),
            )
            .on_action(
                cx.listener(|this, _: &SelectWordRight, w, cx| this.act_right(true, true, w, cx)),
            )
            .on_action(cx.listener(|this, _: &HomeKey, w, cx| this.act_home(false, false, w, cx)))
            .on_action(cx.listener(|this, _: &EndKey, w, cx| this.act_end(false, false, w, cx)))
            .on_action(cx.listener(|this, _: &SelectHome, w, cx| this.act_home(true, false, w, cx)))
            .on_action(cx.listener(|this, _: &SelectEnd, w, cx| this.act_end(true, false, w, cx)))
            .on_action(cx.listener(|this, _: &DocHome, w, cx| this.act_home(false, true, w, cx)))
            .on_action(cx.listener(|this, _: &DocEnd, w, cx| this.act_end(false, true, w, cx)))
            .on_action(
                cx.listener(|this, _: &SelectDocHome, w, cx| this.act_home(true, true, w, cx)),
            )
            .on_action(cx.listener(|this, _: &SelectDocEnd, w, cx| this.act_end(true, true, w, cx)))
            .on_action(cx.listener(|this, _: &PageUpKey, w, cx| this.act_page_up(false, w, cx)))
            .on_action(cx.listener(|this, _: &PageDownKey, w, cx| this.act_page_down(false, w, cx)))
            .on_action(cx.listener(|this, _: &SelectPageUp, w, cx| this.act_page_up(true, w, cx)))
            .on_action(
                cx.listener(|this, _: &SelectPageDown, w, cx| this.act_page_down(true, w, cx)),
            )
            .on_action(
                cx.listener(|this, _: &BackspaceKey, w, cx| this.act_backspace(false, w, cx)),
            )
            .on_action(cx.listener(|this, _: &DeleteKey, w, cx| this.act_delete(false, w, cx)))
            .on_action(
                cx.listener(|this, _: &WordBackspace, w, cx| this.act_backspace(true, w, cx)),
            )
            .on_action(cx.listener(|this, _: &WordDelete, w, cx| this.act_delete(true, w, cx)))
            .on_action(cx.listener(|this, _: &EnterKey, w, cx| this.act_enter(w, cx)))
            .on_action(cx.listener(|this, _: &TabKey, w, cx| this.act_tab(w, cx)))
            .on_action(cx.listener(|this, _: &TabBackKey, w, cx| this.act_tab_back(w, cx)))
            .on_action(cx.listener(|this, _: &EscapeKey, w, cx| this.act_escape(w, cx)))
            .on_drop(cx.listener(|this, paths: &gpui::ExternalPaths, w, cx| {
                this.on_files_dropped(paths.paths().to_vec(), w, cx);
            }))
            .child(self.frame_wrap(
                column,
                window.is_window_active(),
                window.is_maximized(),
                theme,
                cx,
            ));

        if let Some(open) = open_menu {
            // Click-away layer under the popup.
            root = root.child(div().id("menu-away").absolute().inset_0().on_mouse_down(
                MouseButton::Left,
                cx.listener(|this, _e, _w, cx| {
                    this.open_menu = None;
                    cx.notify();
                }),
            ));
            if let Some(menu) = menus.get(open) {
                let clamped_left =
                    popup_left.min((window.viewport_size().width - px(210.0)).max(px(0.0)));
                root = root.child(self.menu_popup(menu, clamped_left, theme, cx));
            }
        }
        if self.context_menu.is_some() {
            root = root.child(div().id("ctx-away").absolute().inset_0().on_mouse_down(
                MouseButton::Left,
                cx.listener(|this, _e, _w, cx| {
                    this.context_menu = None;
                    cx.notify();
                }),
            ));
            root = root.child(self.context_popup(theme, window.viewport_size(), cx));
        }
        if self.find.is_some() {
            root = root.child(self.find_panel(theme, cx));
        }
        if self.modal.is_some() {
            root = root.child(self.modal_layer(theme, window, cx));
        }
        root
    }
}

/// (thumb size, thumb position) as fractions of the track, for a viewport
/// of `view` over `content` scrolled by `position` (all in pixels).
fn thumb_fractions(view: f32, content: f32, position: f32) -> (f32, f32) {
    if content <= view || content <= 0.0 {
        return (1.0, 0.0);
    }
    let thumb = (view / content).clamp(0.0, 1.0);
    let pos = (position / (content - view)).clamp(0.0, 1.0);
    (thumb, pos)
}

#[cfg(test)]
mod tests {
    use super::thumb_fractions;

    #[test]
    fn horizontal_thumb_reflects_position() {
        // FIND-019: the thumb used to sit fixed at the left at 60px wide.
        assert_eq!(thumb_fractions(100.0, 100.0, 0.0), (1.0, 0.0));
        assert_eq!(thumb_fractions(100.0, 400.0, 0.0), (0.25, 0.0));
        assert_eq!(thumb_fractions(100.0, 400.0, 150.0), (0.25, 0.5));
        assert_eq!(thumb_fractions(100.0, 400.0, 9_999.0), (0.25, 1.0));
        assert_eq!(thumb_fractions(0.0, 0.0, 0.0), (1.0, 0.0));
    }
}
