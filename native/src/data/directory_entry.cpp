#include "data/directory_entry.h"

#include <godot_cpp/classes/time.hpp>

namespace godot {

Ref<DirectoryEntry> DirectoryEntry::create(const String &p_name, const String &p_path, bool p_is_directory, int64_t p_size, int64_t p_modified_unix) {
	Ref<DirectoryEntry> entry;
	entry.instantiate();
	entry->name = p_name;
	entry->path = p_path;
	entry->is_directory = p_is_directory;
	entry->size = p_size;
	entry->modified_unix = p_modified_unix;
	return entry;
}

Dictionary DirectoryEntry::modified_moment() const {
	int64_t offset = (int64_t)Time::get_singleton()->get_time_zone_from_system().get("bias", 0) * 60;
	return Time::get_singleton()->get_datetime_dict_from_unix_time(modified_unix + offset);
}

void DirectoryEntry::_bind_methods() {
	ClassDB::bind_static_method("DirectoryEntry", D_METHOD("create", "entry_name", "entry_path", "entry_is_directory", "entry_size", "entry_modified_unix"), &DirectoryEntry::create, DEFVAL(""), DEFVAL(""), DEFVAL(false), DEFVAL(0), DEFVAL(0));
	ClassDB::bind_method(D_METHOD("modified_moment"), &DirectoryEntry::modified_moment);
	ClassDB::bind_method(D_METHOD("get_name"), &DirectoryEntry::get_name);
	ClassDB::bind_method(D_METHOD("set_name", "name"), &DirectoryEntry::set_name);
	ClassDB::bind_method(D_METHOD("get_path"), &DirectoryEntry::get_path);
	ClassDB::bind_method(D_METHOD("set_path", "path"), &DirectoryEntry::set_path);
	ClassDB::bind_method(D_METHOD("get_is_directory"), &DirectoryEntry::get_is_directory);
	ClassDB::bind_method(D_METHOD("set_is_directory", "is_directory"), &DirectoryEntry::set_is_directory);
	ClassDB::bind_method(D_METHOD("get_size"), &DirectoryEntry::get_size);
	ClassDB::bind_method(D_METHOD("set_size", "size"), &DirectoryEntry::set_size);
	ClassDB::bind_method(D_METHOD("get_modified_unix"), &DirectoryEntry::get_modified_unix);
	ClassDB::bind_method(D_METHOD("set_modified_unix", "modified_unix"), &DirectoryEntry::set_modified_unix);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "name"), "set_name", "get_name");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "path"), "set_path", "get_path");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_directory"), "set_is_directory", "get_is_directory");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "size"), "set_size", "get_size");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "modified_unix"), "set_modified_unix", "get_modified_unix");
}

} // namespace godot
