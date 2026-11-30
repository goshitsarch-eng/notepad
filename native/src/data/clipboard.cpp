#include "data/clipboard.h"

#include <godot_cpp/classes/display_server.hpp>

namespace godot {

namespace {
String &memory() {
	static String value;
	return value;
}
} // namespace

bool Clipboard::_native() {
	return DisplayServer::get_singleton()->has_feature(DisplayServer::FEATURE_CLIPBOARD);
}

String Clipboard::get_text() {
	return _native() ? DisplayServer::get_singleton()->clipboard_get() : memory();
}

void Clipboard::set_text(const String &p_value) {
	if (_native()) {
		DisplayServer::get_singleton()->clipboard_set(p_value);
	} else {
		memory() = p_value;
	}
}

void Clipboard::_bind_methods() {
	ClassDB::bind_static_method("Clipboard", D_METHOD("get_text"), &Clipboard::get_text);
	ClassDB::bind_static_method("Clipboard", D_METHOD("set_text", "value"), &Clipboard::set_text);
	ClassDB::bind_static_method("Clipboard", D_METHOD("has_text"), &Clipboard::has_text);
}

} // namespace godot
