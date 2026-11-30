#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// A Luna check box with its label. Click or Space toggles it.
class XpCheckBox : public Control {
	GDCLASS(XpCheckBox, Control)

public:
	XpCheckBox();
	// GDScript: XpCheckBox.create(label, checked) (was XpCheckBox.new(...)).
	static XpCheckBox *create(const String &p_box_label = "", bool p_checked = false);

	String get_label() const { return label; }
	void set_label(const String &p_value) { label = p_value; }
	bool get_value() const { return value; }
	void set_value(bool p_value);

	void xp_theme_changed();
	Dictionary accessibility_info();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	String label;
	bool value = false;

	void _fit_label();
	void _toggle();
	void _accessibility_toggle(const Variant &p_data);
};

} // namespace godot
