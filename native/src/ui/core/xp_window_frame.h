#pragma once

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// The 4px Luna window frame, painted under the content so that opaque content such as the
// caption covers it where XP does.
class XpWindowFrame : public RefCounted {
	GDCLASS(XpWindowFrame, RefCounted)

public:
	// Paints the frame bands on p_canvas over a rectangle of p_size. With a p_background, that
	// colour is painted first, for a window whose body is not opaque, such as a dialog.
	static void draw(CanvasItem *p_canvas, const Vector2 &p_size, bool p_active, const Color &p_background = Color(0, 0, 0, 0));

protected:
	static void _bind_methods();
};

} // namespace godot
