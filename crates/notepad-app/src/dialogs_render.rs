//! Rendering of the modeless Find/Replace panel and the modal dialogs.
//! Dialogs are drawn inside the window, as in the original; all except
//! Find/Replace are modal.

use gpui::{div, prelude::*, px, Context, MouseButton, StatefulInteractiveElement, Window};
use notepad_core::{EditorFont, FileEncoding, FileTypeFilter, FontFaceStyle};

use crate::app::{Choice, ComboKind, MessageIcon, Modal, NotepadApp};
use crate::theme::{Metrics, Theme};
use crate::widgets;

impl NotepadApp {
    pub(crate) fn find_panel(&self, theme: Theme, cx: &mut Context<Self>) -> gpui::Div {
        let Some(panel) = self.find.as_ref() else {
            return div();
        };
        let title = if panel.replace { "Replace" } else { "Find" };
        let mut body = div()
            .flex()
            .flex_col()
            .gap(px(6.0))
            .p(theme.s(Metrics::DIALOG_PADDING))
            .child(
                div()
                    .flex()
                    .flex_row()
                    .items_center()
                    .gap(px(6.0))
                    .child(div().w(px(82.0)).child(widgets::label("Find what:", theme)))
                    .child(crate::render::field_pub(
                        panel.find_box.clone(),
                        "Find what",
                        theme,
                        cx,
                    )),
            );
        if panel.replace {
            body = body.child(
                div()
                    .flex()
                    .flex_row()
                    .items_center()
                    .gap(px(6.0))
                    .child(
                        div()
                            .w(px(82.0))
                            .child(widgets::label("Replace with:", theme)),
                    )
                    .child(crate::render::field_pub(
                        panel.replace_box.clone(),
                        "Replace with",
                        theme,
                        cx,
                    )),
            );
        }
        body = body
            .child(
                div()
                    .flex()
                    .flex_row()
                    .gap(px(12.0))
                    .child(
                        widgets::check_box(
                            "find-whole",
                            "Match whole word only",
                            panel.whole_word,
                            theme,
                        )
                        .on_mouse_down(
                            MouseButton::Left,
                            cx.listener(|this, _e, _w, cx| {
                                if let Some(p) = &mut this.find {
                                    p.whole_word = !p.whole_word;
                                }
                                cx.notify();
                            }),
                        ),
                    )
                    .child(
                        widgets::check_box("find-case", "Match case", panel.match_case, theme)
                            .on_mouse_down(
                                MouseButton::Left,
                                cx.listener(|this, _e, _w, cx| {
                                    if let Some(p) = &mut this.find {
                                        p.match_case = !p.match_case;
                                    }
                                    cx.notify();
                                }),
                            ),
                    ),
            )
            .when(!panel.replace, |body| {
                body.child(
                    div()
                        .flex()
                        .flex_row()
                        .items_center()
                        .gap(px(8.0))
                        .child(widgets::label("Direction", theme))
                        .child(
                            widgets::radio_button("find-up", "Up", !panel.down, theme)
                                .on_mouse_down(
                                    MouseButton::Left,
                                    cx.listener(|this, _e, _w, cx| {
                                        if let Some(p) = &mut this.find {
                                            p.down = false;
                                        }
                                        cx.notify();
                                    }),
                                ),
                        )
                        .child(
                            widgets::radio_button("find-down", "Down", panel.down, theme)
                                .on_mouse_down(
                                    MouseButton::Left,
                                    cx.listener(|this, _e, _w, cx| {
                                        if let Some(p) = &mut this.find {
                                            p.down = true;
                                        }
                                        cx.notify();
                                    }),
                                ),
                        ),
                )
            });
        let mut buttons = div().flex().flex_row().gap(px(6.0)).child(
            widgets::button("find-next", "Find Next", theme, true, true).on_mouse_down(
                MouseButton::Left,
                cx.listener(|this, _e, w, cx| {
                    let options = this.find_options_pub(cx);
                    this.find_next(options, w, cx);
                    if let Some(p) = &this.find {
                        {
                            let __h = (p.find_box.read(cx)).focus_handle.clone();
                            w.focus(&__h, cx)
                        };
                    }
                }),
            ),
        );
        if panel.replace {
            buttons = buttons
                .child(
                    widgets::button("find-rep", "Replace", theme, false, true).on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, w, cx| this.replace_current(w, cx)),
                    ),
                )
                .child(
                    widgets::button("find-repall", "Replace All", theme, false, true)
                        .on_mouse_down(
                            MouseButton::Left,
                            cx.listener(|this, _e, w, cx| this.replace_all_matches(w, cx)),
                        ),
                );
        }
        buttons = buttons.child(
            widgets::button("find-cancel", "Cancel", theme, false, true).on_mouse_down(
                MouseButton::Left,
                cx.listener(|this, _e, w, cx| this.close_find(w, cx)),
            ),
        );
        body = body.child(buttons);
        div()
            .absolute()
            .top(theme.s(Metrics::CAPTION_HEIGHT + Metrics::MENU_BAR_HEIGHT + 8.0))
            .right(px(24.0))
            .child(widgets::dialog_frame(title, 380.0, theme).child(body))
    }

    pub(crate) fn modal_layer(
        &self,
        theme: Theme,
        _window: &mut Window,
        cx: &mut Context<Self>,
    ) -> gpui::Div {
        let content = match &self.modal {
            Some(Modal::Message(state)) => self
                .message_dialog(
                    state.title.clone(),
                    state.text.clone(),
                    state.icon,
                    state.choices.clone(),
                    theme,
                    cx,
                )
                .into_any_element(),
            Some(Modal::FileDialog(_)) => self.file_dialog(theme, cx).into_any_element(),
            Some(Modal::GoTo { box_ }) => {
                let input = box_.clone();
                widgets::dialog_frame("Go To Line", 230.0, theme)
                    .child(
                        div()
                            .flex()
                            .flex_col()
                            .gap(px(6.0))
                            .p(theme.s(Metrics::DIALOG_PADDING))
                            .child(widgets::label("Line Number:", theme))
                            .child(crate::render::field_pub(input, "Line number", theme, cx))
                            .child(
                                div()
                                    .flex()
                                    .flex_row()
                                    .gap(px(6.0))
                                    .mt(px(8.0))
                                    .child(
                                        widgets::button("goto-ok", "Go To", theme, true, true)
                                            .on_mouse_down(
                                                MouseButton::Left,
                                                cx.listener(|this, _e, w, cx| {
                                                    this.dialog_default(w, cx)
                                                }),
                                            ),
                                    )
                                    .child(
                                        widgets::button(
                                            "goto-cancel",
                                            "Cancel",
                                            theme,
                                            false,
                                            true,
                                        )
                                        .on_mouse_down(
                                            MouseButton::Left,
                                            cx.listener(|this, _e, w, cx| this.close_modal(w, cx)),
                                        ),
                                    ),
                            ),
                    )
                    .into_any_element()
            }
            Some(Modal::Font(_)) => self.font_dialog(theme, cx).into_any_element(),
            Some(Modal::PageSetup(_)) => self.page_setup_dialog(theme, cx).into_any_element(),
            Some(Modal::About) => self.about_dialog(theme, cx).into_any_element(),
            Some(Modal::Help { scroll }) => self.help_dialog(*scroll, theme, cx).into_any_element(),
            None => div().into_any_element(),
        };
        div()
            .absolute()
            .inset_0()
            .bg(theme.scrim())
            .flex()
            .items_center()
            .justify_center()
            // At the minimum window size (or a large uiScale) a dialog can
            // be taller than the window; scrolling keeps every button
            // reachable instead of clipped off-screen.
            .child(
                div()
                    .id("modal-scroll")
                    .max_h_full()
                    .overflow_y_scroll()
                    .child(content),
            )
    }

    fn message_dialog(
        &self,
        title: String,
        text: String,
        icon: MessageIcon,
        choices: Vec<Choice>,
        theme: Theme,
        cx: &mut Context<Self>,
    ) -> gpui::Stateful<gpui::Div> {
        let glyph = match icon {
            MessageIcon::Information => "info",
            MessageIcon::Warning => "warning",
            MessageIcon::ErrorIcon => "error",
        };
        let mut buttons = div().flex().flex_row().gap(px(6.0)).mt(px(10.0));
        for (i, choice) in choices.iter().enumerate() {
            let c = *choice;
            buttons = buttons.child(
                widgets::button(
                    gpui::ElementId::Name(format!("msg-{i}").into()),
                    c.label(),
                    theme,
                    i == 0,
                    true,
                )
                .on_mouse_down(
                    MouseButton::Left,
                    cx.listener(move |this, _e, w, cx| {
                        this.answer_message(Some(c), w, cx);
                    }),
                ),
            );
        }
        let mut lines = div().flex().flex_col();
        for line in text.split('\n') {
            lines = lines.child(widgets::label(line.to_string(), theme));
        }
        widgets::dialog_frame(&title, 380.0, theme).child(
            div()
                .flex()
                .flex_col()
                .p(theme.s(Metrics::DIALOG_PADDING))
                .child(
                    div()
                        .flex()
                        .flex_row()
                        .gap(px(10.0))
                        .child(widgets::icon_glyph(glyph, theme))
                        .child(lines),
                )
                .child(div().flex().justify_center().child(buttons)),
        )
    }

    fn file_dialog(&self, theme: Theme, cx: &mut Context<Self>) -> gpui::Stateful<gpui::Div> {
        let Some(Modal::FileDialog(dialog)) = &self.modal else {
            return div().id("empty-file-dialog");
        };
        let is_save = dialog.save;
        let title = if is_save { "Save As" } else { "Open" };
        let dir_text = dialog.directory.to_string_lossy().to_string();
        let type_labels = [
            FileTypeFilter::text_documents().label,
            FileTypeFilter::all_files().label,
        ];
        let mut encoding_labels: Vec<String> = Vec::new();
        if !is_save {
            encoding_labels.push("Detect automatically".into());
        }
        for e in FileEncoding::all() {
            encoding_labels.push(e.label().into());
        }
        let list_height_rows = 12usize;
        let first = dialog.list_scroll.min(dialog.entries.len());
        let mut list = div()
            .h(px(15.0) * list_height_rows as f32)
            .bg(theme.paper())
            .border_1()
            .border_color(theme.edit_border())
            .flex()
            .flex_col()
            .overflow_hidden()
            .on_scroll(cx.listener(|this, e: &gpui::ScrollEvent, _w, cx| {
                if let Some(Modal::FileDialog(d)) = &mut this.modal {
                    let dy = e.delta.pixel_delta(px(15.0)).y;
                    let delta = (-f32::from(dy) / 15.0) as isize;
                    let max = d.entries.len().saturating_sub(1);
                    d.list_scroll =
                        (d.list_scroll as isize + delta).clamp(0, max as isize) as usize;
                    cx.notify();
                }
            }));
        if let Some(error) = &dialog.error {
            list = list.child(
                div()
                    .p(px(6.0))
                    .child(widgets::gray_label(error.clone(), theme)),
            );
        }
        for (offset, entry) in dialog
            .entries
            .iter()
            .skip(first)
            .take(list_height_rows)
            .enumerate()
        {
            let index = first + offset;
            let selected = dialog.selected == Some(index);
            let icon = if entry.is_directory { "📁 " } else { "📄 " };
            let modified = self.modified_text(entry);
            let size = if entry.is_directory {
                String::new()
            } else {
                format!("{} KB", entry.size.div_ceil(1024))
            };
            list = list.child(
                div()
                    .id(gpui::ElementId::Name(format!("file-row-{index}").into()))
                    .h(px(15.0))
                    .px(px(2.0))
                    .flex()
                    .flex_row()
                    .items_center()
                    .gap(px(8.0))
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
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(move |this, e: &gpui::MouseDownEvent, w, cx| {
                            let mut enter_dir: Option<std::path::PathBuf> = None;
                            let mut chosen_name: Option<String> = None;
                            if let Some(Modal::FileDialog(d)) = &mut this.modal {
                                if let Some(entry) = d.entries.get(index) {
                                    if e.click_count >= 2 && entry.is_directory {
                                        enter_dir = Some(entry.path.clone());
                                    } else {
                                        d.selected = Some(index);
                                        if !entry.is_directory {
                                            chosen_name = Some(entry.name.clone());
                                        }
                                    }
                                }
                            }
                            if let Some(dir) = enter_dir {
                                if let Some(Modal::FileDialog(d)) = &mut this.modal {
                                    d.directory = dir;
                                    d.entries = Vec::new();
                                    d.error = None;
                                    d.selected = None;
                                    d.list_scroll = 0;
                                }
                                this.refresh_file_list_async(w, cx);
                            } else if e.click_count >= 2 {
                                this.file_dialog_confirm(w, cx);
                                return;
                            }
                            if let Some(name) = chosen_name {
                                if let Some(Modal::FileDialog(d)) = &this.modal {
                                    let input = d.name_box.clone();
                                    input.update(cx, |b, cx| b.set_text(&name, w, cx));
                                }
                            }
                            cx.notify();
                        }),
                    )
                    .child(div().flex_1().child(format!("{icon}{}", entry.name)))
                    .child(div().w(px(70.0)).child(size))
                    .child(div().w(px(140.0)).child(modified)),
            );
        }
        let type_value = type_labels[dialog.filter_index.min(1)].clone();
        let encoding_value =
            encoding_labels[dialog.encoding_index.min(encoding_labels.len() - 1)].clone();
        let mut frame = widgets::dialog_frame(title, 560.0, theme).child(
            div()
                .flex()
                .flex_col()
                .gap(px(8.0))
                .p(theme.s(Metrics::DIALOG_PADDING))
                .child(
                    div()
                        .flex()
                        .flex_row()
                        .items_center()
                        .gap(px(6.0))
                        .child(div().w(px(90.0)).child(widgets::label(
                            if is_save { "Save in:" } else { "Look in:" },
                            theme,
                        )))
                        .child(div().flex_1().child(widgets::label(dir_text, theme)))
                        .child(
                            widgets::button("file-up", "Up", theme, false, true)
                                .w(px(50.0))
                                .on_mouse_down(
                                    MouseButton::Left,
                                    cx.listener(|this, _e, w, cx| {
                                        if let Some(Modal::FileDialog(d)) = &mut this.modal {
                                            if let Some(parent) =
                                                d.directory.parent().map(|p| p.to_path_buf())
                                            {
                                                d.directory = parent;
                                            }
                                        }
                                        this.refresh_file_list_async(w, cx);
                                        cx.notify();
                                    }),
                                ),
                        ),
                )
                .child(list)
                .child(
                    div()
                        .flex()
                        .flex_row()
                        .items_center()
                        .gap(px(6.0))
                        .child(div().w(px(90.0)).child(widgets::label("File name:", theme)))
                        .child(crate::render::field_pub(
                            dialog.name_box.clone(),
                            "File name",
                            theme,
                            cx,
                        )),
                )
                .child(
                    div()
                        .flex()
                        .flex_row()
                        .items_center()
                        .gap(px(6.0))
                        .child(
                            div()
                                .w(px(90.0))
                                .child(widgets::label("Files of type:", theme)),
                        )
                        .child(
                            widgets::combo_face("file-type", &type_value, theme, theme.s(220.0))
                                .on_mouse_down(
                                    MouseButton::Left,
                                    cx.listener(|this, _e, _w, cx| {
                                        this.combo = if this.combo == Some(ComboKind::FileType) {
                                            None
                                        } else {
                                            Some(ComboKind::FileType)
                                        };
                                        cx.notify();
                                    }),
                                ),
                        ),
                )
                .child(
                    div()
                        .flex()
                        .flex_row()
                        .items_center()
                        .gap(px(6.0))
                        .child(div().w(px(90.0)).child(widgets::label("Encoding:", theme)))
                        .child(
                            widgets::combo_face("file-enc", &encoding_value, theme, theme.s(220.0))
                                .on_mouse_down(
                                    MouseButton::Left,
                                    cx.listener(|this, _e, _w, cx| {
                                        this.combo = if this.combo == Some(ComboKind::FileEncoding)
                                        {
                                            None
                                        } else {
                                            Some(ComboKind::FileEncoding)
                                        };
                                        cx.notify();
                                    }),
                                ),
                        ),
                )
                .child(
                    div()
                        .flex()
                        .flex_row()
                        .gap(px(6.0))
                        .justify_end()
                        .child(
                            widgets::button(
                                "file-ok",
                                if is_save { "Save" } else { "Open" },
                                theme,
                                true,
                                true,
                            )
                            .on_mouse_down(
                                MouseButton::Left,
                                cx.listener(|this, _e, w, cx| this.file_dialog_confirm(w, cx)),
                            ),
                        )
                        .child(
                            widgets::button("file-cancel", "Cancel", theme, false, true)
                                .on_mouse_down(
                                    MouseButton::Left,
                                    cx.listener(|this, _e, w, cx| {
                                        this.combo = None;
                                        this.pending_after_save = None;
                                        this.close_modal(w, cx);
                                    }),
                                ),
                        ),
                ),
        );
        // Combo dropdowns as an overlay list at the bottom of the dialog.
        if let Some(kind) = self.combo {
            let (labels, current): (Vec<String>, usize) = match kind {
                ComboKind::FileType => (type_labels.to_vec(), dialog.filter_index),
                ComboKind::FileEncoding => (encoding_labels.clone(), dialog.encoding_index),
            };
            let mut popup = div()
                .bg(theme.paper())
                .border_1()
                .border_color(theme.menu_border())
                .shadow_lg()
                .flex()
                .flex_col();
            for (i, text) in labels.into_iter().enumerate() {
                let selected = i == current;
                popup = popup.child(
                    div()
                        .id(gpui::ElementId::Name(format!("combo-{kind:?}-{i}").into()))
                        .h(px(17.0))
                        .px(px(4.0))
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
                        .cursor_pointer()
                        .on_mouse_down(
                            MouseButton::Left,
                            cx.listener(move |this, _e, w, cx| {
                                this.combo = None;
                                let mut refresh = false;
                                if let Some(Modal::FileDialog(d)) = &mut this.modal {
                                    match kind {
                                        ComboKind::FileType => {
                                            d.filter_index = i;
                                            refresh = true;
                                        }
                                        ComboKind::FileEncoding => {
                                            d.encoding_index = i;
                                        }
                                    }
                                }
                                if refresh {
                                    this.refresh_file_list_async(w, cx);
                                }
                                cx.notify();
                            }),
                        )
                        .child(text),
                );
            }
            frame = frame.child(
                div()
                    .px(theme.s(Metrics::DIALOG_PADDING))
                    .pb(theme.s(Metrics::DIALOG_PADDING))
                    .child(popup),
            );
        }
        frame
    }

    fn font_dialog(&self, theme: Theme, cx: &mut Context<Self>) -> gpui::Stateful<gpui::Div> {
        let Some(Modal::Font(state)) = &self.modal else {
            return div().id("empty-font-dialog");
        };
        let mut families = div()
            .h(px(150.0))
            .bg(theme.paper())
            .border_1()
            .border_color(theme.edit_border())
            .flex()
            .flex_col()
            .overflow_hidden();
        for name in EditorFont::families() {
            let selected = state.family == name;
            families = families.child(
                div()
                    .id(gpui::ElementId::Name(format!("font-{name}").into()))
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(move |this, e: &gpui::MouseDownEvent, w, cx| {
                            if let Some(Modal::Font(f)) = &mut this.modal {
                                f.family = name.to_string();
                            }
                            if e.click_count >= 2 {
                                this.dialog_default(w, cx);
                            } else {
                                cx.notify();
                            }
                        }),
                    )
                    .child(widgets::list_row(name.to_string(), selected, theme)),
            );
        }
        let mut styles = div()
            .h(px(150.0))
            .bg(theme.paper())
            .border_1()
            .border_color(theme.edit_border())
            .flex()
            .flex_col()
            .overflow_hidden();
        for style in FontFaceStyle::all() {
            let selected = state.style == style;
            styles = styles.child(
                div()
                    .id(gpui::ElementId::Name(
                        format!("style-{}", style as i32).into(),
                    ))
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(move |this, _e, _w, cx| {
                            if let Some(Modal::Font(f)) = &mut this.modal {
                                f.style = style;
                            }
                            cx.notify();
                        }),
                    )
                    .child(widgets::list_row(
                        style.label().to_string(),
                        selected,
                        theme,
                    )),
            );
        }
        let mut sizes = div()
            .h(px(120.0))
            .bg(theme.paper())
            .border_1()
            .border_color(theme.edit_border())
            .flex()
            .flex_col()
            .overflow_hidden();
        for size in EditorFont::sizes() {
            sizes = sizes.child(
                div()
                    .id(gpui::ElementId::Name(format!("size-{size}").into()))
                    .cursor_pointer()
                    .on_mouse_down(
                        MouseButton::Left,
                        cx.listener(move |this, _e, w, cx| {
                            if let Some(Modal::Font(f)) = &this.modal {
                                let input = f.size_box.clone();
                                input.update(cx, |b, cx| b.set_text(&size.to_string(), w, cx));
                            }
                            cx.notify();
                        }),
                    )
                    .child(widgets::list_row(size.to_string(), false, theme)),
            );
        }
        let sample_family = state.family.clone();
        // "NaN" parses successfully as a float; feeding it (or an infinity)
        // to px() would poison layout, so only finite sizes reach the sample.
        let sample_size = state
            .size_box
            .read(cx)
            .text()
            .trim()
            .parse::<f32>()
            .ok()
            .filter(|size| size.is_finite())
            .unwrap_or(10.0);
        let mut body = div()
            .flex()
            .flex_col()
            .gap(px(8.0))
            .p(theme.s(Metrics::DIALOG_PADDING))
            .child(
                div()
                    .flex()
                    .flex_row()
                    .gap(px(8.0))
                    .child(
                        div()
                            .flex_1()
                            .flex()
                            .flex_col()
                            .gap(px(4.0))
                            .child(widgets::label("Font:", theme))
                            .child(families),
                    )
                    .child(
                        div()
                            .w(px(130.0))
                            .flex()
                            .flex_col()
                            .gap(px(4.0))
                            .child(widgets::label("Font style:", theme))
                            .child(styles),
                    )
                    .child(
                        div()
                            .w(px(90.0))
                            .flex()
                            .flex_col()
                            .gap(px(4.0))
                            .child(widgets::label("Size:", theme))
                            .child(crate::render::field_pub(
                                state.size_box.clone(),
                                "Font size",
                                theme,
                                cx,
                            ))
                            .child(sizes),
                    ),
            )
            .child(
                div()
                    .border_1()
                    .border_color(theme.rule_dark())
                    .p(px(8.0))
                    .flex()
                    .flex_col()
                    .gap(px(4.0))
                    .child(widgets::label("Sample", theme))
                    .child(
                        div()
                            .font_family(sample_family)
                            .text_size(px((sample_size * 96.0 / 72.0).clamp(6.0, 48.0)))
                            .text_color(theme.text())
                            .child("AaBbYyZz"),
                    ),
            )
            .child(
                div()
                    .flex()
                    .flex_row()
                    .items_center()
                    .gap(px(6.0))
                    .child(widgets::label("Script:", theme))
                    .child(widgets::label("Western", theme)),
            );
        if let Some(error) = &state.error {
            body = body.child(widgets::label(error.clone(), theme));
        }
        body = body.child(
            div()
                .flex()
                .flex_row()
                .gap(px(6.0))
                .justify_end()
                .child(
                    widgets::button("font-ok", "OK", theme, true, true).on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, w, cx| this.dialog_default(w, cx)),
                    ),
                )
                .child(
                    widgets::button("font-cancel", "Cancel", theme, false, true).on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, w, cx| this.close_modal(w, cx)),
                    ),
                ),
        );
        widgets::dialog_frame("Font", 500.0, theme).child(body)
    }

    fn page_setup_dialog(&self, theme: Theme, cx: &mut Context<Self>) -> gpui::Stateful<gpui::Div> {
        let Some(Modal::PageSetup(state)) = &self.modal else {
            return div().id("empty-page-setup-dialog");
        };
        let app_cx: &gpui::App = cx;
        let row = |label: &str, input: gpui::Entity<crate::text_input::TextBox>, theme: Theme| {
            div()
                .flex()
                .flex_row()
                .items_center()
                .gap(px(6.0))
                .child(
                    div()
                        .w(px(70.0))
                        .child(widgets::label(label.to_string(), theme)),
                )
                .child(crate::render::field_pub(
                    input,
                    label.trim_end_matches(':'),
                    theme,
                    app_cx,
                ))
        };
        let margin =
            |label: &str, input: gpui::Entity<crate::text_input::TextBox>, theme: Theme| {
                div()
                    .flex()
                    .flex_row()
                    .items_center()
                    .gap(px(6.0))
                    .child(
                        div()
                            .w(px(50.0))
                            .child(widgets::label(label.to_string(), theme)),
                    )
                    .child(div().w(px(70.0)).child(crate::render::field_pub(
                        input,
                        label.trim_end_matches(':'),
                        theme,
                        app_cx,
                    )))
            };
        let mut body = div()
            .flex()
            .flex_col()
            .gap(px(8.0))
            .p(theme.s(Metrics::DIALOG_PADDING))
            .child(row("Header:", state.header_box.clone(), theme))
            .child(row("Footer:", state.footer_box.clone(), theme))
            .child(widgets::label("Margins (inches)", theme))
            .child(
                div()
                    .flex()
                    .flex_row()
                    .gap(px(12.0))
                    .child(margin("Left:", state.left_box.clone(), theme))
                    .child(margin("Right:", state.right_box.clone(), theme)),
            )
            .child(
                div()
                    .flex()
                    .flex_row()
                    .gap(px(12.0))
                    .child(margin("Top:", state.top_box.clone(), theme))
                    .child(margin("Bottom:", state.bottom_box.clone(), theme)),
            );
        if let Some(error) = &state.error {
            body = body.child(widgets::label(error.clone(), theme));
        }
        body = body.child(
            div()
                .flex()
                .flex_row()
                .gap(px(6.0))
                .justify_end()
                .child(
                    widgets::button("ps-ok", "OK", theme, true, true).on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, w, cx| this.dialog_default(w, cx)),
                    ),
                )
                .child(
                    widgets::button("ps-cancel", "Cancel", theme, false, true).on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, w, cx| this.close_modal(w, cx)),
                    ),
                ),
        );
        widgets::dialog_frame("Page Setup", 380.0, theme).child(body)
    }

    fn about_dialog(&self, theme: Theme, cx: &mut Context<Self>) -> gpui::Stateful<gpui::Div> {
        widgets::dialog_frame("About Notepad", 330.0, theme).child(
            div()
                .flex()
                .flex_col()
                .gap(px(6.0))
                .p(theme.s(Metrics::DIALOG_PADDING))
                .child(
                    div()
                        .text_size(px(16.0))
                        .font_family(Metrics::UI_FONT)
                        .text_color(theme.text())
                        .font_weight(gpui::FontWeight::BOLD)
                        .child("Notepad"),
                )
                .child(widgets::label(
                    format!("Version {}", notepad_core::APP_VERSION),
                    theme,
                ))
                .child(widgets::label(
                    "An unofficial recreation of Windows XP Notepad,",
                    theme,
                ))
                .child(widgets::label("written in Rust with GPUI.", theme))
                .child(widgets::label("Not affiliated with Microsoft.", theme))
                .child(div().flex().justify_center().mt(px(8.0)).child(
                    widgets::button("about-ok", "OK", theme, true, true).on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, w, cx| this.close_modal(w, cx)),
                    ),
                )),
        )
    }

    fn help_dialog(
        &self,
        scroll: usize,
        theme: Theme,
        cx: &mut Context<Self>,
    ) -> gpui::Stateful<gpui::Div> {
        const SHORTCUTS: &[(&str, &str)] = &[
            ("Ctrl+N", "New document"),
            ("Ctrl+O", "Open a file"),
            ("Ctrl+S", "Save"),
            ("Ctrl+P", "Print"),
            ("Ctrl+Z  or  Alt+Backspace", "Undo"),
            ("Ctrl+X", "Cut"),
            ("Ctrl+C  or  Ctrl+Insert", "Copy"),
            ("Ctrl+V  or  Shift+Insert", "Paste"),
            ("Del", "Delete the selection"),
            ("Ctrl+A", "Select all"),
            ("Ctrl+F", "Find"),
            ("F3", "Find next"),
            ("Ctrl+H", "Replace"),
            ("Ctrl+G", "Go To line (Word Wrap off)"),
            ("F5", "Insert time and date"),
            ("F1", "Help topics"),
            ("F10", "Toggle menu bar keyboard cues"),
            ("Shift+F10", "Open the editor shortcut menu"),
            ("Alt + letter", "Open a menu, e.g. Alt+F for File"),
            ("Alt+F4", "Exit Notepad"),
            (
                "Ctrl+Home  or  Ctrl+End",
                "Move to the start or end of the document",
            ),
            ("Esc", "Close a menu or dialog"),
            ("Tab", "Insert a tab character"),
            ("Enter", "Press the highlighted button in a dialog"),
        ];
        const VISIBLE: usize = 14;
        let visible = VISIBLE;
        let mut table = div()
            .flex()
            .flex_col()
            .h(px(15.0) * visible as f32)
            .overflow_hidden()
            .on_scroll(cx.listener(|this, e: &gpui::ScrollEvent, _w, cx| {
                if let Some(Modal::Help { scroll }) = &mut this.modal {
                    let dy = e.delta.pixel_delta(px(15.0)).y;
                    let delta = (-f32::from(dy) / 15.0) as isize;
                    *scroll = (*scroll as isize + delta)
                        .clamp(0, (SHORTCUTS.len() - VISIBLE) as isize)
                        as usize;
                    cx.notify();
                }
            }));
        for (keys, what) in SHORTCUTS.iter().skip(scroll).take(visible) {
            table = table.child(
                div()
                    .flex()
                    .flex_row()
                    .h(px(15.0))
                    .child(
                        div()
                            .w(px(180.0))
                            .child(widgets::label(keys.to_string(), theme)),
                    )
                    .child(widgets::label(what.to_string(), theme)),
            );
        }
        widgets::dialog_frame("Notepad Help", 400.0, theme).child(
            div()
                .flex()
                .flex_col()
                .gap(px(8.0))
                .p(theme.s(Metrics::DIALOG_PADDING))
                .child(
                    div()
                        .text_size(theme.s(Metrics::UI_FONT_SIZE))
                        .font_family(Metrics::UI_FONT)
                        .text_color(theme.text())
                        .font_weight(gpui::FontWeight::BOLD)
                        .child("Keyboard shortcuts"),
                )
                .child(table)
                .child(div().flex().justify_center().child(
                    widgets::button("help-ok", "OK", theme, true, true).on_mouse_down(
                        MouseButton::Left,
                        cx.listener(|this, _e, w, cx| this.close_modal(w, cx)),
                    ),
                )),
        )
    }
}
