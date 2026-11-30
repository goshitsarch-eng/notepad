#include "ui/core/xp_text_box.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/core/math.hpp>

#include "data/clipboard.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

XpTextBox::XpTextBox() {
	set_custom_minimum_size(Vector2(0.0, XpMetrics::FIELD_HEIGHT));
	set_context_menu_enabled(false);
	// Enter submits a dialog's box, and the box must go on taking keys: the engine would
	// otherwise leave edit mode on Enter and ignore typing until it was clicked again.
	set_keep_editing_on_text_submit(true);
	set_caret_blink_enabled(true);
	set_select_all_on_focus(false);
	set_deselect_on_focus_loss_enabled(false);
	connect("gui_input", callable_mp(this, &XpTextBox::_intercept));
	connect("text_changed", callable_mp(this, &XpTextBox::_on_text_changed));
	_apply();
}

XpTextBox *XpTextBox::create(const String &p_allowed, double p_box_width) {
	XpTextBox *box = memnew(XpTextBox);
	box->allowed_characters = p_allowed;
	box->set_custom_minimum_size(Vector2(p_box_width, XpMetrics::FIELD_HEIGHT));
	return box;
}

void XpTextBox::set_accessible_name(const String &p_value) {
	accessible_name = p_value;
	set_accessibility_name(p_value);
}

void XpTextBox::_intercept(const Ref<InputEvent> &p_event) {
	const Ref<InputEventKey> key = p_event;
	if (key.is_null() || !key->is_pressed()) {
		return;
	}
	const bool command = key->is_ctrl_pressed() || key->is_meta_pressed();
	const Key keycode = key->get_keycode();
	if (command && !key->is_alt_pressed() && !key->is_shift_pressed()) {
		switch (keycode) {
			case KEY_A:
				select_all();
				accept_event();
				break;
			case KEY_Z:
				menu_option(MENU_UNDO);
				accept_event();
				break;
			case KEY_C:
			case KEY_INSERT:
				if (has_selection()) {
					Clipboard::set_text(get_selected_text());
				}
				accept_event();
				break;
			case KEY_X:
				if (has_selection() && is_editable()) {
					Clipboard::set_text(get_selected_text());
					delete_text(get_selection_from_column(), get_selection_to_column());
				}
				accept_event();
				break;
			case KEY_V:
				_paste_clipboard();
				accept_event();
				break;
			default:
				break;
		}
	} else if (!command && !key->is_alt_pressed() && key->is_shift_pressed()) {
		switch (keycode) {
			case KEY_INSERT:
				_paste_clipboard();
				accept_event();
				break;
			case KEY_DELETE:
				if (has_selection() && is_editable()) {
					Clipboard::set_text(get_selected_text());
					delete_text(get_selection_from_column(), get_selection_to_column());
				}
				accept_event();
				break;
			default:
				break;
		}
	} else if (!command && key->is_alt_pressed() && !key->is_shift_pressed() && keycode == KEY_BACKSPACE) {
		menu_option(MENU_UNDO);
		accept_event();
	}
}

void XpTextBox::_paste_clipboard() {
	if (!is_editable()) {
		return;
	}
	const String pasted = Clipboard::get_text().replace("\r\n", " ").replace("\n", " ").replace("\r", " ");
	if (pasted.is_empty()) {
		return;
	}
	if (has_selection()) {
		delete_text(get_selection_from_column(), get_selection_to_column());
	}
	insert_text_at_caret(pasted);
}

void XpTextBox::xp_theme_changed() {
	_apply();
}

void XpTextBox::_apply() {
	add_theme_font_override("font", XpFonts::ui());
	add_theme_font_size_override("font_size", XpFonts::ui_size());
	add_theme_color_override("font_color", XpColors::text());
	add_theme_color_override("font_selected_color", XpColors::highlight_text());
	add_theme_color_override("selection_color", XpColors::highlight());
	add_theme_color_override("caret_color", XpColors::text());
	add_theme_constant_override("caret_width", 1);
	add_theme_constant_override("minimum_character_width", 1);
	Ref<StyleBoxFlat> box;
	box.instantiate();
	box->set_bg_color(XpColors::paper());
	box->set_border_color(XpColors::edit_border());
	box->set_border_width_all(1);
	box->set_content_margin(SIDE_LEFT, 3);
	box->set_content_margin(SIDE_RIGHT, 3);
	box->set_content_margin(SIDE_TOP, 1);
	box->set_content_margin(SIDE_BOTTOM, 1);
	for (const char *name : { "normal", "focus", "read_only" }) {
		add_theme_stylebox_override(name, box);
	}
}

void XpTextBox::_on_text_changed(const String &p_new_text) {
	if (allowed_characters.is_empty()) {
		return;
	}
	String kept = "";
	for (int64_t index = 0; index < p_new_text.length(); index++) {
		const String character = p_new_text.substr(index, 1);
		if (allowed_characters.contains(character)) {
			kept += character;
		}
	}
	if (kept == p_new_text) {
		return;
	}
	const int64_t column = get_caret_column() - (p_new_text.length() - kept.length());
	set_text(kept);
	set_caret_column(Math::max(column, (int64_t)0));
}

void XpTextBox::set_text_selected(const String &p_value) {
	set_text(p_value);
	set_caret_column(p_value.length());
	select_all();
}

void XpTextBox::_bind_methods() {
	ClassDB::bind_static_method("XpTextBox", D_METHOD("create", "allowed", "box_width"), &XpTextBox::create, DEFVAL(""), DEFVAL(0.0));
	ClassDB::bind_method(D_METHOD("get_allowed_characters"), &XpTextBox::get_allowed_characters);
	ClassDB::bind_method(D_METHOD("set_allowed_characters", "value"), &XpTextBox::set_allowed_characters);
	ClassDB::bind_method(D_METHOD("get_accessible_name"), &XpTextBox::get_accessible_name);
	ClassDB::bind_method(D_METHOD("set_accessible_name", "value"), &XpTextBox::set_accessible_name);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpTextBox::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("set_text_selected", "value"), &XpTextBox::set_text_selected);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "allowed_characters"), "set_allowed_characters", "get_allowed_characters");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "accessible_name"), "set_accessible_name", "get_accessible_name");
}

} // namespace godot
