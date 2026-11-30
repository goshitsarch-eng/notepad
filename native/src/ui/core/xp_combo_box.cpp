#include "ui/core/xp_combo_box.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

// ---- XpComboBox ----

XpComboBox::XpComboBox() {
	set_custom_minimum_size(Vector2(0.0, XpMetrics::FIELD_HEIGHT));
	set_focus_mode(Control::FOCUS_ALL);
	set_default_cursor_shape(Control::CURSOR_ARROW);
}

XpComboBox *XpComboBox::create(const PackedStringArray &p_options, double p_box_width) {
	XpComboBox *box = memnew(XpComboBox);
	box->labels = p_options;
	box->set_custom_minimum_size(Vector2(p_box_width, XpMetrics::FIELD_HEIGHT));
	return box;
}

void XpComboBox::set_selected(int p_value) {
	selected = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpComboBox::set_enabled(bool p_value) {
	enabled = p_value;
	set_focus_mode(enabled ? Control::FOCUS_ALL : Control::FOCUS_NONE);
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpComboBox::xp_theme_changed() {
	queue_redraw();
}

void XpComboBox::_accessibility_toggle(const Variant &p_data) {
	toggle();
}

Dictionary XpComboBox::accessibility_info() {
	const String shown = (selected >= 0 && selected < labels.size()) ? labels[selected] : String();
	Dictionary info;
	info["role"] = "button";
	info["name"] = accessible_name;
	info["value"] = shown;
	info["disabled"] = !enabled;
	info["expanded"] = is_open();
	if (enabled) {
		info["action"] = callable_mp(this, &XpComboBox::_accessibility_toggle);
	}
	return info;
}

void XpComboBox::_notification(int p_what) {
	if (p_what == NOTIFICATION_FOCUS_ENTER || p_what == NOTIFICATION_FOCUS_EXIT) {
		queue_redraw();
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

Control *XpComboBox::_popup_control() const {
	if (_popup.is_null()) {
		return nullptr;
	}
	return Object::cast_to<Control>(ObjectDB::get_instance(_popup));
}

bool XpComboBox::is_open() const {
	return _popup_control() != nullptr;
}

void XpComboBox::close_list(bool p_restore_focus) {
	Control *popup = _popup_control();
	const bool was_open = popup != nullptr;
	const bool had_popup_focus = was_open && popup->has_focus();
	if (was_open) {
		popup->queue_free();
	}
	_popup = ObjectID();
	if (was_open && p_restore_focus && enabled && is_inside_tree()) {
		Viewport *viewport = get_viewport();
		Control *owner = viewport != nullptr ? viewport->gui_get_focus_owner() : nullptr;
		// GDScript compared the focus owner with the popup it had just cleared, that is
		// with null.
		if (had_popup_focus || owner == nullptr) {
			grab_focus();
		}
	}
}

void XpComboBox::_exit_tree() {
	close_list(false);
}

void XpComboBox::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventKey> key = p_event;
	if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT && mouse->is_pressed()) {
		if (enabled) {
			grab_focus();
			toggle();
		}
		accept_event();
	} else if (key.is_valid() && key->is_pressed() && enabled) {
		const Key keycode = key->get_keycode();
		if ((keycode == KEY_DOWN && key->is_alt_pressed()) || keycode == KEY_F4 || keycode == KEY_SPACE) {
			toggle();
			accept_event();
			return;
		}
		if (labels.is_empty()) {
			return;
		}
		int target = selected;
		switch (keycode) {
			case KEY_DOWN:
			case KEY_RIGHT:
				target = Math::min(selected + 1, (int)labels.size() - 1);
				break;
			case KEY_UP:
			case KEY_LEFT:
				target = Math::max(selected - 1, 0);
				break;
			case KEY_HOME:
				target = 0;
				break;
			case KEY_END:
				target = (int)labels.size() - 1;
				break;
			default:
				return;
		}
		if (target != selected) {
			set_selected(target);
			emit_signal("changed", target);
		}
		accept_event();
	}
}

void XpComboBox::toggle() {
	if (is_open()) {
		close_list();
		return;
	}
	if (labels.is_empty()) {
		return;
	}
	const double below = get_global_rect().get_end().y;
	const double room = (double)get_viewport()->get_visible_rect().size.y - below;
	const double list_height = (double)(labels.size() * ROW_HEIGHT) + 2.0;
	XpComboPopup *popup = XpComboPopup::create(this, room < list_height);
	_popup = popup->get_instance_id();
	get_tree()->get_root()->add_child(popup);
}

void XpComboBox::_choose(int p_index) {
	close_list();
	set_selected(p_index);
	emit_signal("changed", p_index);
}

void XpComboBox::_draw() {
	const Vector2 size = get_size();
	const Rect2 rect = Rect2(Vector2(), size);
	draw_rect(rect, enabled ? XpColors::paper() : XpColors::face());
	XpDraw::border(this, rect, (has_focus() && enabled) ? XpColors::text() : XpColors::edit_border());
	String shown;
	if (selected >= 0 && selected < labels.size()) {
		shown = labels[selected];
	} else {
		shown = !labels.is_empty() ? labels[0] : String();
	}
	const bool focused = has_focus() && enabled && !is_open() && XpDraw::get_keyboard_active();
	if (focused) {
		draw_rect(Rect2(2, 2, Math::max(0.0, (double)size.x - 20), Math::max(0.0, (double)size.y - 4)), XpColors::highlight());
	}
	const Color color = focused ? XpColors::highlight_text() : (enabled ? XpColors::text() : XpColors::gray_text());
	XpDraw::text_in(this, Rect2(3, 0, (double)size.x - 23, size.y), shown, color);
	const Color arrow_color = enabled ? XpColors::text() : XpColors::gray_text();
	PackedVector2Array arrow;
	arrow.push_back(Vector2((double)size.x - 6 - 7, 8));
	arrow.push_back(Vector2((double)size.x - 6, 8));
	arrow.push_back(Vector2((double)size.x - 6 - 3.5, 12));
	draw_colored_polygon(arrow, arrow_color);
}

void XpComboBox::_bind_methods() {
	ClassDB::bind_static_method("XpComboBox", D_METHOD("create", "options", "box_width"), &XpComboBox::create, DEFVAL(PackedStringArray()), DEFVAL(0.0));
	ClassDB::bind_method(D_METHOD("get_labels"), &XpComboBox::get_labels);
	ClassDB::bind_method(D_METHOD("set_labels", "value"), &XpComboBox::set_labels);
	ClassDB::bind_method(D_METHOD("get_selected"), &XpComboBox::get_selected);
	ClassDB::bind_method(D_METHOD("set_selected", "value"), &XpComboBox::set_selected);
	ClassDB::bind_method(D_METHOD("get_enabled"), &XpComboBox::get_enabled);
	ClassDB::bind_method(D_METHOD("set_enabled", "value"), &XpComboBox::set_enabled);
	ClassDB::bind_method(D_METHOD("get_accessible_name"), &XpComboBox::get_accessible_name);
	ClassDB::bind_method(D_METHOD("set_accessible_name", "value"), &XpComboBox::set_accessible_name);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpComboBox::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpComboBox::accessibility_info);
	ClassDB::bind_method(D_METHOD("is_open"), &XpComboBox::is_open);
	ClassDB::bind_method(D_METHOD("close_list", "restore_focus"), &XpComboBox::close_list, DEFVAL(true));
	ClassDB::bind_method(D_METHOD("toggle"), &XpComboBox::toggle);
	ClassDB::bind_method(D_METHOD("_choose", "index"), &XpComboBox::_choose);
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "labels"), "set_labels", "get_labels");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "selected"), "set_selected", "get_selected");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "enabled"), "set_enabled", "get_enabled");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "accessible_name"), "set_accessible_name", "get_accessible_name");
	ADD_SIGNAL(MethodInfo("changed", PropertyInfo(Variant::INT, "index")));
}

