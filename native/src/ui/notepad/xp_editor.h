#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "ui/notepad/xp_text_edit.h"

namespace godot {

// The XP edit control's frame: a white, bordered text area. The text, its scroll bars and
// the wrapping come from the engine's TextEdit, which shows a vertical scroll bar when the
// text overflows that way and a horizontal one when word wrap is off. This adds the border
// and the face-coloured box in the corner where the two bars meet.
class XpEditor : public Control {
	GDCLASS(XpEditor, Control)

public:
	XpEditor();
	~XpEditor();
	// GDScript: XpEditor.create(control) (was XpEditor.new(control)). XpEditor.new() still
	// gives a frame without a text control.
	static XpEditor *create(XpTextEdit *p_control = nullptr);

	XpTextEdit *get_text_edit() const { return text_edit; }
	void set_text_edit(XpTextEdit *p_value) { text_edit = p_value; }

	void xp_theme_changed();
	// The frame is an unnamed group, and the engine's text control inside it carries the name
	// "Text editor". While a dialog is open the whole frame is hidden, and the text with it.
	Dictionary accessibility_info();

	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	XpTextEdit *text_edit = nullptr;
	Control *_corner = nullptr;
	// The scroll bar of a large document, which stands in for the control's own: that one
	// reaches only the window.
	VScrollBar *_document_bar = nullptr;
	ObjectID _document_bar_id;
	bool _updating_bar = false;

	void _attach(XpTextEdit *p_control);
	void _draw_corner();
	void _update_corner();
	void _on_windowed_changed(bool p_active);
	void _sync_document_bar();
	void _on_document_bar_changed(double p_value);
};

} // namespace godot
