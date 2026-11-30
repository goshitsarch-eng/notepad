#include "ui/core/xp_caption.h"

#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/style_box_empty.hpp>
#include <godot_cpp/classes/text_server.hpp>

#include "ui/core/ui.h"
#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_icons.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_gradients.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

XpCaption::XpCaption() {
	set_custom_minimum_size(Vector2(0, XpMetrics::CAPTION_HEIGHT));
	set_size(Vector2(0, XpMetrics::CAPTION_HEIGHT));
	_icon = memnew(XpPlainControl);
	_icon->set_position(Vector2(6, 7));
	_icon->set_size(Vector2(16, 16));
	_icon->set_default_cursor_shape(Control::CURSOR_ARROW);
	_icon->set_drawer(callable_mp(this, &XpCaption::_draw_icon));
	Dictionary icon_info;
	icon_info["role"] = "button";
	icon_info["name"] = "Window menu";
	icon_info["action"] = callable_mp(this, &XpCaption::_on_window_menu_action);
	_icon->set_info(icon_info);
	_icon->connect("gui_input", callable_mp(this, &XpCaption::_on_icon_input));
	add_child(_icon);

	_title_label = memnew(Label);
	_title_label->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	_title_label->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
	_title_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
	Ref<StyleBoxEmpty> empty;
	empty.instantiate();
	_title_label->add_theme_stylebox_override("normal", empty);
	Ui::anchor(_title_label, Vector4(0, 0, 1, 1), Vector4(26, 0, -75, 0));
	add_child(_title_label);

	_minimize_button = XpCaptionButton::create(XpCaptionButton::MINIMIZE);
	_maximize_button = XpCaptionButton::create(XpCaptionButton::MAXIMIZE);
	_close_button = XpCaptionButton::create(XpCaptionButton::CLOSE);
	_minimize_button->connect("pressed", callable_mp(this, &XpCaption::_on_minimize_pressed));
	_maximize_button->connect("pressed", callable_mp(this, &XpCaption::_on_maximize_pressed));
	_close_button->connect("pressed", callable_mp(this, &XpCaption::_on_close_pressed));
	// The buttons stay 4px from the right edge, with 2px between them.
	Ui::anchor(_close_button, Vector4(1, 0, 1, 0), Vector4(-25, 4, -4, 25));
	Ui::anchor(_maximize_button, Vector4(1, 0, 1, 0), Vector4(-48, 4, -27, 25));
	Ui::anchor(_minimize_button, Vector4(1, 0, 1, 0), Vector4(-71, 4, -50, 25));
	add_child(_minimize_button);
	add_child(_maximize_button);
	add_child(_close_button);
	_apply_state();
}

void XpCaption::_draw_icon() {
	XpIcons::draw_notepad(_icon, Vector2(), 16.0);
}

void XpCaption::_on_window_menu_action(const Variant &p_data) {
	emit_signal("window_menu_requested");
}

void XpCaption::_on_minimize_pressed() {
	emit_signal("minimize_requested");
}

void XpCaption::_on_maximize_pressed() {
	emit_signal("toggle_maximize_requested");
}

void XpCaption::_on_close_pressed() {
	emit_signal("close_requested");
}

void XpCaption::set_title(const String &p_value) {
	title = p_value;
	if (_title_label != nullptr) {
		_title_label->set_text(p_value);
	}
	XpAccessibility::changed(this);
}

void XpCaption::set_active(bool p_value) {
	active = p_value;
	_apply_state();
}

void XpCaption::set_maximized(bool p_value) {
	maximized = p_value;
	_maximize_button->set_kind(p_value ? XpCaptionButton::RESTORE : XpCaptionButton::MAXIMIZE);
}

void XpCaption::xp_theme_changed() {
	_apply_state();
	queue_redraw();
}

Dictionary XpCaption::accessibility_info() {
	Dictionary info;
	info["role"] = "title_bar";
	info["name"] = title;
	return info;
}

