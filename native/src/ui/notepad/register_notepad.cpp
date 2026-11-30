#include <godot_cpp/core/class_db.hpp>

// Text editing
#include "ui/notepad/edit_history.h"

using namespace godot;

void register_notepad_types() {
	// Text editing
	GDREGISTER_CLASS(EditHistoryEntry);
	GDREGISTER_CLASS(EditHistory);
}
