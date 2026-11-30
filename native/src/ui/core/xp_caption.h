#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "ui/core/xp_caption_button.h"
#include "ui/core/xp_plain_control.h"

namespace godot {

// The 30px Luna title bar: an icon, the title, and minimize, maximize and close buttons.
// Dragging the bar moves the window, and two quick presses toggle maximize, as in XP.
class XpCaption : public Control {
	GDCLASS(XpCaption, Control)

public:
	static constexpr double DRAG_SLOP = 4.0;

	XpCaption();

	String get_title() const { return title; }
	void set_title(const String &p_value);
	bool get_active() const { return active; }
	void set_active(bool p_value);
	bool get_maximized() const { return maximized; }
	void set_maximized(bool p_value);

	XpCaptionButton *minimize_button() const { return _minimize_button; }
	XpCaptionButton *maximize_button() const { return _maximize_button; }
	XpCaptionButton *close_button() const { return _close_button; }
	Control *icon_control() const { return _icon; }
	Label *title_label() const { return _title_label; }

	void xp_theme_changed();
	Dictionary accessibility_info();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	String title;
	bool active = true;
	bool maximized = false;

	Label *_title_label = nullptr;
	XpPlainControl *_icon = nullptr;
	XpCaptionButton *_minimize_button = nullptr;
	XpCaptionButton *_maximize_button = nullptr;
	XpCaptionButton *_close_button = nullptr;
	Vector2 _press_position;
	bool _pressed = false;
	bool _dragging = false;

	void _apply_state();
	void _draw_icon();
	void _on_icon_input(const Ref<InputEvent> &p_event);
	void _on_window_menu_action(const Variant &p_data);
	void _on_minimize_pressed();
	void _on_maximize_pressed();
	void _on_close_pressed();
};

} // namespace godot
