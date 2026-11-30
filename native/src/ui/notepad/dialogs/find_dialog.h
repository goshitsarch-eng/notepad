#pragma once

#include <godot_cpp/classes/ref_counted.hpp>

#include "domain/search_options.h"
#include "ui/core/xp_button.h"
#include "ui/core/xp_check_box.h"
#include "ui/core/xp_dialog_window.h"
#include "ui/core/xp_radio_button.h"
#include "ui/core/xp_text_box.h"
#include "ui/notepad/dialogs/dialog_util.h"

namespace godot {

// Edit > Find and Edit > Replace. The dialog is modeless, as in XP: the text stays editable
// while it is open, and clicking into the text moves focus there.
class FindDialog : public XpDialogWindow {
	GDCLASS(FindDialog, XpDialogWindow)

public:
	// GDScript: FindDialog.create(view_model, for_replace) (was FindDialog.new(...)).
	// p_view_model is the NotepadViewModel.
	static FindDialog *create(const Ref<RefCounted> &p_view_model, bool p_for_replace);

	DIALOG_FIELD(Ref<RefCounted>, vm)
	DIALOG_FIELD(bool, replace_mode)
	DIALOG_FIELD(XpTextBox *, find_box)
	DIALOG_FIELD(XpTextBox *, replace_box)
	DIALOG_FIELD(XpCheckBox *, whole_word_box)
	DIALOG_FIELD(XpCheckBox *, match_case_box)
	DIALOG_FIELD(XpRadioButton *, up_button)
	DIALOG_FIELD(XpRadioButton *, down_button)
	DIALOG_FIELD(XpButton *, find_next_button)
	DIALOG_FIELD(XpButton *, replace_button)
	DIALOG_FIELD(XpButton *, replace_all_button)
	DIALOG_FIELD(XpButton *, cancel_button)

	// Gives focus back to the Find box when a message or menu closes, without touching the
	// text the user has typed there.
	void focus_find_box();
	// The arrow keys in the Direction group select the neighbour and move focus to it.
	void move_direction(int p_step);
	// The Replace dialog has no Direction group, so it always searches down. Otherwise an
	// earlier Find upwards would make Replace search upwards with nothing on screen to say so.
	Ref<SearchOptions> options() const;
	void find_next();
	void replace_one();
	void replace_every();
	void cancel();
	Control *focus_target() const;

	void _exit_tree() override;

protected:
	static void _bind_methods();

private:
	Ref<RefCounted> vm;
	bool replace_mode = false;
	XpTextBox *find_box = nullptr;
	XpTextBox *replace_box = nullptr;
	XpCheckBox *whole_word_box = nullptr;
	XpCheckBox *match_case_box = nullptr;
	XpRadioButton *up_button = nullptr;
	XpRadioButton *down_button = nullptr;
	XpButton *find_next_button = nullptr;
	XpButton *replace_button = nullptr;
	XpButton *replace_all_button = nullptr;
	XpButton *cancel_button = nullptr;

	bool _down = false;

	// Ctrl+F, Edit > Find and Ctrl+H asked again while this dialog is open. The box loads the
	// current query and takes focus, so typing goes to the dialog, not the document.
	void _on_find_requested();
	Control *_labeled(const String &p_label, Control *p_field) const;
	Control *_direction_group();
	void _set_direction(bool p_chosen, bool p_down);
	void _on_text_submitted(const String &p_text);
};

} // namespace godot
