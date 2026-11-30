#pragma once

#include <functional>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "core/async.h"
#include "domain/file_encoding.h"
#include "domain/result.h"

namespace godot {

// Runs [work] on a worker thread and waits for it without blocking the window: the frames
// go on while it runs. Shared by the services that convert large documents.
Task<Variant> run_in_worker_thread(std::function<Variant()> p_work);

// Source of truth for documents on disk. Reads and writes with FileAccess. Large files are
// converted on a worker thread so that typing and painting stay smooth. Tests replace the
// class with a fake that overrides _read and _write.
class DocumentRepository : public RefCounted {
	GDCLASS(DocumentRepository, RefCounted)

public:
	// The largest file Notepad opens by default. The text, and the copies that editing makes of
	// it, are held in memory, so a bigger file would exhaust it long before it was usable. The
	// limit is enforced while reading, so it also stops a device such as /dev/zero, which
	// reports no size, and a file that grows while it is read.
	static constexpr int64_t DEFAULT_MAXIMUM_BYTES = 64 * 1024 * 1024;

	// The limit this repository applies. Tests lower it to avoid writing huge files.
	int64_t maximum_bytes = DEFAULT_MAXIMUM_BYTES;
	// Moves a finished temporary file over the document and returns an Error. The default is the
	// real rename. Tests replace it to fail the last step of a save.
	Callable replace_file;
	// The pauses, in milliseconds, before each new try when moving the finished file over the
	// document is refused because something else has the file open for a moment: on Windows a
	// virus scanner, a search indexer or a backup program. With none, the first refusal is
	// final. When this is null, Windows waits windows_replace_retry_delays_ms() and other
	// systems do not wait.
	Variant replace_retry_delays;
	// Whether the system is Windows. Tests set it to try the retry rule on other systems.
	bool is_windows = false;

	DocumentRepository();

	// About a second in all, which is longer than such a program usually holds a file.
	// GDScript: DocumentRepository.windows_replace_retry_delays_ms() (was the
	// WINDOWS_REPLACE_RETRY_DELAYS_MS constant).
	static TypedArray<int> windows_replace_retry_delays_ms();

	// Reads [p_path]. With no [p_encoding] the file's encoding is detected; with one
	// it is read as that, unless it has a byte order mark. Gives a Result whose value is a
	// TextFile: at once, or through a Signal to await when the conversion runs on a thread.
	// A GDScript subclass overrides _read.
	Variant read(const String &p_path, int64_t p_encoding = FileEncoding::DETECT);
	// Encodes [p_text] and writes it to [p_path]. Gives a Result, or a Signal to await for one.
	// A GDScript subclass overrides _write.
	Variant write(const String &p_path, const String &p_text, int64_t p_encoding);
	// Reads [p_path] in chunks and gives up once it passes maximum_bytes. A folder, a named
	// pipe or a socket is refused before reading: opening a pipe would wait for a writer for
	// ever.
	Ref<Result> read_bytes(const String &p_path);

	int64_t get_maximum_bytes() const { return maximum_bytes; }
	void set_maximum_bytes(int64_t p_v) { maximum_bytes = p_v; }
	Callable get_replace_file() const { return replace_file; }
	void set_replace_file(const Callable &p_v) { replace_file = p_v; }
	Variant get_replace_retry_delays() const { return replace_retry_delays; }
	void set_replace_retry_delays(const Variant &p_v) { replace_retry_delays = p_v; }
	bool get_is_windows() const { return is_windows; }
	void set_is_windows(bool p_v) { is_windows = p_v; }

	GDVIRTUAL2R(Variant, _read, String, int64_t)
	GDVIRTUAL3R(Variant, _write, String, String, int64_t)

protected:
	static void _bind_methods();

private:
	Task<Variant> _read_task(String p_path, int64_t p_encoding);
	Task<Variant> _write_task(String p_path, String p_text, int64_t p_encoding);
	String _describe_size(int64_t p_bytes) const;
	bool _is_not_regular_file(const String &p_path) const;
	Task<Variant> _save(String p_path, PackedByteArray p_bytes);
	Ref<Result> _write_in_place(const String &p_target, const PackedByteArray &p_bytes);
	Task<int64_t> _replace(String p_temporary, String p_path);
	static bool _is_busy(int64_t p_error);
	static int64_t _rename_over(const String &p_temporary, const String &p_path);
};

} // namespace godot
