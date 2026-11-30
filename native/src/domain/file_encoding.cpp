#include "domain/file_encoding.h"

namespace godot {

TypedArray<int> FileEncoding::all() {
	TypedArray<int> encodings;
	encodings.push_back(ANSI);
	encodings.push_back(UNICODE);
	encodings.push_back(UNICODE_BIG_ENDIAN);
	encodings.push_back(UTF8);
	return encodings;
}

String FileEncoding::label(int p_encoding) {
	switch (p_encoding) {
		case ANSI:
			return "ANSI";
		case UNICODE:
			return "Unicode";
		case UNICODE_BIG_ENDIAN:
			return "Unicode big endian";
		case UTF8:
			return "UTF-8";
	}
	return "";
}

void FileEncoding::_bind_methods() {
	ClassDB::bind_integer_constant(get_class_static(), "", "ANSI", ANSI);
	ClassDB::bind_integer_constant(get_class_static(), "", "UNICODE", UNICODE);
	ClassDB::bind_integer_constant(get_class_static(), "", "UNICODE_BIG_ENDIAN", UNICODE_BIG_ENDIAN);
	ClassDB::bind_integer_constant(get_class_static(), "", "UTF8", UTF8);
	ClassDB::bind_integer_constant(get_class_static(), "", "DETECT", DETECT);
	ClassDB::bind_static_method("FileEncoding", D_METHOD("all"), &FileEncoding::all);
	ClassDB::bind_static_method("FileEncoding", D_METHOD("label", "encoding"), &FileEncoding::label);
}

} // namespace godot
