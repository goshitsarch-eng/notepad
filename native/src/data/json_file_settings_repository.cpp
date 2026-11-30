#include "data/json_file_settings_repository.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "data/path_links.h"
#include "data/text_codec.h"

namespace godot {

Ref<JsonFileSettingsRepository> JsonFileSettingsRepository::create(const String &p_path) {
	Ref<JsonFileSettingsRepository> repository;
	repository.instantiate();
	repository->file_path = p_path;
	return repository;
}

Ref<JsonFileSettingsRepository> JsonFileSettingsRepository::standard(const Variant &p_environment, const Variant &p_windows, const String &p_executable_dir) {
	OS *os = OS::get_singleton();
	String portable_folder = p_executable_dir;
	if (portable_folder.is_empty() && p_environment.get_type() == Variant::NIL && p_windows.get_type() == Variant::NIL && !os->has_feature("editor")) {
		portable_folder = os->get_executable_path().get_base_dir();
	}
	if (!portable_folder.is_empty() && FileAccess::file_exists(portable_folder.path_join("portable.txt"))) {
		return create(portable_folder.path_join("settings.json"));
	}
	bool is_windows = p_windows.get_type() == Variant::NIL ? os->get_name() == "Windows" : (bool)p_windows;
	String base;
	if (is_windows) {
		base = _absolute(_env(p_environment, "APPDATA"));
		if (base.is_empty()) {
			base = _absolute(_env(p_environment, "USERPROFILE"));
		}
	} else {
		base = _absolute(_env(p_environment, "XDG_CONFIG_HOME"));
		if (base.is_empty()) {
			String home = _absolute(_env(p_environment, "HOME"));
			if (!home.is_empty()) {
				base = home.path_join(".config");
			}
		}
	}
	if (base.is_empty()) {
		return create("");
	}
	return create(base.path_join("xp_notepad").path_join("settings.json"));
}

String JsonFileSettingsRepository::_env(const Variant &p_environment, const String &p_name) {
	if (p_environment.get_type() == Variant::DICTIONARY) {
		Dictionary environment = p_environment;
		return UtilityFunctions::str(environment.get(p_name, ""));
	}
	return OS::get_singleton()->get_environment(p_name);
}

String JsonFileSettingsRepository::_absolute(const String &p_value) {
	return !p_value.is_empty() && p_value.is_absolute_path() ? p_value : String();
}

Ref<NotepadSettings> JsonFileSettingsRepository::_native_load_settings() {
	Ref<NotepadSettings> defaults;
	defaults.instantiate();
	if (file_path.is_empty() || !FileAccess::file_exists(file_path)) {
		return defaults;
	}
	Ref<FileAccess> file = FileAccess::open(file_path, FileAccess::READ);
	if (file.is_null()) {
		return defaults;
	}
	PackedByteArray bytes = file->get_buffer(file->get_length());
	file->close();
	// A file that is not valid UTF-8 is damaged, as one that is not valid JSON is.
	if (!TextCodec::_is_valid_utf8(bytes)) {
		return defaults;
	}
	// JSON.parse reports a damaged file as an error code, where parse_string logs an engine
	// error for it.
	Ref<JSON> parser;
	parser.instantiate();
	if (parser->parse(bytes.get_string_from_utf8()) == OK && parser->get_data().get_type() == Variant::DICTIONARY) {
		return NotepadSettings::from_json(parser->get_data());
	}
	// A damaged file is replaced by defaults on the next save.
	return defaults;
}

int64_t JsonFileSettingsRepository::_native_save_settings(const Ref<NotepadSettings> &p_settings) {
	if (file_path.is_empty()) {
		return OK;
	}
	ERR_FAIL_COND_V(p_settings.is_null(), ERR_INVALID_PARAMETER);
	String json = JSON::stringify(p_settings->to_json(), "  ");
	String folder = file_path.get_base_dir();
	Error made = DirAccess::make_dir_recursive_absolute(folder);
	if (made != OK && !DirAccess::dir_exists_absolute(folder)) {
		return made;
	}
	// A settings file that is a symbolic link, as a dotfile manager makes it, is written
	// through to its target, so the link itself is kept.
	String target = PathLinks::resolve(file_path);
	String temporary = vformat("%s.%d.%d.tmp", target, OS::get_singleton()->get_process_id(), (int64_t)Time::get_singleton()->get_ticks_usec());
	Ref<FileAccess> handle = FileAccess::open(temporary, FileAccess::WRITE);
	if (handle.is_null()) {
		return FileAccess::get_open_error();
	}
	handle->store_string(json);
	handle->flush();
	Error write_error = handle->get_error();
	handle->close();
	if (write_error != OK) {
		DirAccess::remove_absolute(temporary);
		return write_error;
	}
	Error renamed = DirAccess::rename_absolute(temporary, target);
	if (renamed != OK) {
		DirAccess::remove_absolute(temporary);
	}
	return renamed;
}

void JsonFileSettingsRepository::_bind_methods() {
	ClassDB::bind_static_method("JsonFileSettingsRepository", D_METHOD("create", "path"), &JsonFileSettingsRepository::create, DEFVAL(""));
	ClassDB::bind_static_method("JsonFileSettingsRepository", D_METHOD("standard", "environment", "windows", "executable_dir"), &JsonFileSettingsRepository::standard, DEFVAL(Variant()), DEFVAL(Variant()), DEFVAL(""));
	ClassDB::bind_method(D_METHOD("get_file_path"), &JsonFileSettingsRepository::get_file_path);
	ClassDB::bind_method(D_METHOD("set_file_path", "file_path"), &JsonFileSettingsRepository::set_file_path);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "file_path"), "set_file_path", "get_file_path");
}

} // namespace godot
