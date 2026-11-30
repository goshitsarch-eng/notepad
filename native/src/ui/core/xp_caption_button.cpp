#include "ui/core/xp_caption_button.h"

#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>

#include "ui/core/xp_accessibility.h"
#include "ui/theme/xp_colors.h"

namespace godot {

XpCaptionButton::XpCaptionButton() {
	set_custom_minimum_size(Vector2(21, 21));
	set_size(Vector2(21, 21));
	set_focus_mode(Control::FOCUS_NONE);
	set_default_cursor_shape(Control::CURSOR_POINTING_HAND);
}

XpCaptionButton *XpCaptionButton::create(int p_button_kind) {
	XpCaptionButton *button = memnew(XpCaptionButton);
	button->set_kind(p_button_kind);
	return button;
}

void XpCaptionButton::set_kind(int p_value) {
	kind = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpCaptionButton::set_active(bool p_value) {
	active = p_value;
	queue_redraw();
}

String XpCaptionButton::accessible_label() const {
	switch (kind) {
		case MINIMIZE:
			return "Minimize";
		case MAXIMIZE:
			return "Maximize";
		case RESTORE:
			return "Restore";
		default:
			break;
	}
	return "Close";
}

void XpCaptionButton::xp_theme_changed() {
	queue_redraw();
}

void XpCaptionButton::_accessibility_press(const Variant &p_data) {
	emit_signal("pressed");
}

Dictionary XpCaptionButton::accessibility_info() {
	Dictionary info;
	info["role"] = "button";
	info["name"] = accessible_label();
	info["action"] = callable_mp(this, &XpCaptionButton::_accessibility_press);
	return info;
}

void XpCaptionButton::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	} else if (p_what == NOTIFICATION_MOUSE_ENTER) {
		_hovered = true;
		queue_redraw();
	} else if (p_what == NOTIFICATION_MOUSE_EXIT) {
		_hovered = false;
		_held = false;
		queue_redraw();
	}
}

void XpCaptionButton::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT) {
		if (mouse->is_pressed()) {
			_held = true;
			queue_redraw();
		} else {
			const bool was_held = _held;
			_held = false;
			queue_redraw();
			if (was_held && Rect2(Vector2(), get_size()).has_point(mouse->get_position())) {
				emit_signal("pressed");
			}
		}
		accept_event();
	}
}

Color XpCaptionButton::_background() const {
	if (kind == CLOSE) {
		if (_held) {
			return XpColors::close_button_pressed();
		}
		if (_hovered) {
			return XpColors::close_button_hover();
		}
		return XpColors::close_button();
	}
	if (!active) {
		return XpColors::caption_inactive();
	}
	if (_held) {
		return XpColors::caption_pressed();
	}
	if (_hovered) {
		return XpColors::caption_hover();
	}
	return XpColors::caption_active();
}

void XpCaptionButton::_draw() {
	Ref<StyleBoxFlat> box;
	box.instantiate();
	box->set_bg_color(_background());
	box->set_border_color(XpColors::button_glyph_edge());
	box->set_border_width_all(1);
	box->set_corner_radius_all(3);
	box->set_anti_aliased(true);
	draw_style_box(box, Rect2(Vector2(), get_size()));
	const Color white = Color(1, 1, 1, 1);
	switch (kind) {
		case MINIMIZE:
			draw_rect(Rect2(5, 13, 7, 3), white);
			break;
		case MAXIMIZE:
			draw_rect(Rect2(5, 5, 11, 3), white);
			draw_rect(Rect2(5, 8, 1, 7), white);
			draw_rect(Rect2(15, 8, 1, 7), white);
			draw_rect(Rect2(5, 14, 11, 1), white);
			break;
		case RESTORE:
			draw_rect(Rect2(8, 4, 8, 2), white);
			draw_rect(Rect2(15, 4, 1, 6), white);
			draw_rect(Rect2(4, 8, 9, 3), white);
			draw_rect(Rect2(4, 11, 1, 5), white);
			draw_rect(Rect2(12, 11, 1, 5), white);
			draw_rect(Rect2(4, 15, 9, 1), white);
			break;
		case CLOSE:
			draw_line(Vector2(6, 6), Vector2(15, 15), white, 2.0, true);
			draw_line(Vector2(15, 6), Vector2(6, 15), white, 2.0, true);
			break;
		default:
			break;
	}
}

void XpCaptionButton::_bind_methods() {
	BIND_ENUM_CONSTANT(MINIMIZE);
	BIND_ENUM_CONSTANT(MAXIMIZE);
	BIND_ENUM_CONSTANT(RESTORE);
	BIND_ENUM_CONSTANT(CLOSE);
	ClassDB::bind_static_method("XpCaptionButton", D_METHOD("create", "button_kind"), &XpCaptionButton::create, DEFVAL((int)CLOSE));
	ClassDB::bind_method(D_METHOD("get_kind"), &XpCaptionButton::get_kind);
	ClassDB::bind_method(D_METHOD("set_kind", "value"), &XpCaptionButton::set_kind);
	ClassDB::bind_method(D_METHOD("get_active"), &XpCaptionButton::get_active);
	ClassDB::bind_method(D_METHOD("set_active", "value"), &XpCaptionButton::set_active);
	ClassDB::bind_method(D_METHOD("accessible_label"), &XpCaptionButton::accessible_label);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpCaptionButton::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpCaptionButton::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "kind"), "set_kind", "get_kind");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "active"), "set_active", "get_active");
	ADD_SIGNAL(MethodInfo("pressed"));
}

} // namespace godot
