#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "ui/theme/xp_metrics.h"

namespace godot {

// A Luna push button, 75 by 23 by default. Enter or Space presses it while it has focus.
// A default button gets the blue inner ring that XP gives the dialog's main action.
class XpButton : public Control {
	GDCLASS(XpButton, Control)

public:
	XpButton();
	// GDScript: XpButton.create(label, default, width) (was XpButton.new(...)).
	static XpButton *create(const String &p_button_label = "", bool p_button_default = false, double p_width = XpMetrics::BUTTON_WIDTH);

	String get_label() const { return label; }
	void set_label(const String &p_value);
	bool get_is_default() const { return is_default; }
	void set_is_default(bool p_value) { is_default = p_value; }
	bool get_disabled() const { return disabled; }
	void set_disabled(bool p_value);

	void xp_theme_changed();
	Dictionary accessibility_info();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	String label;
	bool is_default = false;
	bool disabled = false;
	bool _hovered = false;
	bool _held = false;

	void _accessibility_press(const Variant &p_data);
	void _ring(const Rect2 &p_rect, const Color &p_color, int p_radius);
};

} // namespace godot
