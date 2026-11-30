#pragma once

#include <godot_cpp/classes/container.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "ui/core/xp_button.h"
#include "ui/core/xp_caption_button.h"

namespace godot {

// An XP dialog window: a 25px title bar with a close button, the window frame, and a body.
// Dragging the title bar moves the dialog inside the Notepad window, and never so far that
// the title bar is out of reach.
class XpDialogWindow : public Container {
	GDCLASS(XpDialogWindow, Container)

public:
	static constexpr double GRAB = 48.0;

	XpDialogWindow();
	// GDScript: XpDialogWindow.create(title, width, closable) (was XpDialogWindow.new(...)).
	static XpDialogWindow *create(const String &p_dialog_title = "", double p_width = 300.0, bool p_closable = true);
	// What a GDScript subclass calls first in its _init, in place of super(title, width,
	// closable): it gives the dialog the state the constructor arguments gave it.
	void init_dialog(const String &p_dialog_title = "", double p_width = 300.0, bool p_closable = true);

	String get_title() const { return title; }
	void set_title(const String &p_value) { title = p_value; }
	double get_dialog_width() const { return dialog_width; }
	void set_dialog_width(double p_value) { dialog_width = p_value; }
	// True for a message box, which a screen reader announces as an alert.
	bool get_alert() const { return alert; }
	void set_alert(bool p_value) { alert = p_value; }
	// True for a dialog that leaves the window usable, such as Find.
	bool get_modeless() const { return modeless; }
	void set_modeless(bool p_value) { modeless = p_value; }
	Control *get_content() const;
	void _set_content_field(Control *p_value);

	// Sets what the dialog shows below its title bar.
	void set_content(Control *p_body);
	Control *title_bar() const { return _title_bar; }
	XpCaptionButton *close_button() const { return _close_button; }
	void xp_theme_changed();
	Dictionary accessibility_info();

	// Centres the dialog in an area of p_area pixels, then applies the drag. A dialog taller
	// than the window starts with its title bar at the top edge rather than above it, and a
	// dialog wider than a small window shrinks its width to fit inside the window.
	void place(const Vector2 &p_area);
	// Presses the dialog's highlighted default button when Enter is pressed on a field or list
	// that does not consume Enter itself.
	bool activate_default_button();
	// p_offset limited to the drags that leave the title bar reachable.
	Vector2 clamp_offset(const Vector2 &p_offset, const Vector2 &p_area) const;
	void drag_by(const Vector2 &p_delta, const Vector2 &p_area);
	// The size of the area the dialog is placed in: its parent's, or the viewport's. The
	// GDScript subclasses call it.
	Vector2 _area_size() const;

	Vector2 _get_minimum_size() const override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	String title;
	double dialog_width = 300.0;
	bool alert = false;
	bool modeless = false;
	ObjectID content;

	Control *_title_bar = nullptr;
	Label *_title_label = nullptr;
	XpCaptionButton *_close_button = nullptr;
	// How far the dialog has been dragged from the centre of the window.
	Vector2 _offset;
	Vector2 _drag_from;
	bool _dragging = false;
	bool _closable = true;
	double _effective_width = 0.0;

	void _add_close_button();
	void _style_title();
	void _draw_title_bar();
	void _on_close_pressed();
	XpButton *_find_default_button(Node *p_node) const;
	void _on_title_input(const Ref<InputEvent> &p_event);
};

} // namespace godot
