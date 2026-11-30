#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>
#include <godot_cpp/variant/array.hpp>

#include "domain/file_error.h"
#include "domain/file_filter.h"
#include "domain/result.h"

namespace godot {

// Access to folders for the file dialogs. Tests replace it with a fake that overrides the
// underscored virtual methods.
class FileSystemService : public RefCounted {
	GDCLASS(FileSystemService, RefCounted)

public:
	String home_directory();
	bool file_exists(const String &p_path);
	bool directory_exists(const String &p_path);
	// Folders first, then matching files, each sorted by name. Hidden entries are skipped,
	// and so is any single entry that cannot be read. Fails with a FileError when the
	// folder itself cannot be listed, so the dialog can say why instead of showing nothing.
	// On success the value is an Array of DirectoryEntry.
	Ref<Result> list_directory(const String &p_directory, const Ref<FileTypeFilter> &p_filter);

	GDVIRTUAL0R(String, _home_directory)
	GDVIRTUAL1R(bool, _file_exists, String)
	GDVIRTUAL1R(bool, _directory_exists, String)
	GDVIRTUAL2R(Ref<Result>, _list_directory, String, Ref<FileTypeFilter>)

protected:
	static void _bind_methods();

private:
	static Ref<FileError> _open_failure(const String &p_directory, int64_t p_code);
	static Array _sorted(const Array &p_entries);
};

} // namespace godot
