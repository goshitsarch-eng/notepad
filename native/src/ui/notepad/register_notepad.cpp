#include <godot_cpp/core/class_db.hpp>

// Text editing
#include "ui/notepad/edit_history.h"
#include "ui/notepad/large_document.h"
#include "ui/notepad/xp_editor.h"
#include "ui/notepad/xp_text_edit.h"

using namespace godot;

void register_notepad_types() {
	// Text editing
	GDREGISTER_CLASS(EditHistoryEntry);
	GDREGISTER_CLASS(EditHistory);
	GDREGISTER_CLASS(LargeDocument);
	GDREGISTER_CLASS(XpTextEdit);
	GDREGISTER_CLASS(XpEditor);
}
