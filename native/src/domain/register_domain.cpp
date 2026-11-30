#include <godot_cpp/core/class_db.hpp>

#include "domain/editor_font.h"
#include "domain/file_encoding.h"
#include "domain/file_error.h"
#include "domain/font_face_style.h"
#include "domain/result.h"
#include "domain/settings_values.h"

using namespace godot;

void register_domain_types() {
	GDREGISTER_CLASS(Result);
	GDREGISTER_CLASS(FileEncoding);
	GDREGISTER_CLASS(FileError);
	GDREGISTER_CLASS(SettingsValues);
	GDREGISTER_CLASS(FontFaceStyle);
	GDREGISTER_CLASS(EditorFont);
}
