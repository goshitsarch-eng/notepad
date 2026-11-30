#include "ui/core/ui.h"

#include <godot_cpp/classes/box_container.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/core/math.hpp>

#include "ui/theme/xp_fonts.h"

namespace godot {

namespace {
void add_children(Node *p_parent, const Array &p_children) {
	for (int64_t index = 0; index < p_children.size(); index++) {
		p_parent->add_child(Object::cast_to<Node>(p_children[index]));
	}
}
} // namespace

VBoxContainer *Ui::vbox(const Array &p_children, int p_separation) {
	VBoxContainer *box = memnew(VBoxContainer);
	box->add_theme_constant_override("separation", p_separation);
	box->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	add_children(box, p_children);
	return box;
}

HBoxContainer *Ui::hbox(const Array &p_children, int p_separation) {
	HBoxContainer *box = memnew(HBoxContainer);
	box->add_theme_constant_override("separation", p_separation);
	box->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	add_children(box, p_children);
	return box;
}

Control *Ui::spacer(double p_width, double p_height) {
	Control *room = memnew(Control);
	room->set_custom_minimum_size(Vector2(p_width, p_height));
	room->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	return room;
}

Control *Ui::expand(Control *p_control, double p_ratio) {
	p_control->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	p_control->set_stretch_ratio(p_ratio);
	return p_control;
}

Control *Ui::expand_vertically(Control *p_control) {
	p_control->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	return p_control;
}

XpLabel *Ui::label(const String &p_content, bool p_bold) {
	return XpLabel::create(p_content, p_bold);
}

XpLabel *Ui::wrapped_label(const String &p_content, double p_width, bool p_bold) {
	XpLabel *wrapped = XpLabel::create(p_content, p_bold);
	wrapped->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	const Ref<Font> font = p_bold ? XpFonts::ui_bold() : XpFonts::ui();
	const Vector2 measured = font->get_multiline_string_size(
			p_content, HORIZONTAL_ALIGNMENT_LEFT, p_width, XpFonts::ui_size());
	wrapped->set_custom_minimum_size(Vector2(p_width, Math::ceil((double)measured.y)));
	return wrapped;
}

Control *Ui::centered(Control *p_control) {
	Array children;
	children.push_back(p_control);
	HBoxContainer *row = hbox(children);
	row->set_alignment(BoxContainer::ALIGNMENT_CENTER);
	return row;
}

HBoxContainer *Ui::right_aligned(const Array &p_children, int p_separation) {
	HBoxContainer *row = hbox(p_children, p_separation);
	row->set_alignment(BoxContainer::ALIGNMENT_END);
	return row;
}

VBoxContainer *Ui::captioned(const String &p_caption, Control *p_control) {
	Array children;
	children.push_back(label(p_caption));
	children.push_back(spacer(0, 4));
	children.push_back(p_control);
	return vbox(children);
}

void Ui::anchor(Control *p_control, const Vector4 &p_anchors, const Vector4 &p_offsets) {
	// Set through the properties, exactly as the GDScript assignments did.
	p_control->set("anchor_left", p_anchors.x);
	p_control->set("anchor_top", p_anchors.y);
	p_control->set("anchor_right", p_anchors.z);
	p_control->set("anchor_bottom", p_anchors.w);
	p_control->set("offset_left", p_offsets.x);
	p_control->set("offset_top", p_offsets.y);
	p_control->set("offset_right", p_offsets.z);
	p_control->set("offset_bottom", p_offsets.w);
}

void Ui::_bind_methods() {
	const StringName c = "Ui";
	ClassDB::bind_static_method(c, D_METHOD("vbox", "children", "separation"), &Ui::vbox, DEFVAL(Array()), DEFVAL(0));
	ClassDB::bind_static_method(c, D_METHOD("hbox", "children", "separation"), &Ui::hbox, DEFVAL(Array()), DEFVAL(0));
	ClassDB::bind_static_method(c, D_METHOD("spacer", "width", "height"), &Ui::spacer, DEFVAL(0.0));
	ClassDB::bind_static_method(c, D_METHOD("expand", "control", "ratio"), &Ui::expand, DEFVAL(1.0));
	ClassDB::bind_static_method(c, D_METHOD("expand_vertically", "control"), &Ui::expand_vertically);
	ClassDB::bind_static_method(c, D_METHOD("label", "content", "bold"), &Ui::label, DEFVAL(false));
	ClassDB::bind_static_method(c, D_METHOD("wrapped_label", "content", "width", "bold"), &Ui::wrapped_label, DEFVAL(false));
	ClassDB::bind_static_method(c, D_METHOD("centered", "control"), &Ui::centered);
	ClassDB::bind_static_method(c, D_METHOD("right_aligned", "children", "separation"), &Ui::right_aligned, DEFVAL(6));
	ClassDB::bind_static_method(c, D_METHOD("captioned", "caption", "control"), &Ui::captioned);
	ClassDB::bind_static_method(c, D_METHOD("anchor", "control", "anchors", "offsets"), &Ui::anchor);
}

} // namespace godot
