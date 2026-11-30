#include "data/file_system_service.h"

#include <vector>

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>

#include "core/async.h"
#include "data/directory_entry.h"

namespace godot {

String FileSystemService::home_directory() {
	String overridden;
	if (GDVIRTUAL_CALL(_home_directory, overridden)) {
		return overridden;
	}
	// An empty variable counts as unset: a start folder of '' lists the wrong place.
	OS *os = OS::get_singleton();
	for (const char *variable : { "USERPROFILE", "HOME" }) {
		String value = os->get_environment(variable);
		if (!value.is_empty()) {
			return value;
		}
	}
	return os->has_feature("editor") ? ProjectSettings::get_singleton()->globalize_path("res://") : os->get_executable_path().get_base_dir();
}

bool FileSystemService::file_exists(const String &p_path) {
	bool overridden = false;
	if (GDVIRTUAL_CALL(_file_exists, p_path, overridden)) {
		return overridden;
	}
	return FileAccess::file_exists(p_path);
}

bool FileSystemService::directory_exists(const String &p_path) {
	bool overridden = false;
	if (GDVIRTUAL_CALL(_directory_exists, p_path, overridden)) {
		return overridden;
	}
	return DirAccess::dir_exists_absolute(p_path);
}

Ref<Result> FileSystemService::list_directory(const String &p_directory, const Ref<FileTypeFilter> &p_filter) {
	Ref<Result> overridden;
	if (GDVIRTUAL_CALL(_list_directory, p_directory, p_filter, overridden)) {
		return overridden;
	}
	ERR_FAIL_COND_V(p_filter.is_null(), Ref<Result>());
	Ref<DirAccess> access = DirAccess::open(p_directory);
	if (access.is_null()) {
		return Result::failure(_open_failure(p_directory, DirAccess::get_open_error()));
	}
	access->set_include_hidden(false);
	access->set_include_navigational(false);
	Error listing_error = access->list_dir_begin();
	if (listing_error != OK) {
		return Result::failure(FileError::from_godot(listing_error, p_directory));
	}
	PackedStringArray names;
	// Whether the listing itself calls each entry a folder. It reads this from the directory
	// entry, following links, so it costs no system call for a plain file.
	std::vector<bool> listed_as_folder;
	String name = access->get_next();
	while (!name.is_empty()) {
		if (!name.begins_with(".")) {
			names.push_back(name);
			listed_as_folder.push_back(access->current_is_dir());
		}
		name = access->get_next();
	}
	access->list_dir_end();

	Array folders;
	Array files;
	int64_t examined = 0;
	int64_t failures = 0;
	Ref<FileError> first_failure;
	for (int64_t index = 0; index < names.size(); index++) {
		const String &entry_name = names[index];
		String path = p_directory.path_join(entry_name);
		// An entry the listing calls a folder is checked again, because in a folder without
		// the search permission the listing still says "folder" for an entry that cannot be
		// opened, and that entry is treated as a file that cannot be examined. Checking only
		// these spares a call per file, which made large folders slow to show.
		bool is_folder = listed_as_folder[index] && DirAccess::dir_exists_absolute(path);
		// A file the filter hides needs no further system call.
		if (!is_folder && !p_filter->matches(entry_name)) {
			continue;
		}
		examined += 1;
		if (is_folder) {
			folders.push_back(DirectoryEntry::create(entry_name, path, true, 0, FileAccess::get_modified_time(path)));
			continue;
		}
		if (!FileAccess::file_exists(path)) {
			// A link whose target is gone has nothing to show and is left out. Any other
			// entry that cannot be examined, most often for want of the search permission,
			// is a failure.
			if (access->is_link(path)) {
				continue;
			}
			failures += 1;
			if (first_failure.is_null()) {
				first_failure = FileError::make(
						"Its entries cannot be examined. Check the folder's permissions", path);
			}
			continue;
		}
		files.push_back(DirectoryEntry::create(
				entry_name, path, false, FileAccess::get_size(path), FileAccess::get_modified_time(path)));
	}
	// A folder whose names can be read but whose entries cannot be examined at all, such
	// as one without the search permission, is not empty. Say so, as for a folder that
	// cannot be listed. A single bad entry among good ones is skipped quietly.
	if (first_failure.is_valid() && failures == examined) {
		return Result::failure(first_failure);
	}
	Array listing = _sorted(folders);
	listing.append_array(_sorted(files));
	return Result::success(listing);
}

// Why a folder could not be opened. DirAccess.open answers ERR_INVALID_PARAMETER for every
// cause, so the cause is looked up: a folder that is there but cannot be opened is a matter
// of permission, a file is not a folder, and anything else is not found.
Ref<FileError> FileSystemService::_open_failure(const String &p_directory, int64_t p_code) {
	if (DirAccess::dir_exists_absolute(p_directory)) {
		return FileError::from_godot(ERR_FILE_NO_PERMISSION, p_directory);
	}
	if (FileAccess::file_exists(p_directory)) {
		return FileError::make("This is not a folder", p_directory);
	}
	if (p_code == ERR_INVALID_PARAMETER) {
		return FileError::from_godot(ERR_FILE_NOT_FOUND, p_directory);
	}
	return FileError::from_godot(p_code, p_directory);
}

// Sorts on a lower-cased name made once per entry, not once per comparison. The engine's own
// sort orders the entries, so names that differ only in case keep the order they had.
Array FileSystemService::_sorted(const Array &p_entries) {
	Array keyed;
	for (int64_t index = 0; index < p_entries.size(); index++) {
		Ref<DirectoryEntry> entry = p_entries[index];
		Array pair;
		pair.push_back(entry->name.to_lower());
		pair.push_back(entry);
		keyed.push_back(pair);
	}
	keyed.sort_custom(make_callable([](const Variant **p_args, int) -> Variant {
		Array a = *p_args[0];
		Array b = *p_args[1];
		return (String)a[0] < (String)b[0];
	}));
	Array out;
	for (int64_t index = 0; index < keyed.size(); index++) {
		Array pair = keyed[index];
		out.push_back(pair[1]);
	}
	return out;
}

void FileSystemService::_bind_methods() {
	ClassDB::bind_method(D_METHOD("home_directory"), &FileSystemService::home_directory);
	ClassDB::bind_method(D_METHOD("file_exists", "path"), &FileSystemService::file_exists);
	ClassDB::bind_method(D_METHOD("directory_exists", "path"), &FileSystemService::directory_exists);
	ClassDB::bind_method(D_METHOD("list_directory", "directory", "filter"), &FileSystemService::list_directory);
	GDVIRTUAL_BIND(_home_directory);
	GDVIRTUAL_BIND(_file_exists, "path");
	GDVIRTUAL_BIND(_directory_exists, "path");
	GDVIRTUAL_BIND(_list_directory, "directory", "filter");
}

} // namespace godot
