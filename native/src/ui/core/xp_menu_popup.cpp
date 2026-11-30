#include "ui/core/xp_menu_popup.h"

#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

#include "ui/core/menu_label.h"
#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/core/xp_menu_layout.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

XpMenuPopup::XpMenuPopup() {
	set_items(TypedArray<XpMenuItem>());
	set_mouse_filter(Control::MOUSE_FILTER_STOP);
}

XpMenuPopup *XpMenuPopup::create(const TypedArray<XpMenuItem> &p_menu_items) {
	XpMenuPopup *popup = memnew(XpMenuPopup);
	popup->set_items(p_menu_items);
	return popup;
}

void XpMenuPopup::set_highlight(int p_value) {
	highlight = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpMenuPopup::set_show_mnemonics(bool p_value) {
	show_mnemonics = p_value;
	queue_redraw();
}

void XpMenuPopup::set_items(const TypedArray<XpMenuItem> &p_menu_items) {
	items = p_menu_items;
	set_size(Vector2(XpMenuLayout::popup_width(items), XpMenuLayout::popup_height(items)));
	set_custom_minimum_size(get_size());
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpMenuPopup::xp_theme_changed() {
	queue_redraw();
}

void XpMenuPopup::_accessibility_activate(const Variant &p_data, int p_index) {
	emit_signal("activated", p_index);
}

Dictionary XpMenuPopup::accessibility_info() {
	TypedArray<Dictionary> rows;
	double top = 3.0;
	const Vector2 size = get_size();
	for (int64_t index = 0; index < items.size(); index++) {
		const Ref<XpMenuItem> item = _item(index);
		if (item->is_separator) {
			top += XpMenuLayout::SEPARATOR_HEIGHT;
			continue;
		}
		Dictionary row;
		row["role"] = item->checkable ? "menu_item_check" : "menu_item";
		row["name"] = MenuLabel::parse(item->label)->text;
		row["shortcut"] = item->shortcut;
		row["disabled"] = !item->enabled;
		row["selected"] = index == highlight;
		row["rect"] = Rect2(1, top, (double)size.x - 2, XpMetrics::MENU_ROW_HEIGHT);
		if (item->checkable) {
			row["checked"] = item->checked;
		}
		if (item->enabled) {
			row["action"] = callable_mp(this, &XpMenuPopup::_accessibility_activate).bind((int)index);
		}
		rows.push_back(row);
		top += XpMetrics::MENU_ROW_HEIGHT;
	}
	Dictionary info;
	info["role"] = "menu";
	info["name"] = "Menu";
	info["children"] = rows;
	return info;
}

void XpMenuPopup::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

int XpMenuPopup::_row_at(double p_y) const {
	double top = 3.0;
	for (int64_t index = 0; index < items.size(); index++) {
		const bool separator = _item(index)->is_separator;
		const double height = separator ? XpMenuLayout::SEPARATOR_HEIGHT : XpMetrics::MENU_ROW_HEIGHT;
		if (p_y >= top && p_y < top + height) {
			return separator ? -1 : (int)index;
		}
		top += height;
	}
	return -1;
}

void XpMenuPopup::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseMotion> motion = p_event;
	const Ref<InputEventMouseButton> mouse = p_event;
	if (motion.is_valid()) {
		const int index = _row_at(motion->get_position().y);
		if (index >= 0 && _item(index)->enabled && index != highlight) {
			set_highlight(index);
			emit_signal("highlighted", index);
		}
	} else if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT) {
		const int index = _row_at(mouse->get_position().y);
		// A row is chosen when the button is let go over it, as in XP.
		if (!mouse->is_pressed() && index >= 0 && _item(index)->enabled) {
			emit_signal("activated", index);
		}
		accept_event();
	}
}

