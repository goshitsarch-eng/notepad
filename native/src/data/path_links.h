#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// Symbolic links, which Godot can read but does not follow when it writes.
class PathLinks : public RefCounted {
	GDCLASS(PathLinks, RefCounted)

public:
	// Follows symbolic links to the file they name, so that saving updates the target and keeps
	// the link. A path that is not a link comes back as it is.
	static String resolve(const String &p_path);

protected:
	static void _bind_methods();
};

} // namespace godot
