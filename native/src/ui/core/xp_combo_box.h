#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {

// A drop-down list in the Luna style. The list opens in a layer above the window, below the
// box, or above it when there is no room below, as XP's combo boxes do.
class XpComboBox : public Control {
	GDCLASS(XpComboBox, Control)

public:
	static constexpr int ROW_HEIGHT = 16;

	XpComboBox();
	// GDScript: XpComboBox.create(options, box_width) (was XpComboBox.new(...)).
	static XpComboBox *create(const PackedStringArray &p_options = PackedStringArray(), double p_box_width = 0.0);

	PackedStringArray get_labels() const { return labels; }
	void set_labels(const PackedStringArray &p_value) { labels = p_value; }
	int get_selected() const { return selected; }
	void set_selected(int p_value);
	// A box that is not enabled shows its value, greyed, and cannot be opened. XP draws a
	// choice that has nothing to choose from this way.
	bool get_enabled() const { return enabled; }
	void set_enabled(bool p_value);
	String get_accessible_name() const { return accessible_name; }
	void set_accessible_name(const String &p_value) { accessible_name = p_value; }

	void xp_theme_changed();
	Dictionary accessibility_info();
	bool is_open() const;
	void close_list(bool p_restore_focus = true);
	// Opens the list, or closes it when it is open.
	void toggle();
	// Chooses the row at p_index from the open list.
	void _choose(int p_index);

	void _exit_tree() override;
	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	PackedStringArray labels;
	int selected = 0;
	bool enabled = true;
	String accessible_name;
	ObjectID _popup;

	Control *_popup_control() const;
	void _accessibility_toggle(const Variant &p_data);
};

// The open list of an XpComboBox (was its inner class _ComboPopup): a catcher over the whole
// window, so a click anywhere else closes it, and the rows.
class XpComboPopup : public Control {
	GDCLASS(XpComboPopup, Control)

public:
	XpComboPopup();
	static XpComboPopup *create(XpComboBox *p_combo, bool p_upward);

	Rect2 _list_rect() const;

	void _ready() override;
	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();

private:
	ObjectID _combo;
	bool _upward = false;
	int _highlighted = 0;

	XpComboBox *_combo_box() const;
};

} // namespace godot