void XpCaption::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void XpCaption::_apply_state() {
	if (_title_label == nullptr) {
		return;
	}
	_title_label->add_theme_font_override("font", XpFonts::title());
	_title_label->add_theme_font_size_override("font_size", XpFonts::title_size());
	_title_label->add_theme_color_override("font_color",
			active ? Color(1, 1, 1, 1) : XpColors::title_inactive_text());
	_title_label->add_theme_color_override("font_shadow_color",
			active ? XpColors::title_shadow() : Color(0, 0, 0, 0));
	_title_label->add_theme_constant_override("shadow_offset_x", 1);
	_title_label->add_theme_constant_override("shadow_offset_y", 1);
	for (XpCaptionButton *button : { _minimize_button, _maximize_button, _close_button }) {
		if (button != nullptr) {
			button->set_active(active);
		}
	}
	queue_redraw();
}

void XpCaption::_on_icon_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT && mouse->is_pressed()) {
		emit_signal("window_menu_requested");
		_icon->accept_event();
	}
}

void XpCaption::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventMouseMotion> motion = p_event;
	if (mouse.is_valid()) {
		if (mouse->get_button_index() == MOUSE_BUTTON_RIGHT && mouse->is_pressed()) {
			emit_signal("window_menu_requested");
			accept_event();
		} else if (mouse->get_button_index() == MOUSE_BUTTON_LEFT) {
			if (mouse->is_pressed()) {
				// Two quick presses are a double click. The engine counts them, so a drag
				// that starts on the first press cannot swallow the second.
				if (mouse->is_double_click()) {
					_pressed = false;
					emit_signal("toggle_maximize_requested");
				} else {
					_pressed = true;
					_dragging = false;
					_press_position = mouse->get_position();
				}
			} else {
				_pressed = false;
				_dragging = false;
			}
			accept_event();
		}
	} else if (motion.is_valid() && _pressed && !_dragging) {
		if ((double)motion->get_position().distance_to(_press_position) >= DRAG_SLOP) {
			_dragging = true;
			_pressed = false;
			emit_signal("drag_started");
			accept_event();
		}
	}
}

void XpCaption::_draw() {
	const Array gradient = active ? XpGradients::title_active() : XpGradients::title_inactive();
	XpGradients::fill_vertical(this, Rect2(Vector2(), get_size()), gradient);
}

void XpCaption::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_title"), &XpCaption::get_title);
	ClassDB::bind_method(D_METHOD("set_title", "value"), &XpCaption::set_title);
	ClassDB::bind_method(D_METHOD("get_active"), &XpCaption::get_active);
	ClassDB::bind_method(D_METHOD("set_active", "value"), &XpCaption::set_active);
	ClassDB::bind_method(D_METHOD("get_maximized"), &XpCaption::get_maximized);
	ClassDB::bind_method(D_METHOD("set_maximized", "value"), &XpCaption::set_maximized);
	ClassDB::bind_method(D_METHOD("minimize_button"), &XpCaption::minimize_button);
	ClassDB::bind_method(D_METHOD("maximize_button"), &XpCaption::maximize_button);
	ClassDB::bind_method(D_METHOD("close_button"), &XpCaption::close_button);
	ClassDB::bind_method(D_METHOD("icon_control"), &XpCaption::icon_control);
	ClassDB::bind_method(D_METHOD("title_label"), &XpCaption::title_label);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpCaption::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpCaption::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "title"), "set_title", "get_title");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "active"), "set_active", "get_active");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "maximized"), "set_maximized", "get_maximized");
	ADD_SIGNAL(MethodInfo("drag_started"));
	ADD_SIGNAL(MethodInfo("toggle_maximize_requested"));
	ADD_SIGNAL(MethodInfo("minimize_requested"));
	ADD_SIGNAL(MethodInfo("close_requested"));
	// A click on the icon, or a right click on the bar.
	ADD_SIGNAL(MethodInfo("window_menu_requested"));
}

} // namespace godot
