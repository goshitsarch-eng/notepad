#pragma once

#include <godot_cpp/classes/label.hpp>

namespace godot {

// Text in the XP interface font. It follows Dark Mode when xp_theme_changed() is called.
class XpLabel : public Label {
	GDCLASS(XpLabel, Label)

public:
	bool gray = false;
	bool bold = false;

	XpLabel();
	// GDScript: XpLabel.create(content, bold_text) (was XpLabel.new(content, bold_text)).
	static XpLabel *create(const String &p_content = "", bool p_bold_text = false);

	void xp_theme_changed();
	void set_gray(bool p_value);

	bool get_gray() const { return gray; }
	bool get_bold() const { return bold; }
	// The properties are plain fields, as in GDScript: assigning them does not restyle.
	void _set_gray_field(bool p_value) { gray = p_value; }
	void _set_bold_field(bool p_value) { bold = p_value; }

protected:
	static void _bind_methods();

private:
	void _apply();
};

} // namespace godot
