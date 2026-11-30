#include "ui/core/xp_group_box.h"

#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"

namespace godot {

XpGroupBox::XpGroupBox() {
	set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
}

XpGroupBox *XpGroupBox::create(const String &p_group_legend, Control *p_content) {
	XpGroupBox *box = memnew(XpGroupBox);
	box->legend = p_group_legend;
	if (p_content != nullptr) {
		box->_content = p_content->get_instance_id();
		box->add_child(p_content);
	}
	return box;
}

Control *XpGroupBox::_content_control() const {
	if (_content.is_null()) {
		return nullptr;
	}
	return Object::cast_to<Control>(ObjectDB::get_instance(_content));
}

Dictionary XpGroupBox::accessibility_info() {
	Dictionary info;
	info["role"] = "group";
	info["name"] = legend;
	return info;
}

void XpGroupBox::xp_theme_changed() {
	queue_redraw();
}

Vector2 XpGroupBox::_get_minimum_size() const {
	const Control *content = _content_control();
	const Vector2 inner = content != nullptr ? content->get_combined_minimum_size() : Vector2();
	return Vector2((double)inner.x + 16.0, (double)inner.y + 8.0 + 14.0 + 8.0);
}

void XpGroupBox::_notification(int p_what) {
	if (p_what == NOTIFICATION_SORT_CHILDREN && _content_control() != nullptr) {
		const Vector2 size = get_size();
		fit_child_in_rect(_content_control(), Rect2(8, 8 + 14, (double)size.x - 16, (double)size.y - 8 - 14 - 8));
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void XpGroupBox::_draw() {
	const Vector2 size = get_size();
	XpDraw::border(this, Rect2(0, 8, size.x, (double)size.y - 8), XpColors::rule_dark());
	const double width = XpDraw::text_width(legend);
	const double height = XpFonts::ui()->get_height(XpFonts::ui_size());
	draw_rect(Rect2(6, 8 - height / 2.0, width + 4, height), XpColors::face());
	XpDraw::text(this, Vector2(8, 8.0 - height / 2.0), legend, XpColors::text());
}

void XpGroupBox::_bind_methods() {
	ClassDB::bind_static_method("XpGroupBox", D_METHOD("create", "group_legend", "content"), &XpGroupBox::create, DEFVAL(""), DEFVAL(Variant()));
	ClassDB::bind_method(D_METHOD("get_legend"), &XpGroupBox::get_legend);
	ClassDB::bind_method(D_METHOD("set_legend", "value"), &XpGroupBox::set_legend);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpGroupBox::accessibility_info);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpGroupBox::xp_theme_changed);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "legend"), "set_legend", "get_legend");
}

} // namespace godot
