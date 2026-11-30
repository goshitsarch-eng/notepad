#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {

// Luna (Windows XP blue) colours, with a dark variant. Light values come from the Luna theme
// and the measured reference used by the earlier clone. Dark values are a slate-grey
// version of the same roles.
//
// dark is switched by the view model (XpColors.set_dark). Controls read the colours when they
// draw, so they pick up the change when the screen asks them to draw again.
class XpColors : public RefCounted {
	GDCLASS(XpColors, RefCounted)

public:
	// True while Dark Mode is on (was the static var dark).
	static bool get_dark();
	static void set_dark(bool p_value);

	// A colour from an 0xAARRGGBB number.
	static Color argb(int64_t p_value);

	static Color face() { return _pick(0xFFECE9D8, 0xFF2D2D30); }
	static Color paper() { return _pick(0xFFFFFFFF, 0xFF1E1E1E); }
	static Color text() { return _pick(0xFF000000, 0xFFE6E6E6); }
	static Color gray_text() { return _pick(0xFFACA899, 0xFF7A7A7A); }
	static Color highlight() { return _pick(0xFF316AC5, 0xFF2F5F9E); }
	static Color highlight_text() { return argb(0xFFFFFFFF); }
	static Color edit_border() { return _pick(0xFF7F9DB9, 0xFF4A4A52); }
	static Color rule_dark() { return _pick(0xFFACA899, 0xFF4A4A52); }
	static Color rule_light() { return _pick(0xFFFFFFFF, 0xFF3A3A40); }
	static Color menu_border() { return _pick(0xFF919B9C, 0xFF5A5A62); }
	static Color menu_shadow() { return _pick(0x4D000000, 0x66000000); }
	static Color scroll_track() { return _pick(0xFFFBFBF9, 0xFF252527); }
	static Color scroll_button() { return _pick(0xFFECEBE5, 0xFF3E3E42); }
	static Color scroll_arrow() { return _pick(0xFFC9C9C2, 0xFFB5B5B5); }
	static Color thumb_border() { return _pick(0xFF8DA4CE, 0xFF6F6F75); }
	static Color button_border() { return _pick(0xFF003C74, 0xFF5C5C63); }
	static Color button_default_ring() { return argb(0xFF3C8FFD); }
	static Color button_hover_ring() { return argb(0xFFFBC761); }
	static Color button_focus_ring() { return argb(0xFF98B8EA); }
	static Color check_mark() { return _pick(0xFF21A121, 0xFF5FB8FF); }
	static Color box_border() { return argb(0xFF8E8F8F); }
	static Color caption_active() { return _pick(0xFF0050EE, 0xFF2A5C96); }
	static Color caption_inactive() { return _pick(0xFF7A96DF, 0xFF3A4250); }
	static Color caption_hover() { return _pick(0xFF3F7DF6, 0xFF3A6FB0); }
	static Color caption_pressed() { return _pick(0xFF003DD7, 0xFF1B3354); }
	static Color close_button() { return argb(0xFFD3552F); }
	static Color close_button_hover() { return argb(0xFFE8704C); }
	static Color close_button_pressed() { return argb(0xFFB8421F); }
	static Color button_glyph_edge() { return argb(0xB3FFFFFF); }
	static Color title_shadow() { return _pick(0xFF0F1089, 0xFF0B1A30); }
	static Color title_inactive_text() { return _pick(0xFFD8E4F8, 0xFFB9C2CF); }

	// Window frame bands, outermost first: left edge.
	static TypedArray<Color> frame_left();
	// Window frame bands, outermost first: right and bottom edges.
	static TypedArray<Color> frame_right_bottom();
	static TypedArray<Color> frame_inactive();

protected:
	static void _bind_methods();

private:
	static Color _pick(int64_t p_light, int64_t p_dark_value) { return argb(get_dark() ? p_dark_value : p_light); }
	static TypedArray<Color> _list(int64_t p_a, int64_t p_b, int64_t p_c, int64_t p_d);
};

} // namespace godot
