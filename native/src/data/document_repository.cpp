#include "data/document_repository.h"

#include <memory>

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/scene_tree_timer.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "data/path_links.h"
#include "data/text_codec.h"
#include "domain/file_error.h"

namespace godot {

namespace {
constexpr int64_t THREAD_THRESHOLD = 512 * 1024;
constexpr int64_t READ_CHUNK = 1024 * 1024;
} // namespace

Task<Variant> run_in_worker_thread(std::function<Variant()> p_work) {
	std::shared_ptr<Variant> box = std::make_shared<Variant>();
	Callable action = make_callable0([box, p_work]() -> Variant {
		*box = p_work();
		return Variant();
	});
	WorkerThreadPool *pool = WorkerThreadPool::get_singleton();
	int64_t task = pool->add_task(action);
	SceneTree *tree = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
	while (!pool->is_task_completed(task)) {
		co_await await_signal(tree, "process_frame");
	}
	pool->wait_for_task_completion(task);
	co_return *box;
}

DocumentRepository::DocumentRepository() {
	replace_file = callable_mp_static(&DocumentRepository::_rename_over);
	is_windows = OS::get_singleton()->get_name() == "Windows";
}

TypedArray<int> DocumentRepository::windows_replace_retry_delays_ms() {
	TypedArray<int> delays;
	for (int delay : { 50, 150, 300, 500 }) {
		delays.push_back(delay);
	}
	return delays;
}

Variant DocumentRepository::read(const String &p_path, int64_t p_encoding) {
	Variant overridden;
	if (GDVIRTUAL_CALL(_read, p_path, p_encoding, overridden)) {
		return overridden;
	}
	return to_variant(_read_task(p_path, p_encoding));
}

Task<Variant> DocumentRepository::_read_task(String p_path, int64_t p_encoding) {
	// Keeps the repository while a conversion runs, so a caller that awaits a temporary one
	// still gets its answer.
	Ref<DocumentRepository> keep(this);
	Ref<Result> bytes_result = read_bytes(p_path);
	if (!bytes_result->ok) {
		co_return bytes_result;
	}
	PackedByteArray bytes = bytes_result->value;
	if (bytes.size() <= THREAD_THRESHOLD) {
		co_return Result::success(TextCodec::read_text(bytes, p_encoding));
	}
	Variant file = co_await run_in_worker_thread([bytes, p_encoding]() -> Variant {
		return TextCodec::read_text(bytes, p_encoding);
	});
	co_return Result::success(file);
}

Ref<Result> DocumentRepository::read_bytes(const String &p_path) {
	if (DirAccess::dir_exists_absolute(p_path)) {
		return Result::failure(FileError::make("This is a folder, not a file", p_path));
	}
	if (_is_not_regular_file(p_path)) {
		return Result::failure(FileError::make("This is not a regular file", p_path));
	}
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::READ);
	if (file.is_null()) {
		return Result::failure(FileError::from_godot(FileAccess::get_open_error(), p_path));
	}
	PackedByteArray bytes;
	while (true) {
		PackedByteArray chunk = file->get_buffer(READ_CHUNK);
		if (chunk.is_empty()) {
			break;
		}
		bytes.append_array(chunk);
		if (bytes.size() > maximum_bytes) {
			return Result::failure(FileError::make(
					vformat("The file is too large. Notepad opens files up to %s", _describe_size(maximum_bytes)),
					p_path));
		}
	}
	return Result::success(bytes);
}

Variant DocumentRepository::write(const String &p_path, const String &p_text, int64_t p_encoding) {
	Variant overridden;
	if (GDVIRTUAL_CALL(_write, p_path, p_text, p_encoding, overridden)) {
		return overridden;
	}
	return to_variant(_write_task(p_path, p_text, p_encoding));
}

Task<Variant> DocumentRepository::_write_task(String p_path, String p_text, int64_t p_encoding) {
	Ref<DocumentRepository> keep(this);
	PackedByteArray bytes;
	if (p_text.length() > THREAD_THRESHOLD) {
		bytes = co_await run_in_worker_thread([p_text, p_encoding]() -> Variant {
			return TextCodec::encode_text(p_text, p_encoding);
		});
	} else {
		bytes = TextCodec::encode_text(p_text, p_encoding);
	}
	Variant saved = co_await _save(p_path, bytes);
	co_return saved;
}

