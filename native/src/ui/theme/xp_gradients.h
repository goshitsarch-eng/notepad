#pragma once

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>

namespace godot {

// Luna gradients for title bars, buttons, check boxes and scroll bar thumbs. A gradient is
// an Array of a list of stops (0 to 1, a PackedFloat32Array) and a list of colours
// (Array[Color]); sample() reads it, and fill_vertical() and fill_horizontal() paint it in
// one-pixel strips.
class XpGradients : public RefCounted {
	GDCLASS(XpGradients, RefCounted)

public:
	static Array title_active();
	static Array title_inactive();
	static Array button_face();
	static Array button_pressed();
	// Corner to corner, so it is read along the diagonal.
	static Array check_box();
	// Read across the thumb, left to right.
	static Array scroll_thumb();

	// The colour of p_gradient at p_t, from 0 to 1.
	static Color sample(const Array &p_gradient, double p_t);
	// Paints p_gradient in rows over p_rect, top to bottom.
	static void fill_vertical(CanvasItem *p_canvas, const Rect2 &p_rect, const Array &p_gradient);
	// Paints p_gradient in columns over p_rect, left to right.
	static void fill_horizontal(CanvasItem *p_canvas, const Rect2 &p_rect, const Array &p_gradient);

protected:
	static void _bind_methods();

private:
	static Array _make(std::initializer_list<float> p_stops, std::initializer_list<int64_t> p_colors);
};

} // namespace godot
