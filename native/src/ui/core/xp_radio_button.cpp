#include "ui/core/xp_radio_button.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/core/math.hpp>

#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"

namespace godot {

XpRadioButton::XpRadioButton() {
	set_focus_mode(Control::FOCUS_ALL);
	set_default_cursor_shape(Control::CURSOR_POINTING_HAND);
	_fit_label();
}

XpRadioButton *XpRadioButton::create(const String &p_button_label, bool p_chosen) {
	XpRadioButton *button = memnew(XpRadioButton);
	button->label = p_button_label;
	button->set_is_selected(p_chosen);
	button->_fit_label();
	return button;
}

void XpRadioButton::_fit_label() {
	set_custom_minimum_size(Vector2(13.0 + 6.0 + XpDraw::text_width(label) + 2.0, 15.0));
}

void XpRadioButton::set_is_selected(bool p_value) {
	is_selected = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpRadioButton::xp_theme_changed() {
	queue_redraw();
}

void XpRadioButton::_accessibility_select(const Variant &p_data) {
	emit_signal("selected");
}

Dictionary XpRadioButton::accessibility_info() {
	Dictionary info;
	info["role"] = "radio_button";
	info["name"] = label;
	info["checked"] = is_selected;
	info["action"] = callable_mp(this, &XpRadioButton::_accessibility_select);
	return info;
}

void XpRadioButton::_notification(int p_what) {
	if (p_what == NOTIFICATION_FOCUS_ENTER || p_what == NOTIFICATION_FOCUS_EXIT) {
		queue_redraw();
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void XpRadioButton::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventKey> key = p_event;
	if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT && mouse->is_pressed()) {
		grab_focus();
		emit_signal("selected");
		accept_event();
	} else if (key.is_valid() && key->is_pressed()) {
		const Key keycode = key->get_keycode();
		if (keycode == KEY_SPACE && !key->is_echo()) {
			emit_signal("selected");
			accept_event();
		} else if (keycode == KEY_LEFT || keycode == KEY_UP) {
			emit_signal("moved", -1);
			accept_event();
		} else if (keycode == KEY_RIGHT || keycode == KEY_DOWN) {
			emit_signal("moved", 1);
			accept_event();
		}
	}
}

void XpRadioButton::_draw() {
	const Vector2 size = get_size();
	const double box_top = Math::floor(((double)size.y - 13.0) / 2.0);
	draw_texture(XpDraw::box_texture(true), Vector2(0, box_top));
	if (is_selected) {
		draw_circle(Vector2(6.5, 6.5 + box_top), 2.5, XpColors::check_mark(), true, -1.0, true);
	}
	XpDraw::text_in(this, Rect2(19, 0, (double)size.x - 19, size.y), label, XpColors::text());
	if (has_focus() && XpDraw::get_keyboard_active()) {
		const double height = XpFonts::ui()->get_height(XpFonts::ui_size());
		XpDraw::focus_cue(this, Rect2(19, Math::floor(((double)size.y - height) / 2.0), XpDraw::text_width(label), height),
				XpColors::text());
	}
}

void XpRadioButton::_bind_methods() {
	ClassDB::bind_static_method("XpRadioButton", D_METHOD("create", "button_label", "chosen"), &XpRadioButton::create, DEFVAL(""), DEFVAL(false));
	ClassDB::bind_method(D_METHOD("get_label"), &XpRadioButton::get_label);
	ClassDB::bind_method(D_METHOD("set_label", "value"), &XpRadioButton::set_label);
	ClassDB::bind_method(D_METHOD("get_is_selected"), &XpRadioButton::get_is_selected);
	ClassDB::bind_method(D_METHOD("set_is_selected", "value"), &XpRadioButton::set_is_selected);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpRadioButton::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpRadioButton::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "label"), "set_label", "get_label");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_selected"), "set_is_selected", "get_is_selected");
	ADD_SIGNAL(MethodInfo("selected"));
	ADD_SIGNAL(MethodInfo("moved", PropertyInfo(Variant::INT, "step")));
}

} // namespace godot
