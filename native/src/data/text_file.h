#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

#include "domain/file_encoding.h"

namespace godot {

// A file that has been read: its text (with LF line ends) and the encoding it used.
class TextFile : public RefCounted {
	GDCLASS(TextFile, RefCounted)

public:
	String text;
	int64_t encoding = FileEncoding::ANSI;

	// GDScript: TextFile.create(text, encoding).
	static Ref<TextFile> create(const String &p_text = "", int64_t p_encoding = FileEncoding::ANSI) {
		Ref<TextFile> file;
		file.instantiate();
		file->text = p_text;
		file->encoding = p_encoding;
		return file;
	}

	String get_text() const { return text; }
	void set_text(const String &p_v) { text = p_v; }
	int64_t get_encoding() const { return encoding; }
	void set_encoding(int64_t p_v) { encoding = p_v; }

protected:
	static void _bind_methods() {
		ClassDB::bind_static_method("TextFile", D_METHOD("create", "file_text", "file_encoding"), &TextFile::create, DEFVAL(""), DEFVAL((int64_t)FileEncoding::ANSI));
		ClassDB::bind_method(D_METHOD("get_text"), &TextFile::get_text);
		ClassDB::bind_method(D_METHOD("set_text", "text"), &TextFile::set_text);
		ClassDB::bind_method(D_METHOD("get_encoding"), &TextFile::get_encoding);
		ClassDB::bind_method(D_METHOD("set_encoding", "encoding"), &TextFile::set_encoding);
		ADD_PROPERTY(PropertyInfo(Variant::STRING, "text"), "set_text", "get_text");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "encoding"), "set_encoding", "get_encoding");
	}
};

} // namespace godot
