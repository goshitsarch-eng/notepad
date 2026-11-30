#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// One row in the Open or Save As file list.
class DirectoryEntry : public RefCounted {
	GDCLASS(DirectoryEntry, RefCounted)

public:
	String name;
	String path;
	bool is_directory = false;
	int64_t size = 0;
	// Seconds since the epoch, in the local time zone's own terms: see modified_moment().
	int64_t modified_unix = 0;

	// GDScript: DirectoryEntry.create(name, path, is_directory, size, modified_unix).
	static Ref<DirectoryEntry> create(const String &p_name = "", const String &p_path = "", bool p_is_directory = false,
			int64_t p_size = 0, int64_t p_modified_unix = 0);

	// The modification time as a local datetime dictionary, for display.
	Dictionary modified_moment() const;

	String get_name() const { return name; }
	void set_name(const String &p_v) { name = p_v; }
	String get_path() const { return path; }
	void set_path(const String &p_v) { path = p_v; }
	bool get_is_directory() const { return is_directory; }
	void set_is_directory(bool p_v) { is_directory = p_v; }
	int64_t get_size() const { return size; }
	void set_size(int64_t p_v) { size = p_v; }
	int64_t get_modified_unix() const { return modified_unix; }
	void set_modified_unix(int64_t p_v) { modified_unix = p_v; }

protected:
	static void _bind_methods();
};

} // namespace godot
