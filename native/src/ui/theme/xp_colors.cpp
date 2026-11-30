#include "ui/theme/xp_colors.h"

namespace godot {

namespace {
bool dark_mode = false;
} // namespace

bool XpColors::get_dark() {
	return dark_mode;
}

void XpColors::set_dark(bool p_value) {
	dark_mode = p_value;
}

Color XpColors::argb(int64_t p_value) {
	// GDScript divided in double precision; the Color then holds floats.
	return Color(
			(float)((double)((p_value >> 16) & 0xFF) / 255.0),
			(float)((double)((p_value >> 8) & 0xFF) / 255.0),
			(float)((double)(p_value & 0xFF) / 255.0),
			(float)((double)((p_value >> 24) & 0xFF) / 255.0));
}

TypedArray<Color> XpColors::_list(int64_t p_a, int64_t p_b, int64_t p_c, int64_t p_d) {
	TypedArray<Color> list;
	list.push_back(argb(p_a));
	list.push_back(argb(p_b));
	list.push_back(argb(p_c));
	list.push_back(argb(p_d));
	return list;
}

TypedArray<Color> XpColors::frame_left() {
	if (get_dark()) {
		return _list(0xFF0C2442, 0xFF17375F, 0xFF245385, 0xFF1B4070);
	}
	return _list(0xFF0019CF, 0xFF0831D9, 0xFF166AEE, 0xFF0855DD);
}

TypedArray<Color> XpColors::frame_right_bottom() {
	if (get_dark()) {
		return _list(0xFF081A30, 0xFF0F2B4D, 0xFF1D4A7E, 0xFF2A5D93);
	}
	return _list(0xFF00138C, 0xFF001EA1, 0xFF003DDD, 0xFF0048F1);
}

TypedArray<Color> XpColors::frame_inactive() {
	if (get_dark()) {
		return _list(0xFF3A4250, 0xFF4B5563, 0xFF5A6474, 0xFF6B7689);
	}
	return _list(0xFF7A96DF, 0xFFA2B8EA, 0xFFBFD0F2, 0xFFD8E4F8);
}

void XpColors::_bind_methods() {
	const StringName c = "XpColors";
	ClassDB::bind_static_method(c, D_METHOD("get_dark"), &XpColors::get_dark);
	ClassDB::bind_static_method(c, D_METHOD("set_dark", "value"), &XpColors::set_dark);
	ClassDB::bind_static_method(c, D_METHOD("argb", "value"), &XpColors::argb);
	ClassDB::bind_static_method(c, D_METHOD("face"), &XpColors::face);
	ClassDB::bind_static_method(c, D_METHOD("paper"), &XpColors::paper);
	ClassDB::bind_static_method(c, D_METHOD("text"), &XpColors::text);
	ClassDB::bind_static_method(c, D_METHOD("gray_text"), &XpColors::gray_text);
	ClassDB::bind_static_method(c, D_METHOD("highlight"), &XpColors::highlight);
	ClassDB::bind_static_method(c, D_METHOD("highlight_text"), &XpColors::highlight_text);
	ClassDB::bind_static_method(c, D_METHOD("edit_border"), &XpColors::edit_border);
	ClassDB::bind_static_method(c, D_METHOD("rule_dark"), &XpColors::rule_dark);
	ClassDB::bind_static_method(c, D_METHOD("rule_light"), &XpColors::rule_light);
	ClassDB::bind_static_method(c, D_METHOD("menu_border"), &XpColors::menu_border);
	ClassDB::bind_static_method(c, D_METHOD("menu_shadow"), &XpColors::menu_shadow);
	ClassDB::bind_static_method(c, D_METHOD("scroll_track"), &XpColors::scroll_track);
	ClassDB::bind_static_method(c, D_METHOD("scroll_button"), &XpColors::scroll_button);
	ClassDB::bind_static_method(c, D_METHOD("scroll_arrow"), &XpColors::scroll_arrow);
	ClassDB::bind_static_method(c, D_METHOD("thumb_border"), &XpColors::thumb_border);
	ClassDB::bind_static_method(c, D_METHOD("button_border"), &XpColors::button_border);
	ClassDB::bind_static_method(c, D_METHOD("button_default_ring"), &XpColors::button_default_ring);
	ClassDB::bind_static_method(c, D_METHOD("button_hover_ring"), &XpColors::button_hover_ring);
	ClassDB::bind_static_method(c, D_METHOD("button_focus_ring"), &XpColors::button_focus_ring);
	ClassDB::bind_static_method(c, D_METHOD("check_mark"), &XpColors::check_mark);
	ClassDB::bind_static_method(c, D_METHOD("box_border"), &XpColors::box_border);
	ClassDB::bind_static_method(c, D_METHOD("caption_active"), &XpColors::caption_active);
	ClassDB::bind_static_method(c, D_METHOD("caption_inactive"), &XpColors::caption_inactive);
	ClassDB::bind_static_method(c, D_METHOD("caption_hover"), &XpColors::caption_hover);
	ClassDB::bind_static_method(c, D_METHOD("caption_pressed"), &XpColors::caption_pressed);
	ClassDB::bind_static_method(c, D_METHOD("close_button"), &XpColors::close_button);
	ClassDB::bind_static_method(c, D_METHOD("close_button_hover"), &XpColors::close_button_hover);
	ClassDB::bind_static_method(c, D_METHOD("close_button_pressed"), &XpColors::close_button_pressed);
	ClassDB::bind_static_method(c, D_METHOD("button_glyph_edge"), &XpColors::button_glyph_edge);
	ClassDB::bind_static_method(c, D_METHOD("title_shadow"), &XpColors::title_shadow);
	ClassDB::bind_static_method(c, D_METHOD("title_inactive_text"), &XpColors::title_inactive_text);
	ClassDB::bind_static_method(c, D_METHOD("frame_left"), &XpColors::frame_left);
	ClassDB::bind_static_method(c, D_METHOD("frame_right_bottom"), &XpColors::frame_right_bottom);
	ClassDB::bind_static_method(c, D_METHOD("frame_inactive"), &XpColors::frame_inactive);
}

} // namespace godot
