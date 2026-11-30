#include "data/window_service.h"

#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {

Vector2 WindowService::current_size() {
	Vector2 overridden;
	if (GDVIRTUAL_CALL(_current_size, overridden)) {
		return overridden;
	}
	return _native_current_size();
}

bool WindowService::has_position() {
	bool overridden = false;
	if (GDVIRTUAL_CALL(_has_position, overridden)) {
		return overridden;
	}
	return _native_has_position();
}

Vector2i WindowService::current_position() {
	Vector2i overridden;
	if (GDVIRTUAL_CALL(_current_position, overridden)) {
		return overridden;
	}
	return _native_current_position();
}

void WindowService::set_position(const Vector2i &p_pos) {
	if (!GDVIRTUAL_CALL(_set_position, p_pos)) {
		_native_set_position(p_pos);
	}
}

bool WindowService::is_maximized() {
	bool overridden = false;
	if (GDVIRTUAL_CALL(_is_maximized, overridden)) {
		return overridden;
	}
	return _native_is_maximized();
}

void WindowService::set_size(double p_width, double p_height) {
	if (!GDVIRTUAL_CALL(_set_size, p_width, p_height)) {
		_native_set_size(p_width, p_height);
	}
}

void WindowService::set_title(const String &p_title) {
	if (!GDVIRTUAL_CALL(_set_title, p_title)) {
		_native_set_title(p_title);
	}
}

void WindowService::set_prevent_close(bool p_prevent) {
	if (!GDVIRTUAL_CALL(_set_prevent_close, p_prevent)) {
		_native_set_prevent_close(p_prevent);
	}
}

void WindowService::start_dragging() {
	if (!GDVIRTUAL_CALL(_start_dragging)) {
		_native_start_dragging();
	}
}

void WindowService::start_resizing(int64_t p_direction) {
	if (!GDVIRTUAL_CALL(_start_resizing, p_direction)) {
		_native_start_resizing(p_direction);
	}
}

void WindowService::minimize() {
	if (!GDVIRTUAL_CALL(_minimize)) {
		_native_minimize();
	}
}

void WindowService::toggle_maximize() {
	if (!GDVIRTUAL_CALL(_toggle_maximize)) {
		_native_toggle_maximize();
	}
}

void WindowService::close_window() {
	if (!GDVIRTUAL_CALL(_close_window)) {
		_native_close_window();
	}
}

void WindowService::_bind_methods() {
	BIND_ENUM_CONSTANT(TOP);
	BIND_ENUM_CONSTANT(LEFT);
	BIND_ENUM_CONSTANT(RIGHT);
	BIND_ENUM_CONSTANT(BOTTOM);
	BIND_ENUM_CONSTANT(TOP_LEFT);
	BIND_ENUM_CONSTANT(TOP_RIGHT);
	BIND_ENUM_CONSTANT(BOTTOM_LEFT);
	BIND_ENUM_CONSTANT(BOTTOM_RIGHT);

	ADD_SIGNAL(MethodInfo("close_requested"));
	ADD_SIGNAL(MethodInfo("active_changed", PropertyInfo(Variant::BOOL, "active")));
	ADD_SIGNAL(MethodInfo("maximized_changed", PropertyInfo(Variant::BOOL, "maximized")));
	ADD_SIGNAL(MethodInfo("resized"));
	ADD_SIGNAL(MethodInfo("files_dropped", PropertyInfo(Variant::PACKED_STRING_ARRAY, "files")));

	ClassDB::bind_method(D_METHOD("current_size"), &WindowService::current_size);
	ClassDB::bind_method(D_METHOD("has_position"), &WindowService::has_position);
	ClassDB::bind_method(D_METHOD("current_position"), &WindowService::current_position);
	ClassDB::bind_method(D_METHOD("set_position", "pos"), &WindowService::set_position);
	ClassDB::bind_method(D_METHOD("is_maximized"), &WindowService::is_maximized);
	ClassDB::bind_method(D_METHOD("set_size", "width", "height"), &WindowService::set_size);
	ClassDB::bind_method(D_METHOD("set_title", "title"), &WindowService::set_title);
	ClassDB::bind_method(D_METHOD("set_prevent_close", "prevent"), &WindowService::set_prevent_close);
	ClassDB::bind_method(D_METHOD("start_dragging"), &WindowService::start_dragging);
	ClassDB::bind_method(D_METHOD("start_resizing", "direction"), &WindowService::start_resizing);
	ClassDB::bind_method(D_METHOD("minimize"), &WindowService::minimize);
	ClassDB::bind_method(D_METHOD("toggle_maximize"), &WindowService::toggle_maximize);
	ClassDB::bind_method(D_METHOD("close_window"), &WindowService::close_window);

	GDVIRTUAL_BIND(_current_size);
	GDVIRTUAL_BIND(_has_position);
	GDVIRTUAL_BIND(_current_position);
	GDVIRTUAL_BIND(_set_position, "pos");
	GDVIRTUAL_BIND(_is_maximized);
	GDVIRTUAL_BIND(_set_size, "width", "height");
	GDVIRTUAL_BIND(_set_title, "title");
	GDVIRTUAL_BIND(_set_prevent_close, "prevent");
	GDVIRTUAL_BIND(_start_dragging);
	GDVIRTUAL_BIND(_start_resizing, "direction");
	GDVIRTUAL_BIND(_minimize);
	GDVIRTUAL_BIND(_toggle_maximize);
	GDVIRTUAL_BIND(_close_window);
}

} // namespace godot
