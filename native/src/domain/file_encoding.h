#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {

// Encodings Notepad can save, in the order the Save As "Encoding" list shows them.
class FileEncoding : public RefCounted {
	GDCLASS(FileEncoding, RefCounted)

public:
	enum {
		ANSI,
		UNICODE,
		UNICODE_BIG_ENDIAN,
		UTF8,
	};
	// Stands for "no encoding chosen": the Open dialog then detects it from the file.
	static constexpr int DETECT = -1;

	// Every encoding, in list order. GDScript: FileEncoding.all() (was the ALL constant).
	static TypedArray<int> all();
	static String label(int p_encoding);

protected:
	static void _bind_methods();
};

} // namespace godot
