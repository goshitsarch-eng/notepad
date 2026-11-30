#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// The 19px status bar under the editor, with a sunken "Ln 1, Col 1" field and a size grip.
class XpStatusBar : public Control {
	GDCLASS(XpStatusBar, Control)

public:
	XpStatusBar();

	String get_text() const { return text; }
	void set_text(const String &p_value);

	Dictionary accessibility_info();
	void xp_theme_changed();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	String text;
	bool _grip_pressed = false;

	Rect2 _grip_rect() const;
};

} // namespace godot
