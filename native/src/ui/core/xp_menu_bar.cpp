#include "ui/core/xp_menu_bar.h"

#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/core/math.hpp>

#include "ui/core/menu_label.h"
#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_menu_layout.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

XpMenuBar::XpMenuBar() {
	set_custom_minimum_size(Vector2(0, XpMetrics::MENU_BAR_HEIGHT));
	set_size(Vector2(0, XpMetrics::MENU_BAR_HEIGHT));
	set_default_cursor_shape(Control::CURSOR_POINTING_HAND);
}

void XpMenuBar::set_open_index(int p_value) {
	open_index = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpMenuBar::set_show_mnemonics(bool p_value) {
	show_mnemonics = p_value;
	queue_redraw();
}

void XpMenuBar::set_menus(const TypedArray<XpMenu> &p_new_menus) {
	menus = p_new_menus;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpMenuBar::xp_theme_changed() {
	queue_redraw();
}

String XpMenuBar::_menu_label(int64_t p_index) const {
	const Ref<XpMenu> menu = menus[p_index];
	return menu->label;
}

Vector2 XpMenuBar::label_span(int p_index) const {
	double left = 0.0;
	for (int position = 0; position < p_index; position++) {
		left += XpMenuLayout::bar_label_width(_menu_label(position));
	}
	return Vector2(left, XpMenuLayout::bar_label_width(_menu_label(p_index)));
}

int XpMenuBar::_index_at(double p_x) const {
	double left = 0.0;
	for (int64_t index = 0; index < menus.size(); index++) {
		const double width = XpMenuLayout::bar_label_width(_menu_label(index));
		if (p_x >= left && p_x < left + width) {
			return (int)index;
		}
		left += width;
	}
	return -1;
}

void XpMenuBar::_accessibility_press(const Variant &p_data, int p_index) {
	emit_signal("pressed", p_index);
}

Dictionary XpMenuBar::accessibility_info() {
	TypedArray<Dictionary> rows;
	for (int64_t index = 0; index < menus.size(); index++) {
		const Vector2 span = label_span((int)index);
		Dictionary row;
		row["role"] = "menu_item";
		row["name"] = MenuLabel::parse(_menu_label(index))->text;
		row["expanded"] = index == open_index;
		row["rect"] = Rect2(span.x, 0, span.y, get_size().y);
		row["action"] = callable_mp(this, &XpMenuBar::_accessibility_press).bind((int)index);
		rows.push_back(row);
	}
	Dictionary info;
	info["role"] = "menu_bar";
	info["name"] = "Application";
	info["children"] = rows;
	return info;
}

void XpMenuBar::_notification(int p_what) {
	if (p_what == NOTIFICATION_MOUSE_EXIT) {
		_hover_index = -1;
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void XpMenuBar::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseMotion> motion = p_event;
	const Ref<InputEventMouseButton> mouse = p_event;
	if (motion.is_valid()) {
		const int index = _index_at(motion->get_position().x);
		if (index != _hover_index) {
			_hover_index = index;
			if (index >= 0) {
				emit_signal("hovered", index);
			}
		}
	} else if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT && mouse->is_pressed()) {
		const int index = _index_at(mouse->get_position().x);
		if (index >= 0) {
			emit_signal("pressed", index);
		}
		accept_event();
	}
}

void XpMenuBar::_draw() {
	const Vector2 size = get_size();
	draw_rect(Rect2(Vector2(), size), XpColors::face());
	double left = 0.0;
	for (int64_t index = 0; index < menus.size(); index++) {
		const double width = XpMenuLayout::bar_label_width(_menu_label(index));
		const bool is_open = index == open_index;
		if (is_open) {
			draw_rect(Rect2(left, 0, width, size.y), XpColors::highlight());
		}
		const Ref<MenuLabel> label = MenuLabel::parse(_menu_label(index));
		const Color color = is_open ? XpColors::highlight_text() : XpColors::text();
		const double height = XpFonts::ui()->get_height(XpFonts::ui_size());
		label->draw(this, Vector2(left + 5.5, Math::floor(((double)size.y - height) / 2.0)), color, show_mnemonics);
		left += width;
	}
}

void XpMenuBar::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_menus"), &XpMenuBar::get_menus);
	ClassDB::bind_method(D_METHOD("_set_menus_field", "value"), &XpMenuBar::_set_menus_field);
	ClassDB::bind_method(D_METHOD("get_open_index"), &XpMenuBar::get_open_index);
	ClassDB::bind_method(D_METHOD("set_open_index", "value"), &XpMenuBar::set_open_index);
	ClassDB::bind_method(D_METHOD("get_show_mnemonics"), &XpMenuBar::get_show_mnemonics);
	ClassDB::bind_method(D_METHOD("set_show_mnemonics", "value"), &XpMenuBar::set_show_mnemonics);
	ClassDB::bind_method(D_METHOD("set_menus", "new_menus"), &XpMenuBar::set_menus);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpMenuBar::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("label_span", "index"), &XpMenuBar::label_span);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpMenuBar::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "menus", PROPERTY_HINT_ARRAY_TYPE, "XpMenu"), "_set_menus_field", "get_menus");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "open_index"), "set_open_index", "get_open_index");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "show_mnemonics"), "set_show_mnemonics", "get_show_mnemonics");
	ADD_SIGNAL(MethodInfo("pressed", PropertyInfo(Variant::INT, "index")));
	ADD_SIGNAL(MethodInfo("hovered", PropertyInfo(Variant::INT, "index")));
}

} // namespace godot
