#include "main.h"

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

#include "config/app_dependencies.h"
#include "data/godot_window_service.h"
#include "domain/file_encoding.h"
#include "domain/notepad_settings.h"

namespace godot {

void NotepadMain::_ready() {
	_apply_app_icon();
	Window *window = get_window();
	const Ref<AppDependencies> dependencies = AppDependencies::standard(window);
	const Ref<NotepadSettings> settings = dependencies->settings->load_settings();

	// Sizes are logical pixels, as in the Flutter version, so the content is scaled to the
	// screen and the window made as many device pixels.
	if (GodotWindowService *service = Object::cast_to<GodotWindowService>(dependencies->window.ptr())) {
		service->set_ui_scale_override(settings->ui_scale);
	}
	const double scale = GodotWindowService::detect_scale(window->get_current_screen(), settings->ui_scale);
	window->set_content_scale_factor(scale);
	window->set_min_size(Vector2i(
			(int32_t)Math::round(NotepadSettings::minimum_window_width() * scale),
			(int32_t)Math::round(NotepadSettings::minimum_window_height() * scale)));
	window->set_size(Vector2i((int32_t)Math::round(settings->window_width * scale), (int32_t)Math::round(settings->window_height * scale)));
	window->set_flag(Window::FLAG_BORDERLESS, true);
	if (!Engine::get_singleton()->is_embedded_in_editor()) {
		if (settings->has_window_position()) {
			window->set_position(GodotWindowService::clamp_to_usable_screen(
					Vector2i((int32_t)Math::round((double)settings->window_x), (int32_t)Math::round((double)settings->window_y)),
					window->get_size(), window->get_current_screen()));
		} else {
			window->move_to_center();
		}
	}

	view_model = NotepadViewModel::create(dependencies, settings);
	screen = NotepadScreen::create(view_model);
	add_child(screen);
	const Dictionary cmd = _command_line_options();
	view_model->start(cmd["path"], cmd["encoding"], cmd["print"]);
}

Dictionary NotepadMain::parse_command_line(const PackedStringArray &p_args) {
	String path;
	int64_t encoding = FileEncoding::DETECT;
	bool print_flag = false;
	for (const String &argument : p_args) {
		const String lower = argument.to_lower();
		if (lower == "/a" || lower == "-a" || lower == "--ansi") {
			encoding = FileEncoding::ANSI;
		} else if (lower == "/w" || lower == "-w" || lower == "--unicode") {
			encoding = FileEncoding::UNICODE;
		} else if (lower == "/p" || lower == "-p" || lower == "--print") {
			print_flag = true;
		} else if (!argument.begins_with("-") && path.is_empty()) {
			path = argument;
		}
	}
	Dictionary result;
	result["path"] = path;
	result["encoding"] = encoding;
	result["print"] = print_flag;
	return result;
}

Dictionary NotepadMain::_command_line_options() {
	OS *os = OS::get_singleton();
	const PackedStringArray user_args = os->get_cmdline_user_args();
	if (!user_args.is_empty()) {
		return parse_command_line(user_args);
	}
	if (os->has_feature("editor")) {
		return parse_command_line(PackedStringArray());
	}
	return parse_command_line(os->get_cmdline_args());
}

String NotepadMain::_initial_path() {
	return _command_line_options()["path"];
}

void NotepadMain::_apply_app_icon() {
	if (DisplayServer::get_singleton()->get_name() == "headless") {
		return;
	}
	const Ref<Texture2D> icon_tex = ResourceLoader::get_singleton()->load("res://icon.svg");
	if (icon_tex.is_valid()) {
		const Ref<Image> img = icon_tex->get_image();
		if (img.is_valid() && !img->is_empty()) {
			DisplayServer::get_singleton()->set_icon(img);
		}
	}
}

void NotepadMain::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_view_model"), &NotepadMain::get_view_model);
	ClassDB::bind_method(D_METHOD("set_view_model", "value"), &NotepadMain::set_view_model);
	ClassDB::bind_method(D_METHOD("get_screen"), &NotepadMain::get_screen);
	ClassDB::bind_method(D_METHOD("set_screen", "value"), &NotepadMain::set_screen);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "view_model", PROPERTY_HINT_RESOURCE_TYPE, "NotepadViewModel", PROPERTY_USAGE_NONE),
			"set_view_model", "get_view_model");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "screen", PROPERTY_HINT_NODE_TYPE, "NotepadScreen", PROPERTY_USAGE_NONE),
			"set_screen", "get_screen");
	ClassDB::bind_static_method("NotepadMain", D_METHOD("parse_command_line", "args"), &NotepadMain::parse_command_line);
}

} // namespace godot
