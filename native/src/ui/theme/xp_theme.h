#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/theme.hpp>

namespace godot {

// The engine Theme the app puts on its text editor: Luna scroll bars. It is rebuilt when
// Dark Mode changes. Everything else is drawn by the app's own controls.
class XpTheme : public RefCounted {
	GDCLASS(XpTheme, RefCounted)

public:
	// The one Theme every scroll bar of the app uses. It is filled in again, in place, when
	// Dark Mode changes, so the scroll bars that hold it follow.
	static Ref<Theme> shared();
	static void refresh();

	// Drops the shared Theme; called as the extension unloads.
	static void release_statics();

protected:
	static void _bind_methods();

private:
	static void _fill(const Ref<Theme> &p_theme);
	static void _add_scroll_bar(const Ref<Theme> &p_theme, const String &p_type, bool p_vertical);
};

} // namespace godot
