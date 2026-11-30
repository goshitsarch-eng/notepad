#pragma once

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/texture2d.hpp>

namespace godot {

// Icons drawn with canvas primitives. They evoke the XP shell icons without copying them.
class XpIcons : public RefCounted {
	GDCLASS(XpIcons, RefCounted)

public:
	// Bound as INFORMATION, WARNING and ERROR; the C++ names avoid the ERROR macro of Windows.
	enum MessageKind {
		MESSAGE_INFORMATION,
		MESSAGE_WARNING,
		MESSAGE_ERROR,
	};

	// The application icon (res://icon.svg), scaled cleanly to p_pixel_size by p_pixel_size
	// pixels for Help > About Notepad.
	static Ref<Texture2D> app_icon_texture(int p_pixel_size = 32);
	// Draws the application icon at p_origin with side length p_size.
	static void draw_app_icon(CanvasItem *p_canvas, const Vector2 &p_origin, double p_size = 32.0);
	// A notepad: a ruled page with a blue binding. Drawn on a 16 by 16 grid, scaled to p_size.
	static void draw_notepad(CanvasItem *p_canvas, const Vector2 &p_origin, double p_size);
	// A yellow folder on a 16 by 16 grid.
	static void draw_folder(CanvasItem *p_canvas, const Vector2 &p_origin, double p_size = 16.0);
	// A plain document page with a folded corner, on a 16 by 16 grid.
	static void draw_document(CanvasItem *p_canvas, const Vector2 &p_origin, double p_size = 16.0);
	// The 32 by 32 icon at the left of a message box.
	static void draw_message(CanvasItem *p_canvas, const Vector2 &p_origin, int p_kind);
	// The edge decoration at the bottom right of a window with a status bar, on a 13 by 13 grid.
	static void draw_size_grip(CanvasItem *p_canvas, const Vector2 &p_origin);

	// Drops the cached icons; called as the extension unloads.
	static void release_statics();

protected:
	static void _bind_methods();
};

} // namespace godot

VARIANT_ENUM_CAST(XpIcons::MessageKind);
