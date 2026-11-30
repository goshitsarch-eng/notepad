#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// The system clipboard. Where the display server has none, as when the app is driven without
// a display, text is kept in memory instead, so copy and paste still work between the parts of
// the app.
class Clipboard : public RefCounted {
	GDCLASS(Clipboard, RefCounted)

public:
	static String get_text();
	static void set_text(const String &p_value);
	static bool has_text() { return !get_text().is_empty(); }

protected:
	static void _bind_methods();

private:
	static bool _native();
};

} // namespace godot
