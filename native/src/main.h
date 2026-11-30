#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

#include "ui/notepad/notepad_screen.h"
#include "ui/notepad/notepad_view_model.h"

namespace godot {

// Starts XP Notepad: loads the settings, sets up the borderless window, builds the view
// model and the screen, and opens the file named on the command line. The root node of
// res://src/main.tscn (was the script src/main.gd).
class NotepadMain : public Node {
	GDCLASS(NotepadMain, Node)

public:
	Ref<NotepadViewModel> get_view_model() const { return view_model; }
	void set_view_model(const Ref<NotepadViewModel> &p_value) { view_model = p_value; }
	NotepadScreen *get_screen() const { return screen; }
	void set_screen(NotepadScreen *p_value) { screen = p_value; }

	void _ready() override;

	// Parses the command line for XP Notepad switches (/A for ANSI, /W for Unicode, /P for
	// Print-and-exit, or their hyphenated equivalents) and the file path to open.
	static Dictionary parse_command_line(const PackedStringArray &p_args);

protected:
	static void _bind_methods();

private:
	Ref<NotepadViewModel> view_model;
	NotepadScreen *screen = nullptr;

	static Dictionary _command_line_options();
	// The file named on the command line: after `--` when run from the editor or with Godot
	// itself, and the first plain argument of the installed app.
	static String _initial_path();
	static void _apply_app_icon();
};

} // namespace godot
