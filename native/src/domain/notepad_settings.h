#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "domain/editor_font.h"
#include "domain/page_setup.h"

namespace godot {

// Everything Notepad remembers between runs.
class NotepadSettings : public RefCounted {
	GDCLASS(NotepadSettings, RefCounted)

public:
	// The smallest size the window may have, in logical pixels. The menu bar, caption and
	// status bar stop fitting below this, and so does the tallest menu: the Edit popup is
	// drawn inside the window, so a window shorter than it would hide the last items.
	static constexpr double MINIMUM_WINDOW_WIDTH = 400.0;
	static constexpr double MINIMUM_WINDOW_HEIGHT = 310.0;
	static constexpr double MINIMUM_UI_SCALE = 0.5;
	static constexpr double MAXIMUM_UI_SCALE = 4.0;

	bool word_wrap = true;
	// The View > Status Bar setting. The bar is hidden while word wrap is on, as in XP.
	bool status_bar_visible = true;
	Ref<EditorFont> font;
	Ref<PageSetup> page_setup;
	// The folder the file dialogs start in, or an empty string for the home folder.
	String last_directory;
	double window_width = 600.0;
	double window_height = 404.0;
	// The last normal window position on screen (as iWindowPosX and iWindowPosY in XP), or null
	// when no position has been saved yet.
	Variant window_x;
	Variant window_y;
	bool dark_mode = false;
	// Manual UI scale factor override (0.5 to 4.0), or 0.0 to follow the display's HiDPI scale.
	double ui_scale = 0.0;

	NotepadSettings();

	// Were the MINIMUM_WINDOW_WIDTH, MINIMUM_WINDOW_HEIGHT, MINIMUM_UI_SCALE and
	// MAXIMUM_UI_SCALE constants.
	static double minimum_window_width() { return MINIMUM_WINDOW_WIDTH; }
	static double minimum_window_height() { return MINIMUM_WINDOW_HEIGHT; }
	static double minimum_ui_scale() { return MINIMUM_UI_SCALE; }
	static double maximum_ui_scale() { return MAXIMUM_UI_SCALE; }

	bool has_window_position() const { return window_x.get_type() != Variant::NIL && window_y.get_type() != Variant::NIL; }
	Ref<NotepadSettings> copy_with(const Dictionary &p_changes) const;
	Dictionary to_json() const;
	static Ref<NotepadSettings> from_json(const Dictionary &p_json);

	bool get_word_wrap() const { return word_wrap; }
	void set_word_wrap(bool p_v) { word_wrap = p_v; }
	bool get_status_bar_visible() const { return status_bar_visible; }
	void set_status_bar_visible(bool p_v) { status_bar_visible = p_v; }
	Ref<EditorFont> get_font() const { return font; }
	void set_font(const Ref<EditorFont> &p_v) { font = p_v; }
	Ref<PageSetup> get_page_setup() const { return page_setup; }
	void set_page_setup(const Ref<PageSetup> &p_v) { page_setup = p_v; }
	String get_last_directory() const { return last_directory; }
	void set_last_directory(const String &p_v) { last_directory = p_v; }
	double get_window_width() const { return window_width; }
	void set_window_width(double p_v) { window_width = p_v; }
	double get_window_height() const { return window_height; }
	void set_window_height(double p_v) { window_height = p_v; }
	Variant get_window_x() const { return window_x; }
	void set_window_x(const Variant &p_v) { window_x = p_v; }
	Variant get_window_y() const { return window_y; }
	void set_window_y(const Variant &p_v) { window_y = p_v; }
	bool get_dark_mode() const { return dark_mode; }
	void set_dark_mode(bool p_v) { dark_mode = p_v; }
	double get_ui_scale() const { return ui_scale; }
	void set_ui_scale(double p_v) { ui_scale = p_v; }

protected:
	static void _bind_methods();

private:
	static double _window_side(const Variant &p_value, double p_fallback, double p_minimum);
	static Variant _window_coord(const Variant &p_value);
	static double _scale_value(const Variant &p_value);
};

} // namespace godot
