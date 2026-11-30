#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/object.hpp>

#include "ui/core/xp_dialog_window.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/dialog_util.h"

namespace godot {

// Shows the blocking dialog for a request centred over the window. The barrier keeps clicks
// from reaching the text until the dialog is answered.
class ModalDialogHost : public Control {
	GDCLASS(ModalDialogHost, Control)

public:
	// GDScript: ModalDialogHost.create(request, view_model) (was ModalDialogHost.new(...)).
	// p_view_model is the NotepadViewModel.
	static ModalDialogHost *create(const Ref<DialogRequest> &p_modal_request, Object *p_view_model);

	DIALOG_FIELD(Ref<DialogRequest>, request)
	DIALOG_FIELD(XpDialogWindow *, dialog)

	// Escape cancels whichever dialog has focus, even when focus is on the dialog itself
	// rather than one of its fields. A cancelled request completes with null.
	void cancel();

	void _ready() override;
	void _exit_tree() override;

protected:
	static void _bind_methods();

private:
	Ref<DialogRequest> request;
	XpDialogWindow *dialog = nullptr;

	void _place();
};

} // namespace godot
