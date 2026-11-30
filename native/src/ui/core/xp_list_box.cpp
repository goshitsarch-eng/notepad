#include "ui/core/xp_list_box.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/ui.h"
#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_metrics.h"
#include "ui/theme/xp_theme.h"

namespace godot {

XpListBox::XpListBox() {
	_scroll = memnew(VScrollBar);
	set_custom_minimum_size(Vector2(0, 150.0));
	set_focus_mode(Control::FOCUS_ALL);
	set_clip_contents(true);
	_scroll->set_theme(XpTheme::shared());
	_scroll->set_step(1.0);
	_scroll->set_visible(false);
	_scroll->connect("value_changed", callable_mp(this, &XpListBox::_on_scroll_changed));
	Ui::anchor(_scroll, Vector4(1, 0, 1, 1), Vector4(-1.0 - XpMetrics::SCROLLBAR, 1, -1, -1));
	add_child(_scroll);
}

XpListBox *XpListBox::create(const PackedStringArray &p_rows, double p_box_height) {
	XpListBox *box = memnew(XpListBox);
	box->labels = p_rows;
	box->set_custom_minimum_size(Vector2(0, p_box_height));
	return box;
}

void XpListBox::_on_scroll_changed(double p_value) {
	queue_redraw();
}

void XpListBox::set_selected(int p_value) {
	selected = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpListBox::xp_theme_changed() {
	queue_redraw();
}

void XpListBox::set_rows(const PackedStringArray &p_rows) {
	labels = p_rows;
	queue_redraw();
	XpAccessibility::changed(this);
}

void XpListBox::center_selection() {
	_center_pending = true;
	queue_redraw();
}

int XpListBox::_visible_rows() const {
	return Math::max(1, (int)Math::floor(((double)get_size().y - 2.0) / ROW_HEIGHT));
}

bool XpListBox::_overflows() const {
	return (double)(labels.size() * ROW_HEIGHT) > (double)get_size().y - 4.0;
}

void XpListBox::_sync_scroll() {
	_scroll->set_visible(_overflows());
	_scroll->set_min(0);
	_scroll->set_max(labels.size());
	_scroll->set_page(_visible_rows());
	if (_center_pending) {
		_center_pending = false;
		if (selected >= 0) {
			_scroll->set_value(Math::max(0.0, (double)selected - (double)(_visible_rows() - 1) / 2.0));
		}
	}
}

void XpListBox::_accessibility_choose(const Variant &p_data, int p_index) {
	_choose(p_index);
}

Dictionary XpListBox::accessibility_info() {
	TypedArray<Dictionary> rows;
	const int top = (int)_scroll->get_value();
	const Vector2 size = get_size();
	for (int64_t index = 0; index < labels.size(); index++) {
		Dictionary row;
		row["role"] = "list_option";
		row["name"] = labels[index];
		row["selected"] = index == selected;
		row["rect"] = Rect2(1, 1.0 + (double)((index - top) * ROW_HEIGHT), (double)size.x - 2, ROW_HEIGHT);
		row["action"] = callable_mp(this, &XpListBox::_accessibility_choose).bind((int)index);
		rows.push_back(row);
	}
	Dictionary info;
	info["role"] = "list";
	info["name"] = accessible_name;
	info["children"] = rows;
	return info;
}

void XpListBox::_notification(int p_what) {
	if (p_what == NOTIFICATION_FOCUS_ENTER || p_what == NOTIFICATION_FOCUS_EXIT) {
		queue_redraw();
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

int XpListBox::_row_at(double p_position_y) const {
	const int row = (int)((p_position_y - 1.0) / ROW_HEIGHT) + (int)_scroll->get_value();
	return (row >= 0 && row < labels.size()) ? row : -1;
}

void XpListBox::_choose(int p_index) {
	set_selected(p_index);
	emit_signal("changed", p_index);
	_keep_visible(p_index);
}

void XpListBox::_keep_visible(int p_index) {
	const int rows = _visible_rows();
	if ((double)p_index < _scroll->get_value()) {
		_scroll->set_value(p_index);
	} else if ((double)p_index >= _scroll->get_value() + rows) {
		_scroll->set_value(p_index - rows + 1);
	}
}

void XpListBox::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventKey> key = p_event;
	if (mouse.is_valid()) {
		if (mouse->get_button_index() == MOUSE_BUTTON_LEFT && mouse->is_pressed()) {
			grab_focus();
			const int row = _row_at(mouse->get_position().y);
			if (row >= 0) {
				// Selected on press, so a single click does not wait out the double click.
				_choose(row);
				if (mouse->is_double_click()) {
					emit_signal("activated", row);
				}
			}
			accept_event();
		} else if (mouse->get_button_index() == MOUSE_BUTTON_WHEEL_UP && mouse->is_pressed()) {
			_scroll->set_value(_scroll->get_value() - 3);
			accept_event();
		} else if (mouse->get_button_index() == MOUSE_BUTTON_WHEEL_DOWN && mouse->is_pressed()) {
			_scroll->set_value(_scroll->get_value() + 3);
			accept_event();
		}
	} else if (key.is_valid() && key->is_pressed()) {
		const int last = (int)labels.size() - 1;
		if (last < 0) {
			return;
		}
		const int current = Math::max(selected, 0);
		int target = -1;
		switch (key->get_keycode()) {
			case KEY_DOWN:
				target = Math::min(current + 1, last);
				break;
			case KEY_UP:
				target = Math::max(current - 1, 0);
				break;
			case KEY_HOME:
				target = 0;
				break;
			case KEY_END:
				target = last;
				break;
			default:
				return;
		}
		if (target != selected) {
			_choose(target);
		}
		accept_event();
	}
}

void XpListBox::_draw() {
	_sync_scroll();
	const Vector2 size = get_size();
	draw_rect(Rect2(Vector2(), size), XpColors::paper());
	// A dark border shows where the keyboard is.
	XpDraw::border(this, Rect2(Vector2(), size), has_focus() ? XpColors::text() : XpColors::edit_border());
	const int top = (int)_scroll->get_value();
	const double rows_width = (double)size.x - 2.0 - (_scroll->is_visible() ? XpMetrics::SCROLLBAR : 0.0);
	const int visible = _visible_rows() + 1;
	for (int offset = 0; offset < visible; offset++) {
		const int index = top + offset;
		if (index >= labels.size()) {
			break;
		}
		const double y = 1.0 + (double)(offset * ROW_HEIGHT);
		const bool is_selected = index == selected;
		if (is_selected) {
			draw_rect(Rect2(1, y, rows_width, ROW_HEIGHT), XpColors::highlight());
		}
		XpDraw::text_in(this, Rect2(4, y, rows_width - 3, ROW_HEIGHT), labels[index],
				is_selected ? XpColors::highlight_text() : XpColors::text());
	}
}

void XpListBox::_bind_methods() {
	ClassDB::bind_integer_constant(get_class_static(), "", "ROW_HEIGHT", ROW_HEIGHT);
	ClassDB::bind_static_method("XpListBox", D_METHOD("create", "rows", "box_height"), &XpListBox::create, DEFVAL(PackedStringArray()), DEFVAL(150.0));
	ClassDB::bind_method(D_METHOD("get_labels"), &XpListBox::get_labels);
	ClassDB::bind_method(D_METHOD("set_labels", "value"), &XpListBox::set_labels);
	ClassDB::bind_method(D_METHOD("get_selected"), &XpListBox::get_selected);
	ClassDB::bind_method(D_METHOD("set_selected", "value"), &XpListBox::set_selected);
	ClassDB::bind_method(D_METHOD("get_accessible_name"), &XpListBox::get_accessible_name);
	ClassDB::bind_method(D_METHOD("set_accessible_name", "value"), &XpListBox::set_accessible_name);
	ClassDB::bind_method(D_METHOD("_get_scroll"), &XpListBox::_get_scroll);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpListBox::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("set_rows", "rows"), &XpListBox::set_rows);
	ClassDB::bind_method(D_METHOD("center_selection"), &XpListBox::center_selection);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpListBox::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "labels"), "set_labels", "get_labels");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "selected"), "set_selected", "get_selected");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "accessible_name"), "set_accessible_name", "get_accessible_name");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "_scroll", PROPERTY_HINT_NODE_TYPE, "VScrollBar", PROPERTY_USAGE_NONE), "", "_get_scroll");
	// The user chose the row at index, by click or key.
	ADD_SIGNAL(MethodInfo("changed", PropertyInfo(Variant::INT, "index")));
	// A double click, which in XP accepts the dialog.
	ADD_SIGNAL(MethodInfo("activated", PropertyInfo(Variant::INT, "index")));
}

} // namespace godot
