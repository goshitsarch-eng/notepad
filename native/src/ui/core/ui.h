#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/vector4.hpp>

#include "ui/core/xp_label.h"

namespace godot {

// Small builders for the layouts of the dialogs, which are made in code.
class Ui : public RefCounted {
	GDCLASS(Ui, RefCounted)

public:
	static VBoxContainer *vbox(const Array &p_children = Array(), int p_separation = 0);
	static HBoxContainer *hbox(const Array &p_children = Array(), int p_separation = 0);
	// Empty room of a fixed size.
	static Control *spacer(double p_width, double p_height = 0.0);
	// Makes p_control take the room left over in its row or column, in proportion to p_ratio
	// when several do.
	static Control *expand(Control *p_control, double p_ratio = 1.0);
	static Control *expand_vertically(Control *p_control);
	static XpLabel *label(const String &p_content, bool p_bold = false);
	// A label that wraps at p_width, with its height worked out from the text, because an
	// engine label cannot say how tall it is before it is laid out.
	static XpLabel *wrapped_label(const String &p_content, double p_width, bool p_bold = false);
	// Centres a row of controls.
	static Control *centered(Control *p_control);
	// Puts a row of controls at the right.
	static HBoxContainer *right_aligned(const Array &p_children, int p_separation = 6);
	// A caption above a control, with 4 pixels between them.
	static VBoxContainer *captioned(const String &p_caption, Control *p_control);
	// Pins p_control inside its parent: p_anchors are the left, top, right and bottom anchors
	// (0 to 1), and p_offsets the distances from them in pixels. The engine keeps the control
	// there when the parent changes size, which a layout done in a resize notification cannot
	// promise for a control that has only just been added.
	static void anchor(Control *p_control, const Vector4 &p_anchors, const Vector4 &p_offsets);

protected:
	static void _bind_methods();
};

} // namespace godot