// ---- XpComboPopup ----

XpComboPopup::XpComboPopup() {
	set_focus_mode(Control::FOCUS_ALL);
	set_mouse_filter(Control::MOUSE_FILTER_STOP);
	set_anchors_preset(Control::PRESET_FULL_RECT);
}

XpComboPopup *XpComboPopup::create(XpComboBox *p_combo, bool p_upward) {
	XpComboPopup *popup = memnew(XpComboPopup);
	popup->_combo = p_combo->get_instance_id();
	popup->_upward = p_upward;
	popup->_highlighted = Math::clamp(p_combo->get_selected(), 0, Math::max(0, (int)p_combo->get_labels().size() - 1));
	return popup;
}

XpComboBox *XpComboPopup::_combo_box() const {
	if (_combo.is_null()) {
		return nullptr;
	}
	return Object::cast_to<XpComboBox>(ObjectDB::get_instance(_combo));
}

void XpComboPopup::_ready() {
	// The screen leaves Escape to an open list, so it closes the list and not the dialog.
	add_to_group("xp_open_list");
	grab_focus();
}

Rect2 XpComboPopup::_list_rect() const {
	XpComboBox *combo = _combo_box();
	ERR_FAIL_NULL_V(combo, Rect2());
	const Rect2 box = combo->get_global_rect();
	const double height = (double)(combo->get_labels().size() * XpComboBox::ROW_HEIGHT) + 2.0;
	const double top = _upward ? (double)box.position.y - height : (double)box.get_end().y;
	return Rect2(box.position.x, top, box.size.x, height);
}

