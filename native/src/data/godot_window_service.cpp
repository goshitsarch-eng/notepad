#include "data/godot_window_service.h"

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "domain/notepad_settings.h"

namespace godot {

Ref<GodotWindowService> GodotWindowService::create(Window *p_window) {
	Ref<GodotWindowService> service;
	service.instantiate();
	if (p_window == nullptr) {
		return service;
	}
	service->_window_id = p_window->get_instance_id();
	GodotWindowService *self = service.ptr();
	p_window->connect("close_requested", callable_mp(self, &GodotWindowService::_on_close_requested));
	p_window->connect("focus_entered", callable_mp(self, &GodotWindowService::_on_focus_entered));
	p_window->connect("focus_exited", callable_mp(self, &GodotWindowService::_on_focus_exited));
	p_window->connect("size_changed", callable_mp(self, &GodotWindowService::_on_size_changed));
	p_window->connect("files_dropped", callable_mp(self, &GodotWindowService::_on_files_dropped));
	return service;
}

Window *GodotWindowService::_window() const {
	return Object::cast_to<Window>(ObjectDB::get_instance(_window_id));
}

void GodotWindowService::_on_close_requested() {
	emit_signal("close_requested");
}

void GodotWindowService::_on_focus_entered() {
	emit_signal("active_changed", true);
}

void GodotWindowService::_on_focus_exited() {
	emit_signal("active_changed", false);
}

void GodotWindowService::_on_files_dropped(const PackedStringArray &p_files) {
	emit_signal("files_dropped", p_files);
}

double GodotWindowService::detect_scale(int64_t p_screen, double p_override_scale, const String &p_os_name,
		double p_native_scale, int64_t p_dpi, const Variant &p_environment) {
	if (Math::is_finite(p_override_scale) && p_override_scale >= NotepadSettings::MINIMUM_UI_SCALE && p_override_scale <= NotepadSettings::MAXIMUM_UI_SCALE) {
		return p_override_scale;
	}
	DisplayServer *display = DisplayServer::get_singleton();
	double raw_scale = p_native_scale;
	if (raw_scale <= 0.0) {
		raw_scale = p_screen >= 0 ? display->screen_get_scale(p_screen) : display->screen_get_scale();
	}
	if (Math::is_finite(raw_scale) && raw_scale > 1.0) {
		return CLAMP(raw_scale, 1.0, NotepadSettings::MAXIMUM_UI_SCALE);
	}
	String platform = p_os_name.is_empty() ? OS::get_singleton()->get_name() : p_os_name;
	if (platform == "Windows") {
		int64_t screen_dpi = p_dpi > 0 ? p_dpi : (p_screen >= 0 ? display->screen_get_dpi(p_screen) : display->screen_get_dpi());
		if (screen_dpi > 96) {
			return CLAMP((double)screen_dpi / 96.0, 1.0, NotepadSettings::MAXIMUM_UI_SCALE);
		}
	} else if (platform == "Linux") {
		for (const char *key : { "GDK_DPI_SCALE", "QT_SCALE_FACTOR", "GDK_SCALE" }) {
			String text;
			if (p_environment.get_type() == Variant::DICTIONARY) {
				Dictionary environment = p_environment;
				text = UtilityFunctions::str(environment.get(key, ""));
			} else {
				text = OS::get_singleton()->get_environment(key);
			}
			if (text.is_valid_float()) {
				double parsed = text.to_float();
				if (Math::is_finite(parsed) && parsed >= NotepadSettings::MINIMUM_UI_SCALE && parsed <= NotepadSettings::MAXIMUM_UI_SCALE) {
					return parsed;
				}
			}
		}
	}
	return MAX(Math::is_finite(raw_scale) ? raw_scale : 1.0, 1.0);
}

double GodotWindowService::configure_scale(double p_override_scale) {
	_ui_scale_override = p_override_scale;
	Window *window = _window();
	if (window == nullptr) {
		return 1.0;
	}
	double scale = detect_scale(window->get_current_screen(), _ui_scale_override);
	_apply_scale(scale);
	return scale;
}

void GodotWindowService::_apply_scale(double p_scale) {
	Window *window = _window();
	if (window == nullptr) {
		return;
	}
	window->set_content_scale_factor(p_scale);
	window->set_min_size(Vector2i(
			(int32_t)Math::round(NotepadSettings::MINIMUM_WINDOW_WIDTH * p_scale),
			(int32_t)Math::round(NotepadSettings::MINIMUM_WINDOW_HEIGHT * p_scale)));
}

double GodotWindowService::_scale() const {
	Window *window = _window();
	ERR_FAIL_NULL_V(window, 1.0);
	return MAX((double)window->get_content_scale_factor(), 0.01);
}

void GodotWindowService::_on_size_changed() {
	Window *window = _window();
	if (window != nullptr && _ui_scale_override <= 0.0) {
		double target_scale = detect_scale(window->get_current_screen(), 0.0);
		if (!Math::is_equal_approx(target_scale, (double)window->get_content_scale_factor())) {
			_apply_scale(target_scale);
		}
	}
	bool maximized = is_maximized();
	if (maximized != _was_maximized) {
		_was_maximized = maximized;
		emit_signal("maximized_changed", maximized);
	}
	emit_signal("resized");
}

Vector2 GodotWindowService::_native_current_size() {
	Window *window = _window();
	ERR_FAIL_NULL_V(window, Vector2());
	return Vector2(window->get_size()) / (real_t)_scale();
}

bool GodotWindowService::_native_has_position() {
	return _window() != nullptr && !Engine::get_singleton()->is_embedded_in_editor();
}

Vector2i GodotWindowService::_native_current_position() {
	Window *window = _window();
	return window != nullptr ? window->get_position() : Vector2i();
}

void GodotWindowService::_native_set_position(const Vector2i &p_pos) {
	Window *window = _window();
	if (window == nullptr || Engine::get_singleton()->is_embedded_in_editor()) {
		return;
	}
	window->set_position(clamp_to_usable_screen(p_pos, window->get_size(), window->get_current_screen()));
}

Vector2i GodotWindowService::clamp_to_usable_screen(const Vector2i &p_pos, const Vector2i &p_window_size, int64_t p_screen,
		const Rect2i &p_usable_override) {
	Rect2i usable = p_usable_override;
	if (usable.size == Vector2i()) {
		DisplayServer *display = DisplayServer::get_singleton();
		usable = p_screen >= 0 ? display->screen_get_usable_rect(p_screen) : display->screen_get_usable_rect();
	}
	if (usable.size.x <= 0 || usable.size.y <= 0) {
		return p_pos;
	}
	int32_t max_x = MAX(usable.position.x, usable.get_end().x - MAX(p_window_size.x, 100));
	int32_t max_y = MAX(usable.position.y, usable.get_end().y - MAX(p_window_size.y, 100));
	return Vector2i(
			CLAMP(p_pos.x, usable.position.x, max_x),
			CLAMP(p_pos.y, usable.position.y, max_y));
}

bool GodotWindowService::_native_is_maximized() {
	Window *window = _window();
	ERR_FAIL_NULL_V(window, false);
	return window->get_mode() == Window::MODE_MAXIMIZED;
}

void GodotWindowService::_native_set_size(double p_width, double p_height) {
	Window *window = _window();
	ERR_FAIL_NULL(window);
	double scale = _scale();
	window->set_size(Vector2i((int32_t)Math::round(p_width * scale), (int32_t)Math::round(p_height * scale)));
}

void GodotWindowService::_native_set_title(const String &p_title) {
	Window *window = _window();
	ERR_FAIL_NULL(window);
	window->set_title(p_title);
}

void GodotWindowService::_native_set_prevent_close(bool p_prevent) {
	Window *window = _window();
	ERR_FAIL_NULL(window);
	SceneTree *tree = window->get_tree();
	if (tree != nullptr) {
		tree->set_auto_accept_quit(!p_prevent);
	}
}

void GodotWindowService::_native_start_dragging() {
	Window *window = _window();
	ERR_FAIL_NULL(window);
	DisplayServer::get_singleton()->window_start_drag(window->get_window_id());
}

void GodotWindowService::_native_start_resizing(int64_t p_direction) {
	Window *window = _window();
	ERR_FAIL_NULL(window);
	DisplayServer::WindowResizeEdge edge = DisplayServer::WINDOW_EDGE_BOTTOM_RIGHT;
	switch (p_direction) {
		case TOP:
			edge = DisplayServer::WINDOW_EDGE_TOP;
			break;
		case LEFT:
			edge = DisplayServer::WINDOW_EDGE_LEFT;
			break;
		case RIGHT:
			edge = DisplayServer::WINDOW_EDGE_RIGHT;
			break;
		case BOTTOM:
			edge = DisplayServer::WINDOW_EDGE_BOTTOM;
			break;
		case TOP_LEFT:
			edge = DisplayServer::WINDOW_EDGE_TOP_LEFT;
			break;
		case TOP_RIGHT:
			edge = DisplayServer::WINDOW_EDGE_TOP_RIGHT;
			break;
		case BOTTOM_LEFT:
			edge = DisplayServer::WINDOW_EDGE_BOTTOM_LEFT;
			break;
		default:
			break;
	}
	DisplayServer::get_singleton()->window_start_resize(edge, window->get_window_id());
}

void GodotWindowService::_native_minimize() {
	Window *window = _window();
	ERR_FAIL_NULL(window);
	window->set_mode(Window::MODE_MINIMIZED);
}

void GodotWindowService::_native_toggle_maximize() {
	Window *window = _window();
	ERR_FAIL_NULL(window);
	window->set_mode(is_maximized() ? Window::MODE_WINDOWED : Window::MODE_MAXIMIZED);
}

void GodotWindowService::_native_close_window() {
	Window *window = _window();
	ERR_FAIL_NULL(window);
	SceneTree *tree = window->get_tree();
	if (tree != nullptr) {
		tree->quit();
	}
}

void GodotWindowService::_bind_methods() {
	ClassDB::bind_static_method("GodotWindowService", D_METHOD("create", "window"), &GodotWindowService::create, DEFVAL(Variant()));
	ClassDB::bind_static_method("GodotWindowService", D_METHOD("detect_scale", "screen", "override_scale", "os_name", "native_scale", "dpi", "environment"), &GodotWindowService::detect_scale,
			DEFVAL(-1), DEFVAL(0.0), DEFVAL(""), DEFVAL(-1.0), DEFVAL(-1), DEFVAL(Variant()));
	ClassDB::bind_static_method("GodotWindowService", D_METHOD("clamp_to_usable_screen", "pos", "window_size", "screen", "usable_override"), &GodotWindowService::clamp_to_usable_screen,
			DEFVAL(-1), DEFVAL(Rect2i()));
	ClassDB::bind_method(D_METHOD("configure_scale", "override_scale"), &GodotWindowService::configure_scale, DEFVAL(0.0));
	ClassDB::bind_method(D_METHOD("get_ui_scale_override"), &GodotWindowService::get_ui_scale_override);
	ClassDB::bind_method(D_METHOD("set_ui_scale_override", "value"), &GodotWindowService::set_ui_scale_override);
	// Under its GDScript name, which tools/shoot.gd sets (NotepadMain sets it natively).
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "_ui_scale_override"), "set_ui_scale_override", "get_ui_scale_override");
}

} // namespace godot
