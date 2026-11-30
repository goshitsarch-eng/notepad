#pragma once

#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/line_edit.hpp>

namespace godot {

// A single-line XP text box (21px, 1px blue-grey border). A box can be limited to the
// characters of a pattern, which stands in for the input formatters of the Flutter version.
class XpTextBox : public LineEdit {
	GDCLASS(XpTextBox, LineEdit)

public:
	XpTextBox();
	// GDScript: XpTextBox.create(allowed, box_width) (was XpTextBox.new(...)).
	static XpTextBox *create(const String &p_allowed = "", double p_box_width = 0.0);

	// Characters outside this set are dropped as they are typed. Empty allows anything.
	String get_allowed_characters() const { return allowed_characters; }
	void set_allowed_characters(const String &p_value) { allowed_characters = p_value; }
	String get_accessible_name() const { return accessible_name; }
	void set_accessible_name(const String &p_value);

	void xp_theme_changed();
	// Sets the text and selects all of it, so typing replaces it instead of adding to it.
	void set_text_selected(const String &p_value);

protected:
	static void _bind_methods();

private:
	String allowed_characters;
	String accessible_name;

	void _intercept(const Ref<InputEvent> &p_event);
	void _paste_clipboard();
	void _apply();
	void _on_text_changed(const String &p_new_text);
};

} // namespace godot
