#include "domain/file_error.h"

#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

Ref<FileError> FileError::make(const String &p_message, const String &p_path, int p_kind, const String &p_os_message) {
	Ref<FileError> error;
	error.instantiate();
	error->message = p_message;
	error->path = p_path;
	error->kind = p_kind;
	error->os_message = p_os_message;
	return error;
}

Ref<FileError> FileError::from_godot(int p_code, const String &p_path) {
	Ref<FileError> error;
	error.instantiate();
	error->code = p_code;
	error->path = p_path;
	error->os_message = _wording(p_code);
	error->message = error->os_message;
	if (p_code == ERR_FILE_NOT_FOUND || p_code == ERR_DOES_NOT_EXIST) {
		error->kind = NOT_FOUND;
	}
	return error;
}

String FileError::_wording(int p_code) {
	switch (p_code) {
		case ERR_FILE_NOT_FOUND:
		case ERR_DOES_NOT_EXIST:
			return "No such file or directory";
		case ERR_FILE_BAD_DRIVE:
			return "The drive cannot be found";
		case ERR_FILE_BAD_PATH:
		case ERR_INVALID_PARAMETER:
			return "The path is not valid";
		case ERR_FILE_NO_PERMISSION:
		case ERR_UNAUTHORIZED:
			return "Permission denied";
		case ERR_FILE_ALREADY_IN_USE:
		case ERR_BUSY:
			return "The file is in use by another program";
		case ERR_FILE_CANT_OPEN:
			return "The file cannot be opened";
		case ERR_FILE_CANT_WRITE:
			return "The file cannot be written";
		case ERR_FILE_CANT_READ:
			return "The file cannot be read";
		case ERR_OUT_OF_MEMORY:
			return "Not enough memory";
		case ERR_FILE_EOF:
			return "Unexpected end of file";
		default:
			return UtilityFunctions::error_string(p_code);
	}
}

String FileError::describe(const Variant &p_error) {
	FileError *error = Object::cast_to<FileError>(p_error);
	if (error == nullptr) {
		return "";
	}
	String system = error->os_message.strip_edges();
	String reason = !system.is_empty() ? system : error->message.strip_edges();
	if (reason.is_empty()) {
		return "";
	}
	// Windows messages already end with a full stop. Keep every reason without one.
	return reason.ends_with(".") ? reason.substr(0, reason.length() - 1) : reason;
}

void FileError::_bind_methods() {
	BIND_ENUM_CONSTANT(OTHER);
	BIND_ENUM_CONSTANT(NOT_FOUND);
	ClassDB::bind_static_method("FileError", D_METHOD("make", "error_message", "error_path", "error_kind", "error_os_message"), &FileError::make, DEFVAL(""), DEFVAL((int)OTHER), DEFVAL(""));
	ClassDB::bind_static_method("FileError", D_METHOD("from_godot", "error_code", "error_path"), &FileError::from_godot, DEFVAL(""));
	ClassDB::bind_static_method("FileError", D_METHOD("describe", "error"), &FileError::describe);
	ClassDB::bind_method(D_METHOD("get_kind"), &FileError::get_kind);
	ClassDB::bind_method(D_METHOD("set_kind", "kind"), &FileError::set_kind);
	ClassDB::bind_method(D_METHOD("get_message"), &FileError::get_message);
	ClassDB::bind_method(D_METHOD("set_message", "message"), &FileError::set_message);
	ClassDB::bind_method(D_METHOD("get_os_message"), &FileError::get_os_message);
	ClassDB::bind_method(D_METHOD("set_os_message", "os_message"), &FileError::set_os_message);
	ClassDB::bind_method(D_METHOD("get_path"), &FileError::get_path);
	ClassDB::bind_method(D_METHOD("set_path", "path"), &FileError::set_path);
	ClassDB::bind_method(D_METHOD("get_code"), &FileError::get_code);
	ClassDB::bind_method(D_METHOD("set_code", "code"), &FileError::set_code);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "kind"), "set_kind", "get_kind");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "message"), "set_message", "get_message");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "os_message"), "set_os_message", "get_os_message");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "path"), "set_path", "get_path");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "code"), "set_code", "get_code");
}

} // namespace godot