String DocumentRepository::_describe_size(int64_t p_bytes) const {
	constexpr int64_t MEGABYTE = 1024 * 1024;
	return p_bytes >= MEGABYTE ? vformat("%d MB", p_bytes / MEGABYTE) : vformat("%d bytes", p_bytes);
}

// True for a named pipe or a socket, which must not be opened. Windows has neither as a
// file, and Godot cannot tell them apart itself, so the system's own `test` does. A path
// that does not exist is not one, and the open reports it.
bool DocumentRepository::_is_not_regular_file(const String &p_path) const {
	if (is_windows) {
		return false;
	}
	// execute_with_pipe, not OS.execute: in Godot 4.7 OS.execute hands its arguments to a
	// shell inside double quotes, so a `$` or a quote in a file name would be expanded, or
	// run as a command, and the `$1` below would be expanded before this script saw it.
	PackedStringArray arguments;
	arguments.push_back("-c");
	arguments.push_back("test -p \"$1\" || test -S \"$1\"");
	arguments.push_back("sh");
	arguments.push_back(p_path);
	OS *os = OS::get_singleton();
	Dictionary started = os->execute_with_pipe("sh", arguments, false);
	if (started.is_empty()) {
		return false;
	}
	int32_t process_id = started["pid"];
	while (os->is_process_running(process_id)) {
		os->delay_usec(500);
	}
	return os->get_process_exit_code(process_id) == 0;
}

// Writes [p_bytes] to a temporary file beside the document, then moves it over the
// document. An interrupted save therefore leaves either the old file or the new one,
// never a truncated mix, and the temporary file is removed when a step fails.
//
// Symbolic links are followed, so the link itself is kept. On POSIX systems the
// permission bits of the old file are copied to the new one. A document that is
// read-only is still refused, as before. A folder that cannot take a temporary file
// gets the bytes written in place, which is the only case that is not atomic.
Task<Variant> DocumentRepository::_save(String p_path, PackedByteArray p_bytes) {
	String target = PathLinks::resolve(p_path);
	bool exists = FileAccess::file_exists(target);
	if (exists) {
		// Opening for update changes nothing, but fails on a read-only file.
		Ref<FileAccess> probe = FileAccess::open(target, FileAccess::READ_WRITE);
		if (probe.is_null()) {
			co_return Result::failure(FileError::from_godot(FileAccess::get_open_error(), target));
		}
		probe->close();
	}

	String temporary = vformat("%s/.%s.%d.%d.tmp",
			target.get_base_dir(), target.get_file(), OS::get_singleton()->get_process_id(), (int64_t)Time::get_singleton()->get_ticks_usec());
	Ref<FileAccess> handle = FileAccess::open(temporary, FileAccess::WRITE);
	if (handle.is_null()) {
		co_return _write_in_place(target, p_bytes);
	}
	// The permissions are set while the file is still empty, so a private document never has
	// its text sitting in a file that other users can read.
	if (exists && !is_windows) {
		Error mode_error = FileAccess::set_unix_permissions(temporary, FileAccess::get_unix_permissions(target));
		if (mode_error != OK) {
			handle->close();
			DirAccess::remove_absolute(temporary);
			co_return Result::failure(FileError::make("Cannot keep the file permissions", target));
		}
	}
	bool stored = handle->store_buffer(p_bytes);
	handle->flush();
	Error write_error = handle->get_error();
	handle->close();
	if (!stored || write_error != OK) {
		DirAccess::remove_absolute(temporary);
		co_return Result::failure(FileError::from_godot(
				write_error != OK ? write_error : ERR_FILE_CANT_WRITE, target));
	}
	int64_t replaced = co_await _replace(temporary, target);
	if (replaced != OK) {
		if (FileAccess::file_exists(temporary)) {
			DirAccess::remove_absolute(temporary);
		}
		co_return Result::failure(FileError::from_godot(replaced, target));
	}
	co_return Result::success();
}

