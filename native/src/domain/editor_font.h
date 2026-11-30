#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "domain/font_face_style.h"

namespace godot {

// The editor font chosen in Format > Font. Sizes are points, as the XP dialog shows them.
class EditorFont : public RefCounted {
	GDCLASS(EditorFont, RefCounted)

public:
	// The smallest and largest sizes, in points, that the Font dialog accepts. A size read
	// from the settings file outside this range falls back to the default.
	static constexpr double MINIMUM_SIZE_POINTS = 1.0;
	static constexpr double MAXIMUM_SIZE_POINTS = 1638.0;

	String family = "Lucida Console";
	double size_points = 10.0;
	int style = FontFaceStyle::REGULAR;

	// GDScript: EditorFont.create(family, size, style); EditorFont.new() gives the default.
	static Ref<EditorFont> create(const String &p_family = "Lucida Console", double p_size_points = 10.0, int p_style = FontFaceStyle::REGULAR);
	// Families listed in the Font dialog (was the FAMILIES constant).
	static TypedArray<String> families();
	// Sizes listed in the Font dialog (was the SIZES constant).
	static TypedArray<int> sizes();
	static double minimum_size_points() { return MINIMUM_SIZE_POINTS; }
	static double maximum_size_points() { return MAXIMUM_SIZE_POINTS; }

	// Pixel size at 96 DPI, which is how Windows XP draws point sizes.
	double size_pixels() const { return size_points * 96.0 / 72.0; }
	Ref<EditorFont> copy_with(const Dictionary &p_changes) const;
	bool equals(const Ref<EditorFont> &p_other) const;
	Dictionary to_json() const;
	static Ref<EditorFont> from_json(const Dictionary &p_json);

	String get_family() const { return family; }
	void set_family(const String &p_v) { family = p_v; }
	double get_size_points() const { return size_points; }
	void set_size_points(double p_v) { size_points = p_v; }
	int get_style() const { return style; }
	void set_style(int p_v) { style = p_v; }

protected:
	static void _bind_methods();

private:
	static double _font_points(const Variant &p_value, double p_fallback);
};

} // namespace godot
