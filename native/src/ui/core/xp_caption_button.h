#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// A 21 by 21 Luna caption button with hover and pressed states.
class XpCaptionButton : public Control {
	GDCLASS(XpCaptionButton, Control)

public:
	enum Kind {
		MINIMIZE,
		MAXIMIZE,
		RESTORE,
		CLOSE,
	};

	XpCaptionButton();
	// GDScript: XpCaptionButton.create(kind) (was XpCaptionButton.new(kind)).
	static XpCaptionButton *create(int p_button_kind = CLOSE);

	int get_kind() const { return kind; }
	void set_kind(int p_value);
	bool get_active() const { return active; }
	void set_active(bool p_value);

	String accessible_label() const;
	void xp_theme_changed();
	Dictionary accessibility_info();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	int kind = CLOSE;
	bool active = true;
	bool _hovered = false;
	bool _held = false;

	void _accessibility_press(const Variant &p_data);
	Color _background() const;
};

} // namespace godot

VARIANT_ENUM_CAST(XpCaptionButton::Kind);
