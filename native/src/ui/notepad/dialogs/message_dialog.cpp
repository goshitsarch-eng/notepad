#include "ui/notepad/dialogs/message_dialog.h"

#include <godot_cpp/classes/box_container.hpp>
#include <godot_cpp/core/class_db.hpp>

#include "ui/core/ui.h"
#include "ui/core/xp_icons.h"

namespace godot {

MessageDialog *MessageDialog::create(const Ref<MessageRequest> &p_message_request) {
	MessageDialog *dialog = memnew(MessageDialog);
	dialog->init_dialog(p_message_request->title, 340.0);
	dialog->request = p_message_request;
	dialog->set_alert(true);
	dialog->connect("close_requested", callable_mp(dialog, &MessageDialog::cancel));

	Control *icon = memnew(Control);
	dialog->_icon = icon;
	icon->set_custom_minimum_size(Vector2(32, 32));
	icon->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	int kind = XpIcons::MESSAGE_INFORMATION;
	switch (p_message_request->icon) {
		case DialogRequests::ICON_WARNING:
			kind = XpIcons::MESSAGE_WARNING;
			break;
		case DialogRequests::ICON_ERROR:
			kind = XpIcons::MESSAGE_ERROR;
			break;
		default:
			break;
	}
	dialog->_kind = kind;
	icon->connect("draw", callable_mp(dialog, &MessageDialog::_draw_icon));
	XpLabel *message = Ui::wrapped_label(p_message_request->text, 340.0 - 22.0 - 32.0 - 12.0);
	HBoxContainer *top = Ui::hbox(children({ icon, Ui::spacer(12), message }));

	HBoxContainer *row = Ui::hbox(Array(), 6);
	row->set_alignment(BoxContainer::ALIGNMENT_CENTER);
	const TypedArray<int> choices = p_message_request->choices;
	for (int64_t index = 0; index < choices.size(); index++) {
		const int choice = choices[index];
		XpButton *button = XpButton::create(_label(choice), index == 0);
		button->connect("pressed", callable_mp(dialog, &MessageDialog::_choose).bind(choice));
		dialog->_buttons.push_back(button);
		row->add_child(button);
	}
	dialog->set_content(Ui::vbox(children({ top, Ui::spacer(0, 16), row })));
	return dialog;
}

void MessageDialog::_draw_icon() {
	XpIcons::draw_message(_icon, Vector2(), _kind);
}

void MessageDialog::_choose(int p_choice) {
	request->complete(p_choice);
}

int MessageDialog::cancel_choice() const {
	const TypedArray<int> choices = request->choices;
	if (choices.has(DialogRequests::CANCEL)) {
		return DialogRequests::CANCEL;
	}
	if (choices.has(DialogRequests::NO)) {
		return DialogRequests::NO;
	}
	return choices[0];
}

void MessageDialog::cancel() {
	request->complete(cancel_choice());
}

Control *MessageDialog::focus_target() const {
	return Object::cast_to<Control>(_buttons[0]);
}

String MessageDialog::_label(int p_choice) {
	switch (p_choice) {
		case DialogRequests::YES:
			return "Yes";
		case DialogRequests::NO:
			return "No";
		case DialogRequests::CANCEL:
			return "Cancel";
		default:
			return "OK";
	}
}

void MessageDialog::_bind_methods() {
	ClassDB::bind_static_method("MessageDialog", D_METHOD("create", "message_request"), &MessageDialog::create);
	BIND_DIALOG_FIELD(MessageDialog, request, OBJECT_INFO(request, MessageRequest));
	ClassDB::bind_method(D_METHOD("cancel_choice"), &MessageDialog::cancel_choice);
	ClassDB::bind_method(D_METHOD("cancel"), &MessageDialog::cancel);
	ClassDB::bind_method(D_METHOD("focus_target"), &MessageDialog::focus_target);
	ClassDB::bind_method(D_METHOD("buttons"), &MessageDialog::buttons);
}

} // namespace godot
