#include "domain/notepad_settings.h"

#include <godot_cpp/core/math.hpp>

#include "domain/settings_values.h"

namespace godot {

namespace {
// The largest saved window size. Larger values in the settings file are clamped to this,
// so the window cannot open off the screen.
constexpr double MAXIMUM_SAVED_WINDOW_SIDE = 8192.0;
constexpr double MAXIMUM_SAVED_WINDOW_COORD = 32768.0;
} // namespace

NotepadSettings::NotepadSettings() {
	font.instantiate();
	page_setup.instantiate();
}

Ref<NotepadSettings> NotepadSettings::copy_with(const Dictionary &p_changes) const {
	Ref<NotepadSettings> copy;
	copy.instantiate();
	copy->word_wrap = p_changes.get("word_wrap", word_wrap);
	copy->status_bar_visible = p_changes.get("status_bar_visible", status_bar_visible);
	copy->font = p_changes.get("font", font);
	copy->page_setup = p_changes.get("page_setup", page_setup);
	copy->last_directory = p_changes.get("last_directory", last_directory);
	copy->window_width = p_changes.get("window_width", window_width);
	copy->window_height = p_changes.get("window_height", window_height);
	copy->window_x = p_changes.get("window_x", window_x);
	copy->window_y = p_changes.get("window_y", window_y);
	copy->dark_mode = p_changes.get("dark_mode", dark_mode);
	copy->ui_scale = p_changes.get("ui_scale", ui_scale);
	return copy;
}

Dictionary NotepadSettings::to_json() const {
	Dictionary data;
	data["wordWrap"] = word_wrap;
	data["statusBarVisible"] = status_bar_visible;
	data["font"] = font.is_valid() ? Variant(font->to_json()) : Variant();
	data["pageSetup"] = page_setup.is_valid() ? Variant(page_setup->to_json()) : Variant();
	data["lastDirectory"] = !last_directory.is_empty() ? Variant(last_directory) : Variant();
	data["windowWidth"] = window_width;
	data["windowHeight"] = window_height;
	data["darkMode"] = dark_mode;
	if (has_window_position()) {
		data["windowX"] = (int64_t)window_x;
		data["windowY"] = (int64_t)window_y;
	}
	if (ui_scale > 0.0) {
		data["uiScale"] = ui_scale;
	}
	return data;
}

Ref<NotepadSettings> NotepadSettings::from_json(const Dictionary &p_json) {
	Ref<NotepadSettings> settings;
	settings.instantiate();
	settings->word_wrap = SettingsValues::flag(p_json.get("wordWrap", Variant()), true);
	settings->status_bar_visible = SettingsValues::flag(p_json.get("statusBarVisible", Variant()), true);
	Variant font_json = p_json.get("font", Variant());
	if (font_json.get_type() == Variant::DICTIONARY) {
		settings->font = EditorFont::from_json(font_json);
	} else {
		settings->font.instantiate();
	}
	Variant setup_json = p_json.get("pageSetup", Variant());
	if (setup_json.get_type() == Variant::DICTIONARY) {
		settings->page_setup = PageSetup::from_json(setup_json);
	} else {
		settings->page_setup.instantiate();
	}
	settings->last_directory = SettingsValues::text(p_json.get("lastDirectory", Variant()), "");
	settings->window_width = _window_side(p_json.get("windowWidth", Variant()), 600.0, MINIMUM_WINDOW_WIDTH);
	settings->window_height = _window_side(p_json.get("windowHeight", Variant()), 404.0, MINIMUM_WINDOW_HEIGHT);
	Variant parsed_x = _window_coord(p_json.get("windowX", Variant()));
	Variant parsed_y = _window_coord(p_json.get("windowY", Variant()));
	if (parsed_x.get_type() != Variant::NIL && parsed_y.get_type() != Variant::NIL) {
		settings->window_x = parsed_x;
		settings->window_y = parsed_y;
	}
	settings->dark_mode = SettingsValues::flag(p_json.get("darkMode", Variant()), false);
	settings->ui_scale = _scale_value(p_json.get("uiScale", Variant()));
	return settings;
}

// A saved window side, kept between the minimum and a sane maximum. Anything else falls
// back to the default.
double NotepadSettings::_window_side(const Variant &p_value, double p_fallback, double p_minimum) {
	double side = SettingsValues::number(p_value, p_fallback);
	if (!Math::is_finite(side)) {
		return p_fallback;
	}
	return CLAMP(side, p_minimum, MAXIMUM_SAVED_WINDOW_SIDE);
}

Variant NotepadSettings::_window_coord(const Variant &p_value) {
	if (p_value.get_type() != Variant::INT && p_value.get_type() != Variant::FLOAT) {
		return Variant();
	}
	double number = p_value;
	if (!Math::is_finite(number) || Math::abs(number) > MAXIMUM_SAVED_WINDOW_COORD) {
		return Variant();
	}
	return (int64_t)Math::round(number);
}

double NotepadSettings::_scale_value(const Variant &p_value) {
	if (p_value.get_type() != Variant::INT && p_value.get_type() != Variant::FLOAT) {
		return 0.0;
	}
	double number = p_value;
	if (!Math::is_finite(number) || number < MINIMUM_UI_SCALE || number > MAXIMUM_UI_SCALE) {
		return 0.0;
	}
	return number;
}

void NotepadSettings::_bind_methods() {
	ClassDB::bind_static_method("NotepadSettings", D_METHOD("minimum_window_width"), &NotepadSettings::minimum_window_width);
	ClassDB::bind_static_method("NotepadSettings", D_METHOD("minimum_window_height"), &NotepadSettings::minimum_window_height);
	ClassDB::bind_static_method("NotepadSettings", D_METHOD("minimum_ui_scale"), &NotepadSettings::minimum_ui_scale);
	ClassDB::bind_static_method("NotepadSettings", D_METHOD("maximum_ui_scale"), &NotepadSettings::maximum_ui_scale);
	ClassDB::bind_static_method("NotepadSettings", D_METHOD("from_json", "json"), &NotepadSettings::from_json);
	ClassDB::bind_method(D_METHOD("has_window_position"), &NotepadSettings::has_window_position);
	ClassDB::bind_method(D_METHOD("copy_with", "changes"), &NotepadSettings::copy_with);
	ClassDB::bind_method(D_METHOD("to_json"), &NotepadSettings::to_json);

	ClassDB::bind_method(D_METHOD("get_word_wrap"), &NotepadSettings::get_word_wrap);
	ClassDB::bind_method(D_METHOD("set_word_wrap", "word_wrap"), &NotepadSettings::set_word_wrap);
	ClassDB::bind_method(D_METHOD("get_status_bar_visible"), &NotepadSettings::get_status_bar_visible);
	ClassDB::bind_method(D_METHOD("set_status_bar_visible", "status_bar_visible"), &NotepadSettings::set_status_bar_visible);
	ClassDB::bind_method(D_METHOD("get_font"), &NotepadSettings::get_font);
	ClassDB::bind_method(D_METHOD("set_font", "font"), &NotepadSettings::set_font);
	ClassDB::bind_method(D_METHOD("get_page_setup"), &NotepadSettings::get_page_setup);
	ClassDB::bind_method(D_METHOD("set_page_setup", "page_setup"), &NotepadSettings::set_page_setup);
	ClassDB::bind_method(D_METHOD("get_last_directory"), &NotepadSettings::get_last_directory);
	ClassDB::bind_method(D_METHOD("set_last_directory", "last_directory"), &NotepadSettings::set_last_directory);
	ClassDB::bind_method(D_METHOD("get_window_width"), &NotepadSettings::get_window_width);
	ClassDB::bind_method(D_METHOD("set_window_width", "window_width"), &NotepadSettings::set_window_width);
	ClassDB::bind_method(D_METHOD("get_window_height"), &NotepadSettings::get_window_height);
	ClassDB::bind_method(D_METHOD("set_window_height", "window_height"), &NotepadSettings::set_window_height);
	ClassDB::bind_method(D_METHOD("get_window_x"), &NotepadSettings::get_window_x);
	ClassDB::bind_method(D_METHOD("set_window_x", "window_x"), &NotepadSettings::set_window_x);
	ClassDB::bind_method(D_METHOD("get_window_y"), &NotepadSettings::get_window_y);
	ClassDB::bind_method(D_METHOD("set_window_y", "window_y"), &NotepadSettings::set_window_y);
	ClassDB::bind_method(D_METHOD("get_dark_mode"), &NotepadSettings::get_dark_mode);
	ClassDB::bind_method(D_METHOD("set_dark_mode", "dark_mode"), &NotepadSettings::set_dark_mode);
	ClassDB::bind_method(D_METHOD("get_ui_scale"), &NotepadSettings::get_ui_scale);
	ClassDB::bind_method(D_METHOD("set_ui_scale", "ui_scale"), &NotepadSettings::set_ui_scale);

	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "word_wrap"), "set_word_wrap", "get_word_wrap");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "status_bar_visible"), "set_status_bar_visible", "get_status_bar_visible");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "font", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "EditorFont"), "set_font", "get_font");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "page_setup", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "PageSetup"), "set_page_setup", "get_page_setup");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "last_directory"), "set_last_directory", "get_last_directory");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "window_width"), "set_window_width", "get_window_width");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "window_height"), "set_window_height", "get_window_height");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "window_x", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_window_x", "get_window_x");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "window_y", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_window_y", "get_window_y");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "dark_mode"), "set_dark_mode", "get_dark_mode");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "ui_scale"), "set_ui_scale", "get_ui_scale");
}

} // namespace godot
