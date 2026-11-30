#include "ui/core/xp_window_frame.h"

#include <godot_cpp/variant/typed_array.hpp>

#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

void XpWindowFrame::draw(CanvasItem *p_canvas, const Vector2 &p_size, bool p_active, const Color &p_background) {
	if (p_background.a > 0.0) {
		p_canvas->draw_rect(Rect2(Vector2(), p_size), p_background);
	}
	const TypedArray<Color> left = p_active ? XpColors::frame_left() : XpColors::frame_inactive();
	const TypedArray<Color> right_bottom = p_active ? XpColors::frame_right_bottom() : XpColors::frame_inactive();
	// Inner bands first, so the outer ones paint over corners the way XP's shadows do.
	for (int depth = (int)XpMetrics::FRAME - 1; depth > -1; depth--) {
		p_canvas->draw_rect(Rect2(0, (double)p_size.y - 1 - depth, p_size.x, 1), right_bottom[depth]);
		p_canvas->draw_rect(Rect2((double)p_size.x - 1 - depth, 0, 1, p_size.y), right_bottom[depth]);
		p_canvas->draw_rect(Rect2(depth, 0, 1, p_size.y), left[depth]);
	}
}

void XpWindowFrame::_bind_methods() {
	ClassDB::bind_static_method("XpWindowFrame", D_METHOD("draw", "canvas", "size", "active", "background"), &XpWindowFrame::draw, DEFVAL(Color(0, 0, 0, 0)));
}

} // namespace godot
