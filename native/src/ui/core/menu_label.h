#pragma once

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// A menu label such as "&File" or "Page Se&tup...". The character after '&' is the
// mnemonic, which is underlined while the keyboard cues are showing.
class MenuLabel : public RefCounted {
	GDCLASS(MenuLabel, RefCounted)

public:
	// The label without the '&' marker.
	String text;
	// Index into text of the mnemonic character, or -1.
	int mnemonic_index = -1;

	static Ref<MenuLabel> parse(const String &p_raw);
	// The lower-case mnemonic letter, used to match key presses, or an empty string.
	String mnemonic() const;
	// Draws the label with its top left at p_top_left, underlining the mnemonic when
	// p_underline is set.
	void draw(CanvasItem *p_canvas, const Vector2 &p_top_left, const Color &p_color, bool p_underline) const;

	String get_text() const { return text; }
	void set_text(const String &p_value) { text = p_value; }
	int get_mnemonic_index() const { return mnemonic_index; }
	void set_mnemonic_index(int p_value) { mnemonic_index = p_value; }

protected:
	static void _bind_methods();
};

} // namespace godot
