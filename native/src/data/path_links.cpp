#include "data/path_links.h"

#include <godot_cpp/classes/dir_access.hpp>

namespace godot {

String PathLinks::resolve(const String &p_path) {
	String current = p_path;
	for (int hop = 0; hop < 40; hop++) {
		Ref<DirAccess> folder = DirAccess::open(current.get_base_dir());
		if (folder.is_null() || !folder->is_link(current)) {
			return current;
		}
		String target = folder->read_link(current);
		if (target.is_empty()) {
			return current;
		}
		current = target.is_absolute_path() ? target : current.get_base_dir().path_join(target);
	}
	return current;
}

void PathLinks::_bind_methods() {
	ClassDB::bind_static_method("PathLinks", D_METHOD("resolve", "path"), &PathLinks::resolve);
}

} // namespace godot
