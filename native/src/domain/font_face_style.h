#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {

// Font styles offered by the Font dialog's "Font style" list.
class FontFaceStyle : public RefCounted {
	GDCLASS(FontFaceStyle, RefCounted)

public:
	enum {
		REGULAR,
		ITALIC,
		BOLD,
		BOLD_ITALIC,
	};

	// GDScript: FontFaceStyle.all() (was the ALL constant).
	static TypedArray<int> all();
	static String label(int p_style);
	static String style_name(int p_style);
	// The style called [p_name], or [p_fallback] for any other value.
	static int from_name(const Variant &p_name, int p_fallback = REGULAR);
	static bool is_bold(int p_style) { return p_style == BOLD || p_style == BOLD_ITALIC; }
	static bool is_italic(int p_style) { return p_style == ITALIC || p_style == BOLD_ITALIC; }

protected:
	static void _bind_methods();
};

} // namespace godot
