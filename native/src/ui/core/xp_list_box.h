#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {

// A scrollable list box with single selection. The box takes keyboard focus: Up and Down
// move the selection, and Home and End jump to the ends. A scroll bar shows only when the
// rows do not fit, as in XP.
class XpListBox : public Control {
	GDCLASS(XpListBox, Control)

public:
	static constexpr int ROW_HEIGHT = 16;

	XpListBox();
	// GDScript: XpListBox.create(rows, box_height) (was XpListBox.new(...)).
	static XpListBox *create(const PackedStringArray &p_rows = PackedStringArray(), double p_box_height = 150.0);

	PackedStringArray get_labels() const { return labels; }
	void set_labels(const PackedStringArray &p_value) { labels = p_value; }
	int get_selected() const { return selected; }
	void set_selected(int p_value);
	String get_accessible_name() const { return accessible_name; }
	void set_accessible_name(const String &p_value) { accessible_name = p_value; }
	// The scroll bar, which the tests read as _scroll.
	VScrollBar *_get_scroll() const { return _scroll; }

	void xp_theme_changed();
	void set_rows(const PackedStringArray &p_rows);
	// Scrolls so that the selected row is in the middle, as a list box opens. The size is not
	// known until the box has been laid out, so this is done when it is first drawn.
	void center_selection();
	Dictionary accessibility_info();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	PackedStringArray labels;
	int selected = -1;
	String accessible_name;
	VScrollBar *_scroll = nullptr;
	bool _center_pending = false;

	int _visible_rows() const;
	bool _overflows() const;
	void _sync_scroll();
	int _row_at(double p_position_y) const;
	void _choose(int p_index);
	void _keep_visible(int p_index);
	void _on_scroll_changed(double p_value);
	void _accessibility_choose(const Variant &p_data, int p_index);
};

} // namespace godot
