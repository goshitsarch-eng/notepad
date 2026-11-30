#include "ui/core/menu_label.h"

#include <godot_cpp/core/math.hpp>

#include "ui/core/xp_draw.h"
#include "ui/theme/xp_fonts.h"

namespace godot {

Ref<MenuLabel> MenuLabel::parse(const String &p_raw) {
	Ref<MenuLabel> label;
	label.instantiate();
	const int64_t amp = p_raw.find("&");
	if (amp < 0 || amp == p_raw.length() - 1) {
		label->text = p_raw;
		return label;
	}
	label->text = p_raw.substr(0, amp) + p_raw.substr(amp + 1);
	label->mnemonic_index = (int)amp;
	return label;
}

String MenuLabel::mnemonic() const {
	if (mnemonic_index < 0) {
		return "";
	}
	return text.substr(mnemonic_index, 1).to_lower();
}

void MenuLabel::draw(CanvasItem *p_canvas, const Vector2 &p_top_left, const Color &p_color, bool p_underline) const {
	XpDraw::text(p_canvas, p_top_left, text, p_color);
	if (p_underline && mnemonic_index >= 0) {
		const double before = XpDraw::text_width(text.substr(0, mnemonic_index));
		const double width = XpDraw::text_width(text.substr(mnemonic_index, 1));
		const double y = Math::floor((double)p_top_left.y + (double)XpFonts::ui()->get_ascent(XpFonts::ui_size())) + 2.0;
		p_canvas->draw_rect(Rect2((double)p_top_left.x + before, y, width, 1), p_color);
	}
}

void MenuLabel::_bind_methods() {
	ClassDB::bind_static_method("MenuLabel", D_METHOD("parse", "raw"), &MenuLabel::parse);
	ClassDB::bind_method(D_METHOD("mnemonic"), &MenuLabel::mnemonic);
	ClassDB::bind_method(D_METHOD("draw", "canvas", "top_left", "color", "underline"), &MenuLabel::draw);
	ClassDB::bind_method(D_METHOD("get_text"), &MenuLabel::get_text);
	ClassDB::bind_method(D_METHOD("set_text", "value"), &MenuLabel::set_text);
	ClassDB::bind_method(D_METHOD("get_mnemonic_index"), &MenuLabel::get_mnemonic_index);
	ClassDB::bind_method(D_METHOD("set_mnemonic_index", "value"), &MenuLabel::set_mnemonic_index);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "text"), "set_text", "get_text");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "mnemonic_index"), "set_mnemonic_index", "get_mnemonic_index");
}

} // namespace godot
