#include "ui/theme/xp_fonts.h"

#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "domain/font_face_style.h"

namespace godot {

namespace {
const char *UI_FAMILY = "Tahoma";

PackedStringArray ui_fallback() {
	PackedStringArray list;
	for (const char *name : { "Liberation Sans", "Arial", "Helvetica", "sans-serif" }) {
		list.push_back(name);
	}
	return list;
}

PackedStringArray mono_fallback() {
	PackedStringArray list;
	for (const char *name : { "Liberation Mono", "Noto Sans Mono", "DejaVu Sans Mono", "Consolas", "Menlo",
				 "Monaco", "Courier New", "monospace" }) {
		list.push_back(name);
	}
	return list;
}

// Held on the heap so that it is released before the engine shuts down, not by a static
// destructor after it.
struct FontState {
	Ref<SystemFont> ui;
	Ref<SystemFont> title;
	Ref<SystemFont> ui_bold;
	Dictionary editor_cache;
};

FontState *font_state = nullptr;
int has_tahoma = -1;
int has_trebuchet = -1;

FontState &state() {
	if (font_state == nullptr) {
		font_state = new FontState();
	}
	return *font_state;
}
} // namespace

void XpFonts::release_statics() {
	delete font_state;
	font_state = nullptr;
}

int XpFonts::ui_size() {
	if (has_tahoma < 0) {
		has_tahoma = (OS::get_singleton()->get_name() == "Windows" || !OS::get_singleton()->get_system_font_path("Tahoma").is_empty()) ? 1 : 0;
	}
	return has_tahoma == 1 ? 11 : (int)Math::round(11.0 * 0.95);
}

int XpFonts::title_size() {
	if (has_trebuchet < 0) {
		has_trebuchet = (OS::get_singleton()->get_name() == "Windows" || !OS::get_singleton()->get_system_font_path("Trebuchet MS").is_empty()) ? 1 : 0;
	}
	return has_trebuchet == 1 ? 13 : 12;
}

Ref<Font> XpFonts::ui() {
	FontState &s = state();
	if (s.ui.is_null()) {
		s.ui = _system_font(_names(UI_FAMILY, ui_fallback()), false, false);
	}
	return s.ui;
}

Ref<Font> XpFonts::ui_bold() {
	FontState &s = state();
	if (s.ui_bold.is_null()) {
		s.ui_bold = _system_font(_names(UI_FAMILY, ui_fallback()), true, false);
	}
	return s.ui_bold;
}

Ref<Font> XpFonts::title() {
	FontState &s = state();
	if (s.title.is_null()) {
		s.title = _system_font(_names("Trebuchet MS", ui_fallback()), true, false);
	}
	return s.title;
}

Ref<Font> XpFonts::editor(const Ref<EditorFont> &p_font) {
	ERR_FAIL_COND_V(p_font.is_null(), Ref<Font>());
	FontState &s = state();
	const String key = vformat("%s|%d", p_font->family, p_font->style);
	if (!s.editor_cache.has(key)) {
		const PackedStringArray fallback = is_monospaced(p_font->family) ? mono_fallback() : ui_fallback();
		s.editor_cache[key] = _system_font(
				_names(p_font->family, fallback), FontFaceStyle::is_bold(p_font->style), FontFaceStyle::is_italic(p_font->style));
	}
	return s.editor_cache[key];
}

int XpFonts::editor_size(const Ref<EditorFont> &p_font) {
	ERR_FAIL_COND_V(p_font.is_null(), 1);
	return Math::max(1, (int)Math::round(p_font->size_pixels()));
}

bool XpFonts::is_monospaced(const String &p_family) {
	return p_family == "Lucida Console" || p_family == "Courier New" || p_family == "Consolas";
}

int XpFonts::editor_line_height(const Ref<EditorFont> &p_font) {
	ERR_FAIL_COND_V(p_font.is_null(), 0);
	const int natural = (int)Math::ceil((double)editor(p_font)->get_height(editor_size(p_font)));
	if (p_font->family == "Lucida Console" && p_font->size_points == 10.0) {
		return 13;
	}
	return natural;
}

double XpFonts::measure_ui(const String &p_text) {
	return ui()->get_string_size(p_text, HORIZONTAL_ALIGNMENT_LEFT, -1, ui_size()).x;
}

PackedStringArray XpFonts::_names(const String &p_family, const PackedStringArray &p_fallback) {
	PackedStringArray names;
	names.push_back(p_family);
	names.append_array(p_fallback);
	return names;
}

Ref<SystemFont> XpFonts::_system_font(const PackedStringArray &p_names, bool p_bold, bool p_italic) {
	Ref<SystemFont> font;
	font.instantiate();
	font->set_font_names(p_names);
	font->set_font_weight(p_bold ? 700 : 400);
	font->set_font_italic(p_italic);
	font->set_antialiasing(TextServer::FONT_ANTIALIASING_GRAY);
	font->set_hinting(TextServer::HINTING_LIGHT);
	font->set_subpixel_positioning(TextServer::SUBPIXEL_POSITIONING_DISABLED);
	font->set_allow_system_fallback(true);
	// The engine's own font is always there, so text shows even where no listed font is.
	TypedArray<Font> fallbacks;
	fallbacks.push_back(ThemeDB::get_singleton()->get_fallback_font());
	font->set_fallbacks(fallbacks);
	return font;
}

void XpFonts::_bind_methods() {
	const StringName c = "XpFonts";
	ClassDB::bind_static_method(c, D_METHOD("ui_size"), &XpFonts::ui_size);
	ClassDB::bind_static_method(c, D_METHOD("title_size"), &XpFonts::title_size);
	ClassDB::bind_static_method(c, D_METHOD("ui"), &XpFonts::ui);
	ClassDB::bind_static_method(c, D_METHOD("ui_bold"), &XpFonts::ui_bold);
	ClassDB::bind_static_method(c, D_METHOD("title"), &XpFonts::title);
	ClassDB::bind_static_method(c, D_METHOD("editor", "font"), &XpFonts::editor);
	ClassDB::bind_static_method(c, D_METHOD("editor_size", "font"), &XpFonts::editor_size);
	ClassDB::bind_static_method(c, D_METHOD("is_monospaced", "family"), &XpFonts::is_monospaced);
	ClassDB::bind_static_method(c, D_METHOD("editor_line_height", "font"), &XpFonts::editor_line_height);
	ClassDB::bind_static_method(c, D_METHOD("measure_ui", "text"), &XpFonts::measure_ui);
}

} // namespace godot
