#include "domain/font_face_style.h"

#include <godot_cpp/core/error_macros.hpp>

namespace godot {

namespace {
// The names the settings file stores, which are the ones earlier versions wrote.
const char *const NAMES[] = { "regular", "italic", "bold", "boldItalic" };
const char *const LABELS[] = { "Regular", "Italic", "Bold", "Bold Italic" };
} // namespace

TypedArray<int> FontFaceStyle::all() {
	TypedArray<int> styles;
	styles.push_back(REGULAR);
	styles.push_back(ITALIC);
	styles.push_back(BOLD);
	styles.push_back(BOLD_ITALIC);
	return styles;
}

String FontFaceStyle::label(int p_style) {
	ERR_FAIL_INDEX_V(p_style, 4, "");
	return LABELS[p_style];
}

String FontFaceStyle::style_name(int p_style) {
	ERR_FAIL_INDEX_V(p_style, 4, "");
	return NAMES[p_style];
}

int FontFaceStyle::from_name(const Variant &p_name, int p_fallback) {
	if (p_name.get_type() == Variant::STRING) {
		String name = p_name;
		for (int i = 0; i < 4; i++) {
			if (name == NAMES[i]) {
				return i;
			}
		}
	}
	return p_fallback;
}

void FontFaceStyle::_bind_methods() {
	ClassDB::bind_integer_constant(get_class_static(), "", "REGULAR", REGULAR);
	ClassDB::bind_integer_constant(get_class_static(), "", "ITALIC", ITALIC);
	ClassDB::bind_integer_constant(get_class_static(), "", "BOLD", BOLD);
	ClassDB::bind_integer_constant(get_class_static(), "", "BOLD_ITALIC", BOLD_ITALIC);
	ClassDB::bind_static_method("FontFaceStyle", D_METHOD("all"), &FontFaceStyle::all);
	ClassDB::bind_static_method("FontFaceStyle", D_METHOD("label", "style"), &FontFaceStyle::label);
	ClassDB::bind_static_method("FontFaceStyle", D_METHOD("style_name", "style"), &FontFaceStyle::style_name);
	ClassDB::bind_static_method("FontFaceStyle", D_METHOD("from_name", "style_name_value", "fallback"), &FontFaceStyle::from_name, DEFVAL((int)REGULAR));
	ClassDB::bind_static_method("FontFaceStyle", D_METHOD("is_bold", "style"), &FontFaceStyle::is_bold);
	ClassDB::bind_static_method("FontFaceStyle", D_METHOD("is_italic", "style"), &FontFaceStyle::is_italic);
}

} // namespace godot
