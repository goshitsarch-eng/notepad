#include "ui/core/xp_label.h"

#include <godot_cpp/classes/style_box_empty.hpp>

#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"

namespace godot {

XpLabel::XpLabel() {
	set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	_apply();
}

XpLabel *XpLabel::create(const String &p_content, bool p_bold_text) {
	XpLabel *label = memnew(XpLabel);
	label->set_text(p_content);
	label->bold = p_bold_text;
	label->_apply();
	return label;
}

void XpLabel::xp_theme_changed() {
	_apply();
}

void XpLabel::set_gray(bool p_value) {
	gray = p_value;
	_apply();
}

void XpLabel::_apply() {
	add_theme_font_override("font", bold ? XpFonts::ui_bold() : XpFonts::ui());
	add_theme_font_size_override("font_size", XpFonts::ui_size());
	add_theme_color_override("font_color", gray ? XpColors::gray_text() : XpColors::text());
	add_theme_constant_override("line_spacing", 0);
	// The label is as tall as its font, with no padding of its own.
	Ref<StyleBoxEmpty> empty;
	empty.instantiate();
	add_theme_stylebox_override("normal", empty);
}

void XpLabel::_bind_methods() {
	ClassDB::bind_static_method("XpLabel", D_METHOD("create", "content", "bold_text"), &XpLabel::create, DEFVAL(""), DEFVAL(false));
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpLabel::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("set_gray", "value"), &XpLabel::set_gray);
	ClassDB::bind_method(D_METHOD("get_gray"), &XpLabel::get_gray);
	ClassDB::bind_method(D_METHOD("get_bold"), &XpLabel::get_bold);
	ClassDB::bind_method(D_METHOD("_set_gray_field", "value"), &XpLabel::_set_gray_field);
	ClassDB::bind_method(D_METHOD("_set_bold_field", "value"), &XpLabel::_set_bold_field);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "gray"), "_set_gray_field", "get_gray");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "bold"), "_set_bold_field", "get_bold");
}

} // namespace godot
