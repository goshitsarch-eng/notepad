#include "ui/core/xp_status_bar.h"

#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/core/math.hpp>

#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/core/xp_icons.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

XpStatusBar::XpStatusBar() {
	set_custom_minimum_size(Vector2(0, XpMetrics::STATUS_BAR_HEIGHT));
	set_size(Vector2(0, XpMetrics::STATUS_BAR_HEIGHT));
}

void XpStatusBar::set_text(const String &p_value) {
	text = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

Dictionary XpStatusBar::accessibility_info() {
	Dictionary info;
	info["role"] = "text";
	info["name"] = text;
	return info;
}

void XpStatusBar::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void XpStatusBar::xp_theme_changed() {
	queue_redraw();
}

Rect2 XpStatusBar::_grip_rect() const {
	const Vector2 size = get_size();
	return Rect2((double)size.x - 13.0, (double)size.y - 13.0, 13.0, 13.0);
}

void XpStatusBar::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventMouseMotion> motion = p_event;
	if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT) {
		_grip_pressed = mouse->is_pressed() && _grip_rect().has_point(mouse->get_position());
		if (_grip_pressed) {
			emit_signal("resize_requested");
			_grip_pressed = false;
		}
		accept_event();
	} else if (motion.is_valid()) {
		set_default_cursor_shape(_grip_rect().has_point(motion->get_position()) ? Control::CURSOR_FDIAGSIZE : Control::CURSOR_ARROW);
	}
}

void XpStatusBar::_draw() {
	const Vector2 size = get_size();
	draw_rect(Rect2(Vector2(), size), XpColors::face());
	const double field_width = Math::max(110.0, XpDraw::text_width(text) + 8.0 + 2.0);
	const Rect2 field = Rect2(2, 1, field_width, 17);
	const Vector2 end = field.get_end();
	draw_rect(Rect2(field.position.x, field.position.y, field.size.x, 1), XpColors::rule_dark());
	draw_rect(Rect2(field.position.x, field.position.y, 1, field.size.y), XpColors::rule_dark());
	draw_rect(Rect2(field.position.x, (double)end.y - 1, field.size.x, 1), XpColors::rule_light());
	draw_rect(Rect2((double)end.x - 1, field.position.y, 1, field.size.y), XpColors::rule_light());
	XpDraw::text_in(this, Rect2((double)field.position.x + 5, field.position.y, (double)field.size.x - 5, field.size.y),
			text, XpColors::text());
	XpIcons::draw_size_grip(this, _grip_rect().position);
}

void XpStatusBar::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_text"), &XpStatusBar::get_text);
	ClassDB::bind_method(D_METHOD("set_text", "value"), &XpStatusBar::set_text);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpStatusBar::accessibility_info);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpStatusBar::xp_theme_changed);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "text"), "set_text", "get_text");
	// The size grip was dragged, which starts a window resize.
	ADD_SIGNAL(MethodInfo("resize_requested"));
}

} // namespace godot
