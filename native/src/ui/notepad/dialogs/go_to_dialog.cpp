#include "ui/notepad/dialogs/go_to_dialog.h"

#include <godot_cpp/core/class_db.hpp>

#include "ui/core/ui.h"
#include "ui/core/xp_button.h"

namespace godot {

GoToDialog *GoToDialog::create(const Ref<GoToRequest> &p_go_to_request) {
	GoToDialog *dialog = memnew(GoToDialog);
	dialog->init_dialog("Go To Line", 230.0);
	dialog->request = p_go_to_request;
	dialog->connect("close_requested", callable_mp(dialog, &GoToDialog::cancel));
	XpTextBox *line_box = XpTextBox::create("0123456789");
	dialog->line_box = line_box;
	line_box->set_accessible_name("Line number");
	// The line number starts out selected, so typing replaces it instead of adding to it.
	line_box->set_text_selected(String::num_int64(p_go_to_request->current_line));
	line_box->connect("text_submitted", callable_mp(dialog, &GoToDialog::_on_text_submitted));
	XpButton *go = XpButton::create("Go To", true);
	go->connect("pressed", callable_mp(dialog, &GoToDialog::submit));
	XpButton *cancel_button = XpButton::create("Cancel");
	cancel_button->connect("pressed", callable_mp(dialog, &GoToDialog::cancel));
	dialog->set_content(Ui::vbox(children({
			Ui::label("Line Number:"), Ui::spacer(0, 4), line_box, Ui::spacer(0, 14),
			Ui::right_aligned(children({ go, cancel_button })) })));
	return dialog;
}

void GoToDialog::_on_text_submitted(const String &p_text) {
	submit();
}

void GoToDialog::submit() {
	const String typed = line_box->get_text().strip_edges();
	if (typed.is_empty()) {
		return;
	}
	const int64_t line = typed.length() > 15 ? PAST_THE_END : typed.to_int();
	request->complete(line);
}

void GoToDialog::cancel() {
	request->complete(Variant());
}

Control *GoToDialog::focus_target() const {
	return line_box;
}

void GoToDialog::_bind_methods() {
	ClassDB::bind_static_method("GoToDialog", D_METHOD("create", "go_to_request"), &GoToDialog::create);
	BIND_DIALOG_FIELD(GoToDialog, request, OBJECT_INFO(request, GoToRequest));
	BIND_DIALOG_FIELD(GoToDialog, line_box, OBJECT_INFO(line_box, XpTextBox));
	ClassDB::bind_method(D_METHOD("submit"), &GoToDialog::submit);
	ClassDB::bind_method(D_METHOD("cancel"), &GoToDialog::cancel);
	ClassDB::bind_method(D_METHOD("focus_target"), &GoToDialog::focus_target);
}

} // namespace godot
