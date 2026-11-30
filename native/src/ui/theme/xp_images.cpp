#include "ui/theme/xp_images.h"

#include <godot_cpp/core/math.hpp>

#include "ui/theme/xp_gradients.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

Ref<Image> XpImages::rounded_gradient(const Vector2i &p_size, double p_radius, const Color &p_border, const Array &p_gradient, bool p_across) {
	Ref<Image> image = Image::create(p_size.x, p_size.y, false, Image::FORMAT_RGBA8);
	for (int y = 0; y < p_size.y; y++) {
		for (int x = 0; x < p_size.x; x++) {
			const double coverage = _coverage(Vector2(x + 0.5, y + 0.5), Vector2(p_size), p_radius, 0.0);
			if (coverage <= 0.0) {
				continue;
			}
			const double inner = _coverage(Vector2(x + 0.5, y + 0.5), Vector2(p_size), p_radius, 1.0);
			const double t = p_across ? ((double)x + 0.5) / (double)p_size.x : ((double)y + 0.5) / (double)p_size.y;
			const Color fill = XpGradients::sample(p_gradient, t);
			Color color = p_border.lerp(fill, (float)inner);
			color.a = (float)coverage;
			image->set_pixel(x, y, color);
		}
	}
	return image;
}

double XpImages::_coverage(const Vector2 &p_point, const Vector2 &p_size, double p_radius, double p_inset) {
	// Vector2 arithmetic is 32-bit, as in GDScript; the scalars are doubles.
	const Vector2 half = p_size / 2.0 - Vector2(p_inset, p_inset);
	const double corner = Math::max(p_radius - p_inset, 0.0);
	const Vector2 local = (p_point - p_size / 2.0).abs() - (half - Vector2(corner, corner));
	const double outside = Vector2(Math::max((double)local.x, 0.0), Math::max((double)local.y, 0.0)).length();
	const double distance = outside + Math::min(Math::max((double)local.x, (double)local.y), 0.0) - corner;
	return Math::clamp(0.5 - distance, 0.0, 1.0);
}

Ref<Image> XpImages::scroll_button(const Vector2i &p_direction, const Color &p_face, const Color &p_arrow) {
	const int side = (int)XpMetrics::SCROLLBAR;
	Ref<Image> image = Image::create(side, side, false, Image::FORMAT_RGBA8);
	image->fill(p_face);
	const Vector2 center = Vector2(side, side) / 2.0;
	const double tip_offset = 2.0;
	// The triangle is 7 wide at its base and 4 tall, as the Flutter painter drew it.
	for (int y = 0; y < side; y++) {
		for (int x = 0; x < side; x++) {
			const Vector2 point = Vector2(x + 0.5, y + 0.5) - center;
			const double along = (double)point.x * p_direction.x + (double)point.y * p_direction.y;
			const double across = Math::abs((double)point.x * p_direction.y - (double)point.y * p_direction.x);
			// Tip at +2 along the direction, base at -2, half width 3.5 at the base.
			if (along > tip_offset || along < -tip_offset) {
				continue;
			}
			const double half_width = 3.5 * (tip_offset - along) / (2.0 * tip_offset);
			const double coverage = Math::clamp(half_width - across + 0.5, 0.0, 1.0);
			if (coverage > 0.0) {
				image->set_pixel(x, y, p_face.lerp(p_arrow, (float)coverage));
			}
		}
	}
	return image;
}

void XpImages::_bind_methods() {
	const StringName c = "XpImages";
	ClassDB::bind_static_method(c, D_METHOD("rounded_gradient", "size", "radius", "border", "gradient", "across"), &XpImages::rounded_gradient);
	ClassDB::bind_static_method(c, D_METHOD("_coverage", "point", "size", "radius", "inset"), &XpImages::_coverage);
	ClassDB::bind_static_method(c, D_METHOD("scroll_button", "direction", "face", "arrow"), &XpImages::scroll_button);
}

} // namespace godot
