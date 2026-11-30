#include <godot_cpp/core/class_db.hpp>

// Dialogs
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/notepad_menus.h"

using namespace godot;

void register_notepad_types() {
	// Dialogs
	GDREGISTER_CLASS(DialogRequests);
	GDREGISTER_CLASS(DialogRequest);
	GDREGISTER_CLASS(MessageRequest);
	GDREGISTER_CLASS(GoToRequest);
	GDREGISTER_CLASS(FontRequest);
	GDREGISTER_CLASS(PageSetupRequest);
	GDREGISTER_CLASS(AboutRequest);
	GDREGISTER_CLASS(HelpRequest);
	GDREGISTER_CLASS(FileChoice);
	GDREGISTER_CLASS(FileRequest);
	GDREGISTER_CLASS(FindState);
	GDREGISTER_CLASS(NotepadMenus);
}
