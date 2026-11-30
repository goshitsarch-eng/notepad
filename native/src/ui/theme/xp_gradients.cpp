#include "ui/theme/xp_gradients.h"

#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/theme/xp_colors.h"

namespace godot {

Array XpGradients::_make(std::initializer_list<float> p_stops, std::initializer_list<int64_t> p_colors) {
	PackedFloat32Array stops;
	for (float stop : p_stops) {
		stops.push_back(stop);
	}
	TypedArray<Color> colors;
	for (int64_t value : p_colors) {
		colors.push_back(XpColors::argb(value));
	}
	Array gradient;
	gradient.push_back(stops);
	gradient.push_back(colors);
	return gradient;
}

Array XpGradients::title_active() {
	const std::initializer_list<float> stops = { 0.0f, 0.08f, 0.40f, 0.88f, 0.93f, 0.95f, 0.96f, 1.0f };
	if (XpColors::get_dark()) {
		return _make(stops, { 0xFF3D6EA8, 0xFF2A5C96, 0xFF244F85, 0xFF1F4679,
									0xFF1D4272, 0xFF1A3B66, 0xFF16345A, 0xFF16345A });
	}
	return _make(stops, { 0xFF0997FF, 0xFF0053EE, 0xFF0050EE, 0xFF0066FF,
								0xFF0066FF, 0xFF005BFF, 0xFF003DD7, 0xFF003DD7 });
}

Array XpGradients::title_inactive() {
	const std::initializer_list<float> stops = { 0.0f, 0.08f, 0.88f, 0.93f, 0.96f, 1.0f };
	if (XpColors::get_dark()) {
		return _make(stops, { 0xFF4B5563, 0xFF3A4250, 0xFF3A4250, 0xFF424B5A, 0xFF3A4250, 0xFF3A4250 });
	}
	return _make(stops, { 0xFFA6B9E6, 0xFF7A96DF, 0xFF7A96DF, 0xFF8CA5E4, 0xFF7A96DF, 0xFF7A96DF });
}

Array XpGradients::button_face() {
	const std::initializer_list<float> stops = { 0.0f, 0.86f, 1.0f };
	if (XpColors::get_dark()) {
		return _make(stops, { 0xFF4A4A4F, 0xFF3A3A3E, 0xFF303034 });
	}
	return _make(stops, { 0xFFFFFFFF, 0xFFECEBE5, 0xFFD8D0C4 });
}

Array XpGradients::button_pressed() {
	const std::initializer_list<float> stops = { 0.0f, 0.08f, 0.94f, 1.0f };
	if (XpColors::get_dark()) {
		return _make(stops, { 0xFF2A2A2D, 0xFF303034, 0xFF323236, 0xFF3A3A3E });
	}
	return _make(stops, { 0xFFCDCAC3, 0xFFE3E3DB, 0xFFE5E5DE, 0xFFF2F2F1 });
}

Array XpGradients::check_box() {
	const std::initializer_list<float> stops = { 0.0f, 1.0f };
	if (XpColors::get_dark()) {
		return _make(stops, { 0xFF3C3C40, 0xFF2E2E31 });
	}
	return _make(stops, { 0xFFFFFFFF, 0xFFF0F0EA });
}

Array XpGradients::scroll_thumb() {
	const std::initializer_list<float> stops = { 0.0f, 1.0f };
	if (XpColors::get_dark()) {
		return _make(stops, { 0xFF5B5B60, 0xFF46464B });
	}
	return _make(stops, { 0xFFF6F9FF, 0xFFC1D2EE });
}

Color XpGradients::sample(const Array &p_gradient, double p_t) {
	const PackedFloat32Array stops = p_gradient[0];
	const Array colors = p_gradient[1];
	// The stops are read as GDScript read them: 32-bit values widened to double.
	if (p_t <= (double)stops[0]) {
		return colors[0];
	}
	for (int64_t index = 1; index < stops.size(); index++) {
		if (p_t <= (double)stops[index]) {
			const double span = (double)stops[index] - (double)stops[index - 1];
			const double weight = span <= 0.0 ? 0.0 : (p_t - (double)stops[index - 1]) / span;
			const Color from = colors[index - 1];
			return from.lerp(colors[index], (float)weight);
		}
	}
	return colors[colors.size() - 1];
}

void XpGradients::fill_vertical(CanvasItem *p_canvas, const Rect2 &p_rect, const Array &p_gradient) {
	const int64_t rows = Math::max((int64_t)1, (int64_t)Math::round((double)p_rect.size.y));
	for (int64_t row = 0; row < rows; row++) {
		const double t = ((double)row + 0.5) / (double)rows;
		p_canvas->draw_rect(Rect2(p_rect.position.x, (double)p_rect.position.y + row, p_rect.size.x, 1.0), sample(p_gradient, t));
	}
}

void XpGradients::fill_horizontal(CanvasItem *p_canvas, const Rect2 &p_rect, const Array &p_gradient) {
	const int64_t columns = Math::max((int64_t)1, (int64_t)Math::round((double)p_rect.size.x));
	for (int64_t column = 0; column < columns; column++) {
		const double t = ((double)column + 0.5) / (double)columns;
		p_canvas->draw_rect(Rect2((double)p_rect.position.x + column, p_rect.position.y, 1.0, p_rect.size.y), sample(p_gradient, t));
	}
}

void XpGradients::_bind_methods() {
	const StringName c = "XpGradients";
	ClassDB::bind_static_method(c, D_METHOD("title_active"), &XpGradients::title_active);
	ClassDB::bind_static_method(c, D_METHOD("title_inactive"), &XpGradients::title_inactive);
	ClassDB::bind_static_method(c, D_METHOD("button_face"), &XpGradients::button_face);
	ClassDB::bind_static_method(c, D_METHOD("button_pressed"), &XpGradients::button_pressed);
	ClassDB::bind_static_method(c, D_METHOD("check_box"), &XpGradients::check_box);
	ClassDB::bind_static_method(c, D_METHOD("scroll_thumb"), &XpGradients::scroll_thumb);
	ClassDB::bind_static_method(c, D_METHOD("sample", "gradient", "t"), &XpGradients::sample);
	ClassDB::bind_static_method(c, D_METHOD("fill_vertical", "canvas", "rect", "gradient"), &XpGradients::fill_vertical);
	ClassDB::bind_static_method(c, D_METHOD("fill_horizontal", "canvas", "rect", "gradient"), &XpGradients::fill_horizontal);
}

} // namespace godot
