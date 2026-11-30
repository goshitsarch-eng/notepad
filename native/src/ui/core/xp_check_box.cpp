#include "ui/core/xp_check_box.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"

namespace godot {

XpCheckBox::XpCheckBox() {
	set_focus_mode(Control::FOCUS_ALL);
	set_default_cursor_shape(Control::CURSOR_POINTING_HAND);
	_fit_label();
}

XpCheckBox *XpCheckBox::create(const String &p_box_label, bool p_checked) {
	XpCheckBox *box = memnew(XpCheckBox);
	box->label = p_box_label;
	box->set_value(p_checked);
	box->_fit_label();
	return box;
}

void XpCheckBox::_fit_label() {
	set_custom_minimum_size(Vector2(13.0 + 6.0 + XpDraw::text_width(label) + 2.0, 15.0));
}

void XpCheckBox::set_value(bool p_value) {
	value = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpCheckBox::xp_theme_changed() {
	queue_redraw();
}

void XpCheckBox::_accessibility_toggle(const Variant &p_data) {
	_toggle();
}

Dictionary XpCheckBox::accessibility_info() {
	Dictionary info;
	info["role"] = "check_box";
	info["name"] = label;
	info["checked"] = value;
	info["action"] = callable_mp(this, &XpCheckBox::_accessibility_toggle);
	return info;
}

void XpCheckBox::_notification(int p_what) {
	if (p_what == NOTIFICATION_FOCUS_ENTER || p_what == NOTIFICATION_FOCUS_EXIT) {
		queue_redraw();
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void XpCheckBox::_toggle() {
	set_value(!value);
	emit_signal("toggled", value);
}

void XpCheckBox::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventKey> key = p_event;
	if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT && mouse->is_pressed()) {
		grab_focus();
		_toggle();
		accept_event();
	} else if (key.is_valid() && key->is_pressed() && !key->is_echo() && key->get_keycode() == KEY_SPACE) {
		_toggle();
		accept_event();
	}
}

void XpCheckBox::_draw() {
	const Vector2 size = get_size();
	const double box_top = Math::floor(((double)size.y - 13.0) / 2.0);
	draw_texture(XpDraw::box_texture(false), Vector2(0, box_top));
	if (value) {
		PackedVector2Array points;
		points.push_back(Vector2(3, 6.5) + Vector2(0, box_top));
		points.push_back(Vector2(5.5, 9) + Vector2(0, box_top));
		points.push_back(Vector2(10, 3.8) + Vector2(0, box_top));
		draw_polyline(points, XpColors::check_mark(), 2.0, true);
	}
	const Rect2 label_box = Rect2(19, 0, (double)size.x - 19, size.y);
	XpDraw::text_in(this, label_box, label, XpColors::text());
	if (has_focus() && XpDraw::get_keyboard_active()) {
		const Rect2 text_box = Rect2(19, Math::floor(((double)size.y - (double)XpFonts::ui()->get_height(XpFonts::ui_size())) / 2.0),
				XpDraw::text_width(label), XpFonts::ui()->get_height(XpFonts::ui_size()));
		XpDraw::focus_cue(this, text_box, XpColors::text());
	}
}

void XpCheckBox::_bind_methods() {
	ClassDB::bind_static_method("XpCheckBox", D_METHOD("create", "box_label", "checked"), &XpCheckBox::create, DEFVAL(""), DEFVAL(false));
	ClassDB::bind_method(D_METHOD("get_label"), &XpCheckBox::get_label);
	ClassDB::bind_method(D_METHOD("set_label", "value"), &XpCheckBox::set_label);
	ClassDB::bind_method(D_METHOD("get_value"), &XpCheckBox::get_value);
	ClassDB::bind_method(D_METHOD("set_value", "value"), &XpCheckBox::set_value);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpCheckBox::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpCheckBox::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "label"), "set_label", "get_label");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "value"), "set_value", "get_value");
	ADD_SIGNAL(MethodInfo("toggled", PropertyInfo(Variant::BOOL, "value")));
}

} // namespace godot
