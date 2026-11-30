#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {

// One entry in the "Files of type" list of the Open and Save As dialogs.
class FileTypeFilter : public RefCounted {
	GDCLASS(FileTypeFilter, RefCounted)

public:
	String label;
	// Lower-case extensions including the dot. Empty matches every file.
	PackedStringArray extensions;

	// GDScript: FileTypeFilter.create(label, extensions); FileTypeFilter.new() gives an empty one.
	static Ref<FileTypeFilter> create(const String &p_label = "", const PackedStringArray &p_extensions = PackedStringArray());

	bool matches(const String &p_file_name) const;
	bool equals(const Ref<FileTypeFilter> &p_other) const;

	// The same object every time, as the GDScript static vars kept it.
	static Ref<FileTypeFilter> text_documents();
	static Ref<FileTypeFilter> all_files();
	// Drops the shared filters when the extension unloads.
	static void cleanup();

	String get_label() const { return label; }
	void set_label(const String &p_v) { label = p_v; }
	PackedStringArray get_extensions() const { return extensions; }
	void set_extensions(const PackedStringArray &p_v) { extensions = p_v; }

protected:
	static void _bind_methods();
};

} // namespace godot
