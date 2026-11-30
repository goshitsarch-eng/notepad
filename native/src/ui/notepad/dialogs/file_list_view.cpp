#include "ui/notepad/dialogs/file_list_view.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "domain/time_date.h"
#include "ui/core/ui.h"
#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/core/xp_icons.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_metrics.h"
#include "ui/theme/xp_theme.h"

namespace godot {

FileListView::FileListView() {
	_scroll = memnew(VScrollBar);
	set_custom_minimum_size(Vector2(0, _list_height + HEADER_HEIGHT));
	set_focus_mode(Control::FOCUS_ALL);
	set_clip_contents(true);
	_scroll->set_theme(XpTheme::shared());
	_scroll->set_step(1.0);
	_scroll->set_visible(false);
	_scroll->connect("value_changed", callable_mp(this, &FileListView::_on_scroll_changed));
	Ui::anchor(_scroll, Vector4(1, 0, 1, 1),
			Vector4(-1.0 - XpMetrics::SCROLLBAR, HEADER_HEIGHT + 1.0, -1, -1));
	add_child(_scroll);
}

FileListView *FileListView::create(double p_list_height) {
	FileListView *view = memnew(FileListView);
	view->_list_height = p_list_height;
	view->set_custom_minimum_size(Vector2(0, p_list_height + HEADER_HEIGHT));
	return view;
}

void FileListView::_on_scroll_changed(double p_value) {
	queue_redraw();
}

void FileListView::set_selected(int p_value) {
	selected = p_value;
	queue_redraw();
	XpAccessibility::changed(this);
}

void FileListView::set_problem(const String &p_value) {
	problem = p_value;
	queue_redraw();
}

void FileListView::xp_theme_changed() {
	queue_redraw();
}

void FileListView::_accessibility_select(const Variant &p_data, int p_index) {
	emit_signal("row_selected", p_index);
}

Dictionary FileListView::accessibility_info() {
	TypedArray<Dictionary> rows;
	const int top = (int)_scroll->get_value();
	const Vector2 size = get_size();
	for (int64_t index = 0; index < entries.size(); index++) {
		const Ref<DirectoryEntry> entry = entries[index];
		const String detail = entry->is_directory ? type_of(entry) : type_of(entry) + ", " + size_of(entry);
		Dictionary row;
		row["role"] = "list_option";
		row["name"] = entry->name;
		row["value"] = detail;
		row["selected"] = index == selected;
		row["rect"] = Rect2(1, HEADER_HEIGHT + 1.0 + (double)((index - top) * ROW_HEIGHT), (double)size.x - 2, ROW_HEIGHT);
		row["action"] = callable_mp(this, &FileListView::_accessibility_select).bind((int)index);
		rows.push_back(row);
	}
	Dictionary info;
	info["role"] = "list";
	info["name"] = "Files";
	info["value"] = problem;
	info["children"] = rows;
	return info;
}

void FileListView::_notification(int p_what) {
	if (p_what == NOTIFICATION_FOCUS_ENTER || p_what == NOTIFICATION_FOCUS_EXIT) {
		queue_redraw();
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void FileListView::set_entries(const Array &p_new_entries) {
	entries = p_new_entries;
	set_selected(-1);
	_scroll->set_value(0);
	queue_redraw();
	XpAccessibility::changed(this);
}

int FileListView::_visible_rows() const {
	return Math::max(1, (int)Math::floor(((double)get_size().y - HEADER_HEIGHT - 2.0) / ROW_HEIGHT));
}

bool FileListView::overflows() const {
	return (double)(entries.size() * ROW_HEIGHT) > _list_height - 4.0;
}

void FileListView::_sync_scroll() {
	_scroll->set_visible(overflows() && problem.is_empty());
	_scroll->set_max(entries.size());
	_scroll->set_page(_visible_rows());
}

int FileListView::_row_at(double p_y) const {
	const int row = (int)((p_y - HEADER_HEIGHT - 1.0) / ROW_HEIGHT) + (int)_scroll->get_value();
	return (row >= 0 && row < entries.size() && p_y >= HEADER_HEIGHT + 1.0) ? row : -1;
}

void FileListView::_keep_visible(int p_index) {
	const int rows = _visible_rows();
	if ((double)p_index < _scroll->get_value()) {
		_scroll->set_value(p_index);
	} else if ((double)p_index >= _scroll->get_value() + rows) {
		_scroll->set_value(p_index - rows + 1);
	}
}

void FileListView::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventKey> key = p_event;
	if (mouse.is_valid() && mouse->is_pressed()) {
		if (mouse->get_button_index() == MOUSE_BUTTON_LEFT) {
			grab_focus();
			const int row = _row_at(mouse->get_position().y);
			if (row >= 0) {
				// Selected on press, so a single click does not wait out the double click.
				emit_signal("row_selected", row);
				if (mouse->is_double_click()) {
					emit_signal("row_activated", row);
				}
			}
			accept_event();
		} else if (mouse->get_button_index() == MOUSE_BUTTON_WHEEL_UP) {
			_scroll->set_value(_scroll->get_value() - 3);
			accept_event();
		} else if (mouse->get_button_index() == MOUSE_BUTTON_WHEEL_DOWN) {
			_scroll->set_value(_scroll->get_value() + 3);
			accept_event();
		}
	} else if (key.is_valid() && key->is_pressed() && !entries.is_empty()) {
		const int last = (int)entries.size() - 1;
		const Key keycode = key->get_keycode();
		if (keycode == KEY_ENTER || keycode == KEY_KP_ENTER) {
			if (selected >= 0 && selected <= last) {
				emit_signal("row_activated", selected);
				accept_event();
			}
			return;
		}
		const int current = Math::max(selected, 0);
		int target = -1;
		switch (keycode) {
			case KEY_DOWN:
				target = selected < 0 ? 0 : Math::min(current + 1, last);
				break;
			case KEY_UP:
				target = selected < 0 ? 0 : Math::max(current - 1, 0);
				break;
			case KEY_HOME:
				target = 0;
				break;
			case KEY_END:
				target = last;
				break;
			case KEY_PAGEUP:
				target = Math::max(current - _visible_rows(), 0);
				break;
			case KEY_PAGEDOWN:
				target = Math::min(current + _visible_rows(), last);
				break;
			default:
				return;
		}
		if (target != selected) {
			_keep_visible(target);
			emit_signal("row_selected", target);
		}
		accept_event();
	}
}

String FileListView::type_of(const Ref<DirectoryEntry> &p_entry) {
	if (p_entry->is_directory) {
		return "File Folder";
	}
	return p_entry->name.get_extension().to_lower() == "txt" ? "Text Document" : "File";
}

String FileListView::size_of(const Ref<DirectoryEntry> &p_entry) {
	if (p_entry->is_directory) {
		return "";
	}
	return vformat("%d KB", (int64_t)Math::ceil((double)p_entry->get_size() / 1024.0));
}

void FileListView::_draw() {
	_sync_scroll();
	const Vector2 size = get_size();
	// The header, with the width of the scroll bar reserved at its end.
	draw_rect(Rect2(0, 0, size.x, HEADER_HEIGHT), XpColors::face());
	const double columns_start = (double)size.x - XpMetrics::SCROLLBAR - SIZE_COLUMN_WIDTH - TYPE_COLUMN_WIDTH - DATE_COLUMN_WIDTH;
	XpDraw::text_in(this, Rect2(4, 0, columns_start, HEADER_HEIGHT), "Name", XpColors::text());
	XpDraw::text_in(this, Rect2(columns_start + 4, 0, SIZE_COLUMN_WIDTH, HEADER_HEIGHT), "Size", XpColors::text());
	XpDraw::text_in(this, Rect2(columns_start + SIZE_COLUMN_WIDTH + 4, 0, TYPE_COLUMN_WIDTH, HEADER_HEIGHT), "Type", XpColors::text());
	XpDraw::text_in(this, Rect2(columns_start + SIZE_COLUMN_WIDTH + TYPE_COLUMN_WIDTH + 4, 0, DATE_COLUMN_WIDTH, HEADER_HEIGHT),
			"Date Modified", XpColors::text());
	const Rect2 body(0, HEADER_HEIGHT, size.x, (double)size.y - HEADER_HEIGHT);
	draw_rect(body, XpColors::paper());
	XpDraw::border(this, body, has_focus() ? XpColors::text() : XpColors::edit_border());
	if (!problem.is_empty()) {
		const PackedStringArray lines = problem.split("\n");
		const double line_height = XpFonts::ui()->get_height(XpFonts::ui_size());
		const double top = (double)body.position.y + ((double)body.size.y - (double)lines.size() * line_height) / 2.0;
		for (int64_t index = 0; index < lines.size(); index++) {
			const double width = XpDraw::text_width(lines[index]);
			XpDraw::text(this, Vector2((double)body.position.x + ((double)body.size.x - width) / 2.0, top + (double)index * line_height),
					lines[index], XpColors::gray_text());
		}
		return;
	}
	const double rows_width = (double)size.x - 2.0 - (_scroll->is_visible() ? XpMetrics::SCROLLBAR : 0.0);
	const double name_width = rows_width - SIZE_COLUMN_WIDTH - TYPE_COLUMN_WIDTH - DATE_COLUMN_WIDTH;
	const int top_index = (int)_scroll->get_value();
	const int visible = _visible_rows() + 1;
	for (int offset = 0; offset < visible; offset++) {
		const int index = top_index + offset;
		if (index >= entries.size()) {
			break;
		}
		const Ref<DirectoryEntry> entry = entries[index];
		const double y = (double)body.position.y + 1.0 + (double)(offset * ROW_HEIGHT);
		const bool is_selected = index == selected;
		const Color color = is_selected ? XpColors::highlight_text() : XpColors::text();
		if (is_selected) {
			draw_rect(Rect2(1, y, rows_width, ROW_HEIGHT), XpColors::highlight());
		}
		if (entry->is_directory) {
			XpIcons::draw_folder(this, Vector2(3, y));
		} else {
			XpIcons::draw_document(this, Vector2(3, y));
		}
		XpDraw::text_in(this, Rect2(23, y, name_width - 22, ROW_HEIGHT),
				XpDraw::fit(entry->name, name_width - 24), color);
		XpDraw::text_in(this, Rect2(1 + name_width, y, SIZE_COLUMN_WIDTH, ROW_HEIGHT), size_of(entry), color);
		XpDraw::text_in(this, Rect2(1 + name_width + SIZE_COLUMN_WIDTH, y, TYPE_COLUMN_WIDTH, ROW_HEIGHT), type_of(entry), color);
		XpDraw::text_in(this, Rect2(1 + name_width + SIZE_COLUMN_WIDTH + TYPE_COLUMN_WIDTH, y, DATE_COLUMN_WIDTH, ROW_HEIGHT),
				TimeDate::format_modified(entry->modified_moment()), color);
	}
}

void FileListView::_bind_methods() {
	ClassDB::bind_static_method("FileListView", D_METHOD("create", "list_height"), &FileListView::create, DEFVAL(200.0));
	ClassDB::bind_method(D_METHOD("get_entries"), &FileListView::get_entries);
	ClassDB::bind_method(D_METHOD("_set_entries_field", "value"), &FileListView::_set_entries_field);
	ClassDB::bind_method(D_METHOD("get_selected"), &FileListView::get_selected);
	ClassDB::bind_method(D_METHOD("set_selected", "value"), &FileListView::set_selected);
	ClassDB::bind_method(D_METHOD("get_problem"), &FileListView::get_problem);
	ClassDB::bind_method(D_METHOD("set_problem", "value"), &FileListView::set_problem);
	ClassDB::bind_method(D_METHOD("_get_scroll"), &FileListView::_get_scroll);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &FileListView::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &FileListView::accessibility_info);
	ClassDB::bind_method(D_METHOD("set_entries", "new_entries"), &FileListView::set_entries);
	ClassDB::bind_method(D_METHOD("overflows"), &FileListView::overflows);
	ClassDB::bind_static_method("FileListView", D_METHOD("type_of", "entry"), &FileListView::type_of);
	ClassDB::bind_static_method("FileListView", D_METHOD("size_of", "entry"), &FileListView::size_of);
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "entries"), "_set_entries_field", "get_entries");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "selected"), "set_selected", "get_selected");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "problem"), "set_problem", "get_problem");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "_scroll", PROPERTY_HINT_NODE_TYPE, "VScrollBar", PROPERTY_USAGE_NONE), "", "_get_scroll");
	ADD_SIGNAL(MethodInfo("row_selected", PropertyInfo(Variant::INT, "index")));
	ADD_SIGNAL(MethodInfo("row_activated", PropertyInfo(Variant::INT, "index")));
}

} // namespace godot
