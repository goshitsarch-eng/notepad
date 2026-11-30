#include "domain/header_footer_line.h"

namespace godot {

Ref<HeaderFooterLine> HeaderFooterLine::create(const String &p_left, const String &p_center, const String &p_right) {
	Ref<HeaderFooterLine> line;
	line.instantiate();
	line->left = p_left;
	line->center = p_center;
	line->right = p_right;
	return line;
}

void HeaderFooterLine::_bind_methods() {
	ClassDB::bind_static_method("HeaderFooterLine", D_METHOD("create", "left_text", "center_text", "right_text"), &HeaderFooterLine::create, DEFVAL(""), DEFVAL(""), DEFVAL(""));
	ClassDB::bind_method(D_METHOD("is_empty"), &HeaderFooterLine::is_empty);
	ClassDB::bind_method(D_METHOD("get_left"), &HeaderFooterLine::get_left);
	ClassDB::bind_method(D_METHOD("set_left", "left"), &HeaderFooterLine::set_left);
	ClassDB::bind_method(D_METHOD("get_center"), &HeaderFooterLine::get_center);
	ClassDB::bind_method(D_METHOD("set_center", "center"), &HeaderFooterLine::set_center);
	ClassDB::bind_method(D_METHOD("get_right"), &HeaderFooterLine::get_right);
	ClassDB::bind_method(D_METHOD("set_right", "right"), &HeaderFooterLine::set_right);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "left"), "set_left", "get_left");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "center"), "set_center", "get_center");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "right"), "set_right", "get_right");
}

} // namespace godot
