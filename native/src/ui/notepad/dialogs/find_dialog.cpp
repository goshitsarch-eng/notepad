#include "ui/notepad/dialogs/find_dialog.h"

#include <godot_cpp/core/class_db.hpp>

#include "ui/core/ui.h"
#include "ui/core/xp_group_box.h"

namespace godot {

FindDialog *FindDialog::create(const Ref<RefCounted> &p_view_model, bool p_for_replace) {
	FindDialog *dialog = memnew(FindDialog);
	dialog->init_dialog(p_for_replace ? "Replace" : "Find", 380.0);
	dialog->set_modeless(true);
	dialog->vm = p_view_model;
	dialog->replace_mode = p_for_replace;
	dialog->connect("close_requested", callable_mp(dialog, &FindDialog::cancel));
	const Ref<SearchOptions> last = p_view_model->call("last_search");
	dialog->_down = last->forward;

	XpTextBox *find_box = memnew(XpTextBox);
	dialog->find_box = find_box;
	find_box->set_accessible_name("Find what");
	// The query starts out selected, so typing replaces it instead of adding to it.
	find_box->set_text_selected(last->query);
	find_box->connect("text_submitted", callable_mp(dialog, &FindDialog::_on_text_submitted));
	Ui::expand(find_box);
	Array rows = children({ dialog->_labeled("Find what:", find_box) });
	if (dialog->replace_mode) {
		XpTextBox *replace_box = memnew(XpTextBox);
		dialog->replace_box = replace_box;
		replace_box->set_accessible_name("Replace with");
		replace_box->connect("text_submitted", callable_mp(dialog, &FindDialog::_on_text_submitted));
		Ui::expand(replace_box);
		rows.push_back(Ui::spacer(0, 6));
		rows.push_back(dialog->_labeled("Replace with:", replace_box));
	}
	dialog->whole_word_box = XpCheckBox::create("Match whole word only", last->whole_word);
	dialog->match_case_box = XpCheckBox::create("Match case", last->match_case);
	rows.append_array(children({ Ui::spacer(0, 10), dialog->whole_word_box, Ui::spacer(0, 4), dialog->match_case_box }));
	if (!dialog->replace_mode) {
		rows.push_back(Ui::spacer(0, 8));
		rows.push_back(dialog->_direction_group());
	}
	Control *fields = Ui::expand(Ui::vbox(rows));

	dialog->find_next_button = XpButton::create("Find Next", true);
	dialog->find_next_button->connect("pressed", callable_mp(dialog, &FindDialog::find_next));
	Array buttons = children({ dialog->find_next_button });
	if (dialog->replace_mode) {
		dialog->replace_button = XpButton::create("Replace");
		dialog->replace_button->connect("pressed", callable_mp(dialog, &FindDialog::replace_one));
		dialog->replace_all_button = XpButton::create("Replace All");
		dialog->replace_all_button->connect("pressed", callable_mp(dialog, &FindDialog::replace_every));
		buttons.append_array(children({ Ui::spacer(0, 6), dialog->replace_button, Ui::spacer(0, 6), dialog->replace_all_button }));
	}
	dialog->cancel_button = XpButton::create("Cancel");
	dialog->cancel_button->connect("pressed", callable_mp(dialog, &FindDialog::cancel));
	buttons.append_array(children({ Ui::spacer(0, 6), dialog->cancel_button }));
	dialog->set_content(Ui::hbox(children({ fields, Ui::spacer(12), Ui::vbox(buttons) })));

	p_view_model->connect("find_requested", callable_mp(dialog, &FindDialog::_on_find_requested));
	p_view_model->connect("find_focus_requested", callable_mp(dialog, &FindDialog::focus_find_box));
	return dialog;
}

void FindDialog::_exit_tree() {
	if (vm.is_valid()) {
		const Callable find_requested = callable_mp(this, &FindDialog::_on_find_requested);
		if (vm->is_connected("find_requested", find_requested)) {
			vm->disconnect("find_requested", find_requested);
		}
		const Callable focus_requested = callable_mp(this, &FindDialog::focus_find_box);
		if (vm->is_connected("find_focus_requested", focus_requested)) {
			vm->disconnect("find_focus_requested", focus_requested);
		}
	}
}

void FindDialog::_on_text_submitted(const String &p_text) {
	find_next();
}

void FindDialog::_on_find_requested() {
	const Ref<SearchOptions> last = vm->call("last_search");
	find_box->set_text_selected(last->query);
	find_box->grab_focus();
}

void FindDialog::focus_find_box() {
	find_box->grab_focus();
}

Control *FindDialog::_labeled(const String &p_label, Control *p_field) const {
	XpLabel *holder = Ui::label(p_label);
	holder->set_custom_minimum_size(Vector2(72, 0));
	return Ui::hbox(children({ holder, Ui::spacer(6), p_field }));
}

Control *FindDialog::_direction_group() {
	up_button = XpRadioButton::create("Up", !_down);
	down_button = XpRadioButton::create("Down", _down);
	up_button->connect("selected", callable_mp(this, &FindDialog::_set_direction).bind(true, false));
	down_button->connect("selected", callable_mp(this, &FindDialog::_set_direction).bind(true, true));
	up_button->connect("moved", callable_mp(this, &FindDialog::move_direction));
	down_button->connect("moved", callable_mp(this, &FindDialog::move_direction));
	return XpGroupBox::create("Direction", Ui::hbox(children({ up_button, Ui::spacer(24), down_button })));
}

void FindDialog::_set_direction(bool p_chosen, bool p_down) {
	_down = p_down;
	up_button->set_is_selected(!p_down);
	down_button->set_is_selected(p_down);
}

void FindDialog::move_direction(int p_step) {
	_set_direction(true, p_step > 0);
	(p_step > 0 ? down_button : up_button)->grab_focus();
}

Ref<SearchOptions> FindDialog::options() const {
	return SearchOptions::create(
			find_box->get_text(), match_case_box->get_value(), whole_word_box->get_value(), replace_mode || _down);
}

void FindDialog::find_next() {
	if (find_box->get_text().is_empty()) {
		return;
	}
	vm->call("find_next", options());
}

void FindDialog::replace_one() {
	if (find_box->get_text().is_empty()) {
		return;
	}
	vm->call("replace_current", options(), replace_box->get_text());
}

void FindDialog::replace_every() {
	if (find_box->get_text().is_empty()) {
		return;
	}
	vm->call("replace_all_matches", options(), replace_box->get_text());
}

void FindDialog::cancel() {
	vm->call("close_find");
}

Control *FindDialog::focus_target() const {
	return find_box;
}

void FindDialog::_bind_methods() {
	ClassDB::bind_static_method("FindDialog", D_METHOD("create", "view_model", "for_replace"), &FindDialog::create);
	BIND_DIALOG_FIELD(FindDialog, vm, OBJECT_INFO(vm, RefCounted));
	BIND_DIALOG_FIELD(FindDialog, replace_mode, PropertyInfo(Variant::BOOL, "replace_mode"));
	BIND_DIALOG_FIELD(FindDialog, find_box, OBJECT_INFO(find_box, XpTextBox));
	BIND_DIALOG_FIELD(FindDialog, replace_box, OBJECT_INFO(replace_box, XpTextBox));
	BIND_DIALOG_FIELD(FindDialog, whole_word_box, OBJECT_INFO(whole_word_box, XpCheckBox));
	BIND_DIALOG_FIELD(FindDialog, match_case_box, OBJECT_INFO(match_case_box, XpCheckBox));
	BIND_DIALOG_FIELD(FindDialog, up_button, OBJECT_INFO(up_button, XpRadioButton));
	BIND_DIALOG_FIELD(FindDialog, down_button, OBJECT_INFO(down_button, XpRadioButton));
	BIND_DIALOG_FIELD(FindDialog, find_next_button, OBJECT_INFO(find_next_button, XpButton));
	BIND_DIALOG_FIELD(FindDialog, replace_button, OBJECT_INFO(replace_button, XpButton));
	BIND_DIALOG_FIELD(FindDialog, replace_all_button, OBJECT_INFO(replace_all_button, XpButton));
	BIND_DIALOG_FIELD(FindDialog, cancel_button, OBJECT_INFO(cancel_button, XpButton));
	ClassDB::bind_method(D_METHOD("focus_find_box"), &FindDialog::focus_find_box);
	ClassDB::bind_method(D_METHOD("move_direction", "step"), &FindDialog::move_direction);
	ClassDB::bind_method(D_METHOD("options"), &FindDialog::options);
	ClassDB::bind_method(D_METHOD("find_next"), &FindDialog::find_next);
	ClassDB::bind_method(D_METHOD("replace_one"), &FindDialog::replace_one);
	ClassDB::bind_method(D_METHOD("replace_every"), &FindDialog::replace_every);
	ClassDB::bind_method(D_METHOD("cancel"), &FindDialog::cancel);
	ClassDB::bind_method(D_METHOD("focus_target"), &FindDialog::focus_target);
}

} // namespace godot
