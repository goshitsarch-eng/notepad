#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rid.hpp>

namespace godot {

// What the app's own controls tell assistive technology, such as a screen reader: a role, a name,
// and a state, for menus, buttons, fields, check boxes, radio buttons, lists, dialogs and the
// status bar. The engine's controls (the text editor, the text boxes, the labels, the scroll bars)
// describe themselves.
//
// Each control of the app has an accessibility_info() that answers with a Dictionary:
//   "role"       a key of roles()
//   "name"       what the control is called
//   "value"      what it holds, for a list or a box that shows a choice
//   "checked"    for a check box, a radio button or a check item: true or false
//   "selected"   for a row of a list or a menu that is chosen
//   "disabled"   true for a control that cannot be used now
//   "expanded"   true for a menu or a list that is open
//   "modal"      true for a dialog that blocks the window
//   "alert"      true for a message box, which the reader announces at once
//   "shortcut"   the keys of a menu item
//   "action"     a Callable that clicking it by assistive technology runs
//   "children"   rows, each with the same keys, for a list or a menu
// and the engine's update then passes it on through apply().
class XpAccessibility : public RefCounted {
	GDCLASS(XpAccessibility, RefCounted)

public:
	// While a dialog is open this is its host, and everything outside it is hidden from
	// assistive technology, as the window behind a dialog is. (Was the static var modal_root.)
	static Node *get_modal_root();
	static void set_modal_root(Node *p_value);

	// The role names of the info dictionaries and the engine roles they stand for (was the
	// ROLES constant).
	static Dictionary roles();

	// True when p_control lies outside the open dialog, so it should be left out.
	static bool is_hidden(Control *p_control);
	// Asks every control for a new description, as when a dialog opens or closes and the window
	// behind it is hidden or shown.
	static void refresh_all(SceneTree *p_tree);
	// Asks the engine for a new description of p_control when something about it changed,
	// which is only worth doing while a screen reader is listening.
	static void changed(Control *p_control);
	// Passes p_info to the engine as the description of p_control.
	static void apply(Control *p_control, const Dictionary &p_info);
	// Frees the rows made for the last description.
	static void release(Control *p_control);

protected:
	static void _bind_methods();

private:
	static DisplayServer::AccessibilityRole _role(const Variant &p_name);
	static void _write(const RID &p_element, const Dictionary &p_info, Control *p_control);
};

} // namespace godot
