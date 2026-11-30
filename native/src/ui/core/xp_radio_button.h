#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// A Luna radio button with its label. Clicking selects it. Parents keep the group state.
// The arrow keys emit moved with -1 (left or up) or 1 (right or down), and the parent then
// selects and focuses the neighbour, as the arrow keys do in a Windows radio group.
class XpRadioButton : public Control {
	GDCLASS(XpRadioButton, Control)

public:
	XpRadioButton();
	// GDScript: XpRadioButton.create(label, chosen) (was XpRadioButton.new(...)).
	static XpRadioButton *create(const String &p_button_label = "", bool p_chosen = false);

	String get_label() const { return label; }
	void set_label(const String &p_value) { label = p_value; }
	bool get_is_selected() const { return is_selected; }
	void set_is_selected(bool p_value);

	void xp_theme_changed();
	Dictionary accessibility_info();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	String label;
	bool is_selected = false;

	void _fit_label();
	void _accessibility_select(const Variant &p_data);
};

} // namespace godot
