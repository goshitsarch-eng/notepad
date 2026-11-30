#include "ui/notepad/dialogs/dialog_host.h"

#include <godot_cpp/core/class_db.hpp>

#include "data/file_system_service.h"
#include "ui/core/ui.h"
#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/notepad/dialogs/about_dialog.h"
#include "ui/notepad/dialogs/font_dialog.h"
#include "ui/notepad/dialogs/go_to_dialog.h"
#include "ui/notepad/dialogs/help_dialog.h"
#include "ui/notepad/dialogs/message_dialog.h"
#include "ui/notepad/dialogs/open_save_dialog.h"
#include "ui/notepad/dialogs/page_setup_dialog.h"

namespace godot {

ModalDialogHost *ModalDialogHost::create(const Ref<DialogRequest> &p_modal_request, Object *p_view_model) {
	ModalDialogHost *host = memnew(ModalDialogHost);
	host->request = p_modal_request;
	host->set_mouse_filter(Control::MOUSE_FILTER_STOP);
	Ui::anchor(host, Vector4(0, 0, 1, 1), Vector4());
	DialogRequest *request = p_modal_request.ptr();
	if (MessageRequest *message = Object::cast_to<MessageRequest>(request)) {
		host->dialog = MessageDialog::create(Ref<MessageRequest>(message));
	} else if (GoToRequest *go_to = Object::cast_to<GoToRequest>(request)) {
		host->dialog = GoToDialog::create(Ref<GoToRequest>(go_to));
	} else if (FontRequest *font = Object::cast_to<FontRequest>(request)) {
		host->dialog = FontDialog::create(Ref<FontRequest>(font));
	} else if (PageSetupRequest *setup = Object::cast_to<PageSetupRequest>(request)) {
		host->dialog = PageSetupDialog::create(Ref<PageSetupRequest>(setup));
	} else if (AboutRequest *about = Object::cast_to<AboutRequest>(request)) {
		host->dialog = AboutDialog::create(Ref<AboutRequest>(about));
	} else if (HelpRequest *help = Object::cast_to<HelpRequest>(request)) {
		host->dialog = HelpDialog::create(Ref<HelpRequest>(help));
	} else if (FileRequest *file = Object::cast_to<FileRequest>(request)) {
		const Ref<FileSystemService> files = p_view_model->get("file_system");
		host->dialog = OpenSaveDialog::create(Ref<FileRequest>(file), files);
	}
	host->add_child(host->dialog);
	return host;
}

void ModalDialogHost::_ready() {
	XpAccessibility::set_modal_root(this);
	XpAccessibility::refresh_all(get_tree());
	connect("resized", callable_mp(this, &ModalDialogHost::_place));
	// The size of the window is not known until the first frame has been laid out.
	callable_mp(this, &ModalDialogHost::_place).call_deferred();
	// Each dialog opens with its own field focused, so typing goes to it and not the text.
	XpDraw::set_keyboard_active(true);
	Object::cast_to<Control>(dialog->call("focus_target"))->grab_focus();
}

void ModalDialogHost::_exit_tree() {
	if (XpAccessibility::get_modal_root() == this) {
		XpAccessibility::set_modal_root(nullptr);
		XpAccessibility::refresh_all(get_tree());
	}
}

void ModalDialogHost::_place() {
	dialog->place(get_size());
}

void ModalDialogHost::cancel() {
	dialog->call("cancel");
}

void ModalDialogHost::_bind_methods() {
	ClassDB::bind_static_method("ModalDialogHost", D_METHOD("create", "modal_request", "view_model"), &ModalDialogHost::create);
	BIND_DIALOG_FIELD(ModalDialogHost, request, OBJECT_INFO(request, DialogRequest));
	BIND_DIALOG_FIELD(ModalDialogHost, dialog, OBJECT_INFO(dialog, XpDialogWindow));
	ClassDB::bind_method(D_METHOD("cancel"), &ModalDialogHost::cancel);
}

} // namespace godot