Ref<Result> DocumentRepository::_write_in_place(const String &p_target, const PackedByteArray &p_bytes) {
	Ref<FileAccess> file = FileAccess::open(p_target, FileAccess::WRITE);
	if (file.is_null()) {
		return Result::failure(FileError::from_godot(FileAccess::get_open_error(), p_target));
	}
	bool stored = file->store_buffer(p_bytes);
	file->flush();
	Error write_error = file->get_error();
	file->close();
	if (!stored || write_error != OK) {
		return Result::failure(FileError::from_godot(
				write_error != OK ? write_error : ERR_FILE_CANT_WRITE, p_target));
	}
	return Result::success();
}

// Moves the finished file over the document, trying again after a pause while the refusal
// is the kind that passes by itself. Gives an Error.
Task<int64_t> DocumentRepository::_replace(String p_temporary, String p_path) {
	Array delays;
	if (replace_retry_delays.get_type() != Variant::NIL) {
		delays = replace_retry_delays;
	} else if (is_windows) {
		delays = windows_replace_retry_delays_ms();
	}
	int64_t tries = 0;
	SceneTree *tree = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
	while (true) {
		int64_t error = replace_file.call(p_temporary, p_path);
		if (error == OK) {
			co_return (int64_t)OK;
		}
		// On Windows a file that another program has open is refused with a general
		// error, so every refusal is treated as one that may pass.
		if (tries >= delays.size() || !_is_busy(error)) {
			co_return error;
		}
		double seconds = (double)delays[tries] / 1000.0;
		co_await await_signal(tree->create_timer(seconds).ptr(), "timeout");
		tries += 1;
	}
}

// A refusal that a file another program has open gives: access denied or in use.
bool DocumentRepository::_is_busy(int64_t p_error) {
	return p_error == ERR_FILE_NO_PERMISSION || p_error == ERR_FILE_ALREADY_IN_USE || p_error == ERR_FILE_CANT_WRITE || p_error == ERR_BUSY || p_error == ERR_FILE_CANT_OPEN;
}

int64_t DocumentRepository::_rename_over(const String &p_temporary, const String &p_path) {
	return DirAccess::rename_absolute(p_temporary, p_path);
}

void DocumentRepository::_bind_methods() {
	ClassDB::bind_integer_constant(get_class_static(), "", "DEFAULT_MAXIMUM_BYTES", DEFAULT_MAXIMUM_BYTES);
	ClassDB::bind_static_method("DocumentRepository", D_METHOD("windows_replace_retry_delays_ms"), &DocumentRepository::windows_replace_retry_delays_ms);
	ClassDB::bind_method(D_METHOD("read", "path", "encoding"), &DocumentRepository::read, DEFVAL((int64_t)FileEncoding::DETECT));
	ClassDB::bind_method(D_METHOD("write", "path", "text", "encoding"), &DocumentRepository::write);
	ClassDB::bind_method(D_METHOD("read_bytes", "path"), &DocumentRepository::read_bytes);
	GDVIRTUAL_BIND(_read, "path", "encoding");
	GDVIRTUAL_BIND(_write, "path", "text", "encoding");

	ClassDB::bind_method(D_METHOD("get_maximum_bytes"), &DocumentRepository::get_maximum_bytes);
	ClassDB::bind_method(D_METHOD("set_maximum_bytes", "maximum_bytes"), &DocumentRepository::set_maximum_bytes);
	ClassDB::bind_method(D_METHOD("get_replace_file"), &DocumentRepository::get_replace_file);
	ClassDB::bind_method(D_METHOD("set_replace_file", "replace_file"), &DocumentRepository::set_replace_file);
	ClassDB::bind_method(D_METHOD("get_replace_retry_delays"), &DocumentRepository::get_replace_retry_delays);
	ClassDB::bind_method(D_METHOD("set_replace_retry_delays", "replace_retry_delays"), &DocumentRepository::set_replace_retry_delays);
	ClassDB::bind_method(D_METHOD("get_is_windows"), &DocumentRepository::get_is_windows);
	ClassDB::bind_method(D_METHOD("set_is_windows", "is_windows"), &DocumentRepository::set_is_windows);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "maximum_bytes"), "set_maximum_bytes", "get_maximum_bytes");
	ADD_PROPERTY(PropertyInfo(Variant::CALLABLE, "replace_file"), "set_replace_file", "get_replace_file");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "replace_retry_delays", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_replace_retry_delays", "get_replace_retry_delays");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_windows"), "set_is_windows", "get_is_windows");
}

} // namespace godot
