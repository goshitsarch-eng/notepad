#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/xp_menu.h"
#include "ui/core/xp_menu_item.h"

namespace godot {

// The Notepad menu bar, with items, shortcuts, and enabled or checked states that follow the
// view model. Menu wording and order follow Windows XP Notepad.
class NotepadMenus : public RefCounted {
	GDCLASS(NotepadMenus, RefCounted)

public:
	// p_vm is the NotepadViewModel.
	static TypedArray<XpMenu> build(Object *p_vm);
	// The window menu, opened with Alt+Space or from the icon in the title bar. It holds the
	// commands of the minimize, maximize and close buttons, which have no keyboard route of
	// their own. Move and Size are listed as XP lists them but are not available: the window
	// is moved and sized by the window manager.
	static TypedArray<XpMenuItem> build_system_menu(Object *p_vm);
	// The editor's right-click context menu (also opened with Shift+F10 or the Menu key).
	static TypedArray<XpMenuItem> build_context_menu(Object *p_vm);

protected:
	static void _bind_methods();
};

} // namespace godot
