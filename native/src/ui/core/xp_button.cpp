#include "ui/core/xp_button.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>

#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_gradients.h"

namespace godot {

XpButton::XpButton() {
	set_custom_minimum_size(Vector2(XpMetrics::BUTTON_WIDTH, XpMetrics::BUTTON_HEIGHT));
	set_focus_mode(Control::FOCUS_ALL);
	set_default_cursor_shape(Control::CURSOR_ARROW);
}

XpButton *XpButton::create(const String &p_button_label, bool p_button_default, double p_width) {
	XpButton *button = memnew(XpButton);
	button->set_label(p_button_label);
	button->is_default = p_button_default;
	button->set_custom_minimum_size(Vector2(p_width, XpMetrics::BUTTON_HEIGHT));
	return button;
}

void XpButton::set_label(const String &p_value) {
	label = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpButton::set_disabled(bool p_value) {
	disabled = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpButton::xp_theme_changed() {
	queue_redraw();
}

void XpButton::_accessibility_press(const Variant &p_data) {
	emit_signal("pressed");
}

Dictionary XpButton::accessibility_info() {
	Dictionary info;
	info["role"] = is_default ? "default_button" : "button";
	info["name"] = label;
	info["disabled"] = disabled;
	if (!disabled) {
		info["action"] = callable_mp(this, &XpButton::_accessibility_press);
	}
	return info;
}

void XpButton::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ACCESSIBILITY_UPDATE:
			XpAccessibility::apply(this, accessibility_info());
			break;
		case NOTIFICATION_ACCESSIBILITY_INVALIDATE:
			XpAccessibility::release(this);
			break;
		case NOTIFICATION_MOUSE_ENTER:
			_hovered = true;
			queue_redraw();
			break;
		case NOTIFICATION_MOUSE_EXIT:
			_hovered = false;
			_held = false;
			queue_redraw();
			break;
		case NOTIFICATION_FOCUS_ENTER:
		case NOTIFICATION_FOCUS_EXIT:
			queue_redraw();
			break;
		default:
			break;
	}
}

void XpButton::_gui_input(const Ref<InputEvent> &p_event) {
	if (disabled) {
		return;
	}
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventKey> key = p_event;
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
	} else if (key.is_valid() && key->is_pressed() && !key->is_echo()) {
		const Key keycode = key->get_keycode();
		if ((keycode == KEY_ENTER || keycode == KEY_KP_ENTER || keycode == KEY_SPACE) && !key->is_alt_pressed() && !key->is_ctrl_pressed()) {
			emit_signal("pressed");
			accept_event();
		}
	}
}

void XpButton::_draw() {
	const Rect2 rect = Rect2(Vector2(), get_size());
	const Array gradient = (_held && !disabled) ? XpGradients::button_pressed() : XpGradients::button_face();
	XpDraw::gradient_box(this, rect, 3, XpColors::button_border(), gradient);
	if (is_default) {
		_ring(rect.grow(-1.0), XpColors::button_default_ring(), 2);
	}
	if (_hovered && !disabled) {
		_ring(rect.grow(-2.0), XpColors::button_hover_ring(), 2);
	}
	if (has_focus()) {
		const Rect2 focus_box = rect.grow(-4.0);
		draw_rect(focus_box, XpColors::button_focus_ring(), false, 1.0);
	}
	const Color color = disabled ? XpColors::gray_text() : XpColors::text();
	XpDraw::text_in(this, rect, label, color, Ref<Font>(), 0, HORIZONTAL_ALIGNMENT_CENTER);
}

void XpButton::_ring(const Rect2 &p_rect, const Color &p_color, int p_radius) {
	Ref<StyleBoxFlat> ring;
	ring.instantiate();
	ring->set_draw_center(false);
	ring->set_border_color(p_color);
	ring->set_border_width_all(1);
	ring->set_corner_radius_all(p_radius);
	ring->set_anti_aliased(true);
	draw_style_box(ring, p_rect);
}

void XpButton::_bind_methods() {
	ClassDB::bind_static_method("XpButton", D_METHOD("create", "button_label", "button_default", "width"), &XpButton::create, DEFVAL(""), DEFVAL(false), DEFVAL(XpMetrics::BUTTON_WIDTH));
	ClassDB::bind_method(D_METHOD("get_label"), &XpButton::get_label);
	ClassDB::bind_method(D_METHOD("set_label", "value"), &XpButton::set_label);
	ClassDB::bind_method(D_METHOD("get_is_default"), &XpButton::get_is_default);
	ClassDB::bind_method(D_METHOD("set_is_default", "value"), &XpButton::set_is_default);
	ClassDB::bind_method(D_METHOD("get_disabled"), &XpButton::get_disabled);
	ClassDB::bind_method(D_METHOD("set_disabled", "value"), &XpButton::set_disabled);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpButton::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpButton::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "label"), "set_label", "get_label");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_default"), "set_is_default", "get_is_default");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "disabled"), "set_disabled", "get_disabled");
	ADD_SIGNAL(MethodInfo("pressed"));
}

} // namespace godot