void XpMenuPopup::_draw() {
	const Vector2 size = get_size();
	// The shadow, soft and offset to the lower right.
	for (int spread = 0; spread < 3; spread++) {
		draw_rect(Rect2(2 + spread * 0.5, 2 + spread * 0.5, size.x, size.y).grow(0.0),
				Color(0, 0, 0, (double)XpColors::menu_shadow().a / 3.0));
	}
	draw_rect(Rect2(Vector2(), size), XpColors::paper());
	XpDraw::border(this, Rect2(Vector2(), size), XpColors::menu_border());
	double top = 3.0;
	for (int64_t index = 0; index < items.size(); index++) {
		const Ref<XpMenuItem> item = _item(index);
		if (item->is_separator) {
			const double y = top + 2.0;
			draw_rect(Rect2(3, y, (double)size.x - 6, 1), XpColors::rule_dark());
			draw_rect(Rect2(3, y + 1, (double)size.x - 6, 1), XpColors::rule_light());
			top += XpMenuLayout::SEPARATOR_HEIGHT;
			continue;
		}
		const bool active = highlight == index && item->enabled;
		const Color color = !item->enabled ? XpColors::gray_text() : (active ? XpColors::highlight_text() : XpColors::text());
		const Rect2 row = Rect2(1, top, (double)size.x - 2, XpMetrics::MENU_ROW_HEIGHT);
		if (active) {
			draw_rect(row, XpColors::highlight());
		}
		if (item->checked) {
			const Vector2 origin = Vector2(1 + 7, top + 6);
			PackedVector2Array tick;
			tick.push_back(origin + Vector2(1, 4.5));
			tick.push_back(origin + Vector2(3.5, 7));
			tick.push_back(origin + Vector2(8, 1.5));
			draw_polyline(tick, color, 1.6, true);
		}
		const Ref<MenuLabel> label = MenuLabel::parse(item->label);
		const double height = XpFonts::ui()->get_height(XpFonts::ui_size());
		label->draw(this, Vector2(1 + 22, top + Math::floor((XpMetrics::MENU_ROW_HEIGHT - height) / 2.0)),
				color, show_mnemonics);
		if (!item->shortcut.is_empty()) {
			XpDraw::text_in(this, Rect2(1, top, (double)size.x - 2 - 20, XpMetrics::MENU_ROW_HEIGHT),
					item->shortcut, color, Ref<Font>(), 0, HORIZONTAL_ALIGNMENT_RIGHT);
		}
		top += XpMetrics::MENU_ROW_HEIGHT;
	}
}

void XpMenuPopup::_bind_methods() {
	ClassDB::bind_static_method("XpMenuPopup", D_METHOD("create", "menu_items"), &XpMenuPopup::create, DEFVAL(TypedArray<XpMenuItem>()));
	ClassDB::bind_method(D_METHOD("get_items"), &XpMenuPopup::get_items);
	ClassDB::bind_method(D_METHOD("_set_items_field", "value"), &XpMenuPopup::_set_items_field);
	ClassDB::bind_method(D_METHOD("get_highlight"), &XpMenuPopup::get_highlight);
	ClassDB::bind_method(D_METHOD("set_highlight", "value"), &XpMenuPopup::set_highlight);
	ClassDB::bind_method(D_METHOD("get_show_mnemonics"), &XpMenuPopup::get_show_mnemonics);
	ClassDB::bind_method(D_METHOD("set_show_mnemonics", "value"), &XpMenuPopup::set_show_mnemonics);
	ClassDB::bind_method(D_METHOD("set_items", "menu_items"), &XpMenuPopup::set_items);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpMenuPopup::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpMenuPopup::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "items", PROPERTY_HINT_ARRAY_TYPE, "XpMenuItem"), "_set_items_field", "get_items");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "highlight"), "set_highlight", "get_highlight");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "show_mnemonics"), "set_show_mnemonics", "get_show_mnemonics");
	ADD_SIGNAL(MethodInfo("highlighted", PropertyInfo(Variant::INT, "index")));
	ADD_SIGNAL(MethodInfo("activated", PropertyInfo(Variant::INT, "index")));
}

} // namespace godot
