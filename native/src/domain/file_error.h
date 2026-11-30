#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/global_constants.hpp>

namespace godot {

// A failed file operation. os_message is the system's own wording when it gave one;
// message is the app's wording for the cases the system does not report.
class FileError : public RefCounted {
	GDCLASS(FileError, RefCounted)

public:
	enum Kind {
		OTHER,
		NOT_FOUND,
	};

	int kind = OTHER;
	String message;
	String os_message;
	String path;
	int code = OK;

	static Ref<FileError> make(const String &p_message, const String &p_path = "", int p_kind = OTHER, const String &p_os_message = "");
	// Builds the error for a Godot Error code, with the wording an operating system gives for it.
	static Ref<FileError> from_godot(int p_code, const String &p_path = "");
	// A short reason for a failed file operation, such as "Permission denied", for the
	// message boxes. Empty when the error carries no usable reason.
	static String describe(const Variant &p_error);

	int get_kind() const { return kind; }
	void set_kind(int p_v) { kind = p_v; }
	String get_message() const { return message; }
	void set_message(const String &p_v) { message = p_v; }
	String get_os_message() const { return os_message; }
	void set_os_message(const String &p_v) { os_message = p_v; }
	String get_path() const { return path; }
	void set_path(const String &p_v) { path = p_v; }
	int get_code() const { return code; }
	void set_code(int p_v) { code = p_v; }

protected:
	static void _bind_methods();

private:
	static String _wording(int p_code);
};

} // namespace godot

VARIANT_ENUM_CAST(FileError::Kind);
