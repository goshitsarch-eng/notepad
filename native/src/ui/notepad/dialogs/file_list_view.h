#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "data/directory_entry.h"

namespace godot {

// The XP file list: a header with the four columns and rows built for the entries in view.
class FileListView : public Control {
	GDCLASS(FileListView, Control)

public:
	static constexpr double SIZE_COLUMN_WIDTH = 58.0;
	static constexpr double TYPE_COLUMN_WIDTH = 100.0;
	static constexpr double DATE_COLUMN_WIDTH = 124.0;
	static constexpr int ROW_HEIGHT = 16;
	static constexpr double HEADER_HEIGHT = 18.0;

	FileListView();
	// GDScript: FileListView.create(list_height) (was FileListView.new(list_height)).
	static FileListView *create(double p_list_height = 200.0);

	Array get_entries() const { return entries; }
	void _set_entries_field(const Array &p_value) { entries = p_value; }
	int get_selected() const { return selected; }
	void set_selected(int p_value);
	// Shown in place of the rows when the folder could not be listed.
	String get_problem() const { return problem; }
	void set_problem(const String &p_value);
	VScrollBar *_get_scroll() const { return _scroll; }

	void xp_theme_changed();
	Dictionary accessibility_info();
	void set_entries(const Array &p_new_entries);
	// As in XP, the bar is shown only when the rows do not fit. The border and padding take
	// four pixels.
	bool overflows() const;
	static String type_of(const Ref<DirectoryEntry> &p_entry);
	static String size_of(const Ref<DirectoryEntry> &p_entry);

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	Array entries;
	int selected = -1;
	String problem;
	double _list_height = 200.0;
	VScrollBar *_scroll = nullptr;

	int _visible_rows() const;
	// Fits the scroll bar to the rows and to the size of the list, as it is drawn.
	void _sync_scroll();
	int _row_at(double p_y) const;
	void _keep_visible(int p_index);
	void _on_scroll_changed(double p_value);
	void _accessibility_select(const Variant &p_data, int p_index);
};

} // namespace godot
