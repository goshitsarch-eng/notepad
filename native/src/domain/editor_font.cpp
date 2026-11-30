#include "domain/editor_font.h"

#include <godot_cpp/core/math.hpp>

#include "domain/settings_values.h"

namespace godot {

Ref<EditorFont> EditorFont::create(const String &p_family, double p_size_points, int p_style) {
	Ref<EditorFont> font;
	font.instantiate();
	font->family = p_family;
	font->size_points = p_size_points;
	font->style = p_style;
	return font;
}

TypedArray<String> EditorFont::families() {
	TypedArray<String> list;
	for (const char *name : { "Arial", "Comic Sans MS", "Courier New", "Georgia", "Impact",
				 "Lucida Console", "Lucida Sans Unicode", "Microsoft Sans Serif", "Palatino Linotype",
				 "Tahoma", "Times New Roman", "Trebuchet MS", "Verdana" }) {
		list.push_back(String(name));
	}
	return list;
}

TypedArray<int> EditorFont::sizes() {
	TypedArray<int> list;
	for (int size : { 8, 9, 10, 11, 12, 14, 16, 18, 20, 22, 24, 26, 28, 36, 48, 72 }) {
		list.push_back(size);
	}
	return list;
}

Ref<EditorFont> EditorFont::copy_with(const Dictionary &p_changes) const {
	// GDScript passed the dictionary values straight to the typed constructor, which
	// converts ints to floats; Variant conversion does the same here.
	return create(
			p_changes.get("family", family),
			p_changes.get("size_points", size_points),
			p_changes.get("style", style));
}

bool EditorFont::equals(const Ref<EditorFont> &p_other) const {
	return p_other.is_valid() && p_other->family == family && p_other->size_points == size_points && p_other->style == style;
}

Dictionary EditorFont::to_json() const {
	Dictionary json;
	json["family"] = family;
	json["size"] = size_points;
	json["style"] = FontFaceStyle::style_name(style);
	return json;
}

Ref<EditorFont> EditorFont::from_json(const Dictionary &p_json) {
	return create(
			SettingsValues::text(p_json.get("family", Variant()), "Lucida Console"),
			_font_points(p_json.get("size", Variant()), 10.0),
			FontFaceStyle::from_name(p_json.get("style", Variant()), FontFaceStyle::REGULAR));
}

double EditorFont::_font_points(const Variant &p_value, double p_fallback) {
	double points = SettingsValues::number(p_value, p_fallback);
	if (Math::is_finite(points) && points >= MINIMUM_SIZE_POINTS && points <= MAXIMUM_SIZE_POINTS) {
		return points;
	}
	return p_fallback;
}

void EditorFont::_bind_methods() {
	ClassDB::bind_static_method("EditorFont", D_METHOD("create", "font_family", "font_size_points", "font_style"), &EditorFont::create, DEFVAL("Lucida Console"), DEFVAL(10.0), DEFVAL((int)FontFaceStyle::REGULAR));
	ClassDB::bind_static_method("EditorFont", D_METHOD("families"), &EditorFont::families);
	ClassDB::bind_static_method("EditorFont", D_METHOD("sizes"), &EditorFont::sizes);
	ClassDB::bind_static_method("EditorFont", D_METHOD("minimum_size_points"), &EditorFont::minimum_size_points);
	ClassDB::bind_static_method("EditorFont", D_METHOD("maximum_size_points"), &EditorFont::maximum_size_points);
	ClassDB::bind_static_method("EditorFont", D_METHOD("from_json", "json"), &EditorFont::from_json);
	ClassDB::bind_method(D_METHOD("size_pixels"), &EditorFont::size_pixels);
	ClassDB::bind_method(D_METHOD("copy_with", "changes"), &EditorFont::copy_with);
	ClassDB::bind_method(D_METHOD("equals", "other"), &EditorFont::equals);
	ClassDB::bind_method(D_METHOD("to_json"), &EditorFont::to_json);
	ClassDB::bind_method(D_METHOD("get_family"), &EditorFont::get_family);
	ClassDB::bind_method(D_METHOD("set_family", "family"), &EditorFont::set_family);
	ClassDB::bind_method(D_METHOD("get_size_points"), &EditorFont::get_size_points);
	ClassDB::bind_method(D_METHOD("set_size_points", "size_points"), &EditorFont::set_size_points);
	ClassDB::bind_method(D_METHOD("get_style"), &EditorFont::get_style);
	ClassDB::bind_method(D_METHOD("set_style", "style"), &EditorFont::set_style);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "family"), "set_family", "get_family");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "size_points"), "set_size_points", "get_size_points");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "style"), "set_style", "get_style");
}

} // namespace godot
