#include <godot_cpp/core/class_db.hpp>

// Text editing
#include "ui/notepad/edit_history.h"
#include "ui/notepad/large_document.h"
#include "ui/notepad/xp_editor.h"
#include "ui/notepad/xp_text_edit.h"

// Dialogs
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/about_dialog.h"
#include "ui/notepad/dialogs/dialog_host.h"
#include "ui/notepad/dialogs/file_list_view.h"
#include "ui/notepad/dialogs/find_dialog.h"
#include "ui/notepad/dialogs/font_dialog.h"
#include "ui/notepad/dialogs/go_to_dialog.h"
#include "ui/notepad/dialogs/help_dialog.h"
#include "ui/notepad/dialogs/message_dialog.h"
#include "ui/notepad/dialogs/open_save_dialog.h"
#include "ui/notepad/dialogs/page_setup_dialog.h"
#include "ui/notepad/notepad_menus.h"

// The window
#include "main.h"
#include "ui/notepad/notepad_screen.h"
#include "ui/notepad/notepad_view_model.h"

using namespace godot;

void register_notepad_types() {
	// Text editing
	GDREGISTER_CLASS(EditHistoryEntry);
	GDREGISTER_CLASS(EditHistory);
	GDREGISTER_CLASS(LargeDocument);
	GDREGISTER_CLASS(XpTextEdit);
	GDREGISTER_CLASS(XpEditor);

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
	GDREGISTER_CLASS(FileListView);
	GDREGISTER_CLASS(HelpShortcutTable);
	GDREGISTER_CLASS(AboutDialog);
	GDREGISTER_CLASS(MessageDialog);
	GDREGISTER_CLASS(GoToDialog);
	GDREGISTER_CLASS(FontDialog);
	GDREGISTER_CLASS(PageSetupDialog);
	GDREGISTER_CLASS(HelpDialog);
	GDREGISTER_CLASS(FindDialog);
	GDREGISTER_CLASS(OpenSaveDialog);
	GDREGISTER_CLASS(ModalDialogHost);

	// The window
	GDREGISTER_CLASS(NotepadModalTurn);
	GDREGISTER_CLASS(NotepadViewModel);
	GDREGISTER_CLASS(NotepadScreen);
	GDREGISTER_CLASS(NotepadMain);
}