void XpComboPopup::_gui_input(const Ref<InputEvent> &p_event) {
	XpComboBox *combo = _combo_box();
	ERR_FAIL_NULL(combo);
	const int count = (int)combo->get_labels().size();
	const Ref<InputEventMouseMotion> motion = p_event;
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventKey> key = p_event;
	if (motion.is_valid()) {
		const Rect2 list = _list_rect();
		if (list.has_point(motion->get_position())) {
			const int row = (int)(((double)motion->get_position().y - (double)list.position.y - 1.0) / XpComboBox::ROW_HEIGHT);
			if (row >= 0 && row < count && row != _highlighted) {
				_highlighted = row;
				queue_redraw();
			}
		}
	} else if (mouse.is_valid() && mouse->is_pressed() && mouse->get_button_index() == MOUSE_BUTTON_LEFT) {
		const Rect2 list = _list_rect();
		if (list.has_point(mouse->get_position())) {
			const int row = (int)(((double)mouse->get_position().y - (double)list.position.y - 1.0) / XpComboBox::ROW_HEIGHT);
			if (row >= 0 && row < count) {
				combo->_choose(row);
			}
		} else {
			combo->close_list();
		}
		accept_event();
	} else if (key.is_valid() && key->is_pressed()) {
		switch (key->get_keycode()) {
			case KEY_ESCAPE:
			case KEY_F4:
				combo->close_list();
				accept_event();
				break;
			case KEY_UP:
				if (key->is_alt_pressed()) {
					combo->close_list();
				} else if (count > 0) {
					_highlighted = Math::max(_highlighted - 1, 0);
					queue_redraw();
				}
				accept_event();
				break;
			case KEY_DOWN:
				if (count > 0) {
					_highlighted = Math::min(_highlighted + 1, count - 1);
					queue_redraw();
				}
				accept_event();
				break;
			case KEY_HOME:
				if (count > 0) {
					_highlighted = 0;
					queue_redraw();
				}
				accept_event();
				break;
			case KEY_END:
				if (count > 0) {
					_highlighted = count - 1;
					queue_redraw();
				}
				accept_event();
				break;
			case KEY_ENTER:
			case KEY_KP_ENTER:
			case KEY_SPACE:
				if (_highlighted >= 0 && _highlighted < count) {
					combo->_choose(_highlighted);
				} else {
					combo->close_list();
				}
				accept_event();
				break;
			default:
				break;
		}
	}
}

void XpComboPopup::_draw() {
	XpComboBox *combo = _combo_box();
	ERR_FAIL_NULL(combo);
	const PackedStringArray labels = combo->get_labels();
	const Rect2 list = _list_rect();
	draw_rect(list, XpColors::paper());
	XpDraw::border(this, list, XpColors::edit_border());
	for (int64_t index = 0; index < labels.size(); index++) {
		const Rect2 row = Rect2((double)list.position.x + 1, (double)list.position.y + 1 + index * XpComboBox::ROW_HEIGHT,
				(double)list.size.x - 2, XpComboBox::ROW_HEIGHT);
		const bool chosen = index == _highlighted;
		if (chosen) {
			draw_rect(row, XpColors::highlight());
		}
		XpDraw::text_in(this, Rect2((double)row.position.x + 3, row.position.y, (double)row.size.x - 3, row.size.y),
				labels[index], chosen ? XpColors::highlight_text() : XpColors::text());
	}
}

void XpComboPopup::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_list_rect"), &XpComboPopup::_list_rect);
}

} // namespace godot
