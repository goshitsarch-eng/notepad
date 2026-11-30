#pragma once

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/array.hpp>

namespace godot {

// Drawing helpers shared by the app's controls. All of them draw onto a CanvasItem while it
// is in its draw callback.
class XpDraw : public RefCounted {
	GDCLASS(XpDraw, RefCounted)

public:
	// True while the keyboard was the last input, so focus cues are drawn. A click turns it
	// off, as the dotted focus rectangle of XP shows only while the keyboard is in use.
	// (Was the static var keyboard_active.)
	static bool get_keyboard_active();
	static void set_keyboard_active(bool p_value);

	// Draws p_content with its top left at p_top_left.
	static void text(CanvasItem *p_canvas, const Vector2 &p_top_left, const String &p_content, const Color &p_color,
			const Ref<Font> &p_font = Ref<Font>(), int p_size = 0);
	// Draws p_content so that it is centred vertically in p_box, starting at its left.
	static void text_in(CanvasItem *p_canvas, const Rect2 &p_box, const String &p_content, const Color &p_color,
			const Ref<Font> &p_font = Ref<Font>(), int p_size = 0, int p_align_x = HORIZONTAL_ALIGNMENT_LEFT);
	static double text_width(const String &p_content, const Ref<Font> &p_font = Ref<Font>(), int p_size = 0);
	// p_content shortened with an ellipsis to fit in p_width, as a list shows a long name.
	static String fit(const String &p_content, double p_width, const Ref<Font> &p_font = Ref<Font>(), int p_size = 0);
	// One-pixel border round p_rect, drawn inside it.
	static void border(CanvasItem *p_canvas, const Rect2 &p_rect, const Color &p_color);
	// A rounded box with a one-pixel border and a vertical gradient fill.
	static void gradient_box(CanvasItem *p_canvas, const Rect2 &p_rect, int p_radius, const Color &p_border_color, const Array &p_gradient);
	// The dotted rectangle XP draws round the control that has keyboard focus: one pixel on,
	// one off, just outside p_box.
	static void focus_cue(CanvasItem *p_canvas, const Rect2 &p_box, const Color &p_color);
	// The 13 by 13 box of a check box or a radio button, with its gradient and border.
	static Ref<Texture2D> box_texture(bool p_circle);

	// Drops the cached box textures; called as the extension unloads.
	static void release_statics();

protected:
	static void _bind_methods();
};

} // namespace godot
