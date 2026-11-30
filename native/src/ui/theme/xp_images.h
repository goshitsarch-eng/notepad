#pragma once

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>

namespace godot {

// Small bitmaps drawn in code for the parts of the Luna theme that the engine's own
// controls take as textures: the arrows and thumb of a scroll bar.
class XpImages : public RefCounted {
	GDCLASS(XpImages, RefCounted)

public:
	// A rounded rectangle of p_size with a one-pixel p_border and a gradient fill read across
	// (left to right) or down it. Edges are anti-aliased.
	static Ref<Image> rounded_gradient(const Vector2i &p_size, double p_radius, const Color &p_border, const Array &p_gradient, bool p_across);
	// How much of the pixel at p_point lies inside a rounded rectangle of p_size inset by
	// p_inset.
	static double _coverage(const Vector2 &p_point, const Vector2 &p_size, double p_radius, double p_inset);
	// A scroll bar button: a flat face with a small arrow pointing p_direction (Vector2i.UP,
	// DOWN, LEFT or RIGHT), drawn the way the Flutter version drew it.
	static Ref<Image> scroll_button(const Vector2i &p_direction, const Color &p_face, const Color &p_arrow);

protected:
	static void _bind_methods();
};

} // namespace godot
