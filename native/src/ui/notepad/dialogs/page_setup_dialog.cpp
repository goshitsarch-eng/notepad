#include "ui/notepad/dialogs/page_setup_dialog.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "ui/core/ui.h"
#include "ui/core/xp_button.h"
#include "ui/core/xp_group_box.h"

namespace godot {

PageSetupDialog *PageSetupDialog::create(const Ref<PageSetupRequest> &p_setup_request) {
	PageSetupDialog *dialog = memnew(PageSetupDialog);
	dialog->init_dialog("Page Setup", 380.0);
	dialog->request = p_setup_request;
	dialog->connect("close_requested", callable_mp(dialog, &PageSetupDialog::cancel));
	const Ref<PageSetup> initial = p_setup_request->initial;
	dialog->header_box = dialog->_box(initial->get_header(), "Header");
	dialog->footer_box = dialog->_box(initial->get_footer(), "Footer");
	dialog->left_box = dialog->_margin_box(initial->get_left_inches(), "Left margin");
	dialog->top_box = dialog->_margin_box(initial->get_top_inches(), "Top margin");
	dialog->right_box = dialog->_margin_box(initial->get_right_inches(), "Right margin");
	dialog->bottom_box = dialog->_margin_box(initial->get_bottom_inches(), "Bottom margin");
	dialog->error_label = Ui::label("");
	dialog->error_label->set_visible(false);

	VBoxContainer *margins = Ui::vbox(children({
			Ui::hbox(children({ dialog->_margin_label("Left:"), dialog->left_box, Ui::spacer(24),
					dialog->_margin_label("Right:"), dialog->right_box })),
			Ui::spacer(0, 6),
			Ui::hbox(children({ dialog->_margin_label("Top:"), dialog->top_box, Ui::spacer(24),
					dialog->_margin_label("Bottom:"), dialog->bottom_box })),
	}));
	VBoxContainer *fields = Ui::vbox(children({
			dialog->_labeled("Header:", dialog->header_box), Ui::spacer(0, 6), dialog->_labeled("Footer:", dialog->footer_box),
			Ui::spacer(0, 10), XpGroupBox::create("Margins (inches)", margins),
			Ui::spacer(0, 10), dialog->error_label }));
	Ui::expand(fields);
	XpButton *ok = XpButton::create("OK", true);
	ok->connect("pressed", callable_mp(dialog, &PageSetupDialog::submit));
	XpButton *cancel_button = XpButton::create("Cancel");
	cancel_button->connect("pressed", callable_mp(dialog, &PageSetupDialog::cancel));
	VBoxContainer *buttons = Ui::vbox(children({ ok, Ui::spacer(0, 6), cancel_button }));
	dialog->set_content(Ui::hbox(children({ fields, Ui::spacer(12), buttons })));
	return dialog;
}

void PageSetupDialog::_on_text_submitted(const String &p_text) {
	submit();
}

XpTextBox *PageSetupDialog::_box(const String &p_initial, const String &p_name) {
	XpTextBox *box = memnew(XpTextBox);
	box->set_text(p_initial);
	box->set_accessible_name(p_name);
	box->connect("text_submitted", callable_mp(this, &PageSetupDialog::_on_text_submitted));
	Ui::expand(box);
	return box;
}

XpTextBox *PageSetupDialog::_margin_box(double p_inches, const String &p_name) {
	XpTextBox *box = XpTextBox::create("0123456789.", 60.0);
	box->set_text(_inches(p_inches));
	box->set_accessible_name(p_name);
	box->connect("text_submitted", callable_mp(this, &PageSetupDialog::_on_text_submitted));
	return box;
}

String PageSetupDialog::_inches(double p_value) {
	return UtilityFunctions::str(p_value);
}

Control *PageSetupDialog::_margin_label(const String &p_label) const {
	XpLabel *holder = Ui::label(p_label);
	holder->set_custom_minimum_size(Vector2(46, 0));
	return holder;
}

Control *PageSetupDialog::_labeled(const String &p_label, Control *p_field) const {
	XpLabel *holder = Ui::label(p_label);
	holder->set_custom_minimum_size(Vector2(56, 0));
	return Ui::hbox(children({ holder, p_field }));
}

void PageSetupDialog::submit() {
	const String entries[4] = {
		left_box->get_text().strip_edges(), top_box->get_text().strip_edges(),
		right_box->get_text().strip_edges(), bottom_box->get_text().strip_edges()
	};
	for (const String &entry : entries) {
		if (!entry.is_valid_float()) {
			_show_error("Enter each margin as a number of inches.");
			return;
		}
	}
	Dictionary changes;
	changes["header"] = header_box->get_text();
	changes["footer"] = footer_box->get_text();
	changes["left_inches"] = entries[0].to_float();
	changes["top_inches"] = entries[1].to_float();
	changes["right_inches"] = entries[2].to_float();
	changes["bottom_inches"] = entries[3].to_float();
	const Ref<PageSetup> setup = request->initial->copy_with(changes);
	const String problem = setup->margin_problem();
	if (!problem.is_empty()) {
		_show_error(problem);
		return;
	}
	request->complete(setup);
}

void PageSetupDialog::_show_error(const String &p_message) {
	error_label->set_text(p_message);
	error_label->set_visible(true);
	update_minimum_size();
	place(_area_size());
}

void PageSetupDialog::cancel() {
	request->complete(Variant());
}

Control *PageSetupDialog::focus_target() const {
	return header_box;
}

void PageSetupDialog::_bind_methods() {
	ClassDB::bind_static_method("PageSetupDialog", D_METHOD("create", "setup_request"), &PageSetupDialog::create);
	BIND_DIALOG_FIELD(PageSetupDialog, request, OBJECT_INFO(request, PageSetupRequest));
	BIND_DIALOG_FIELD(PageSetupDialog, header_box, OBJECT_INFO(header_box, XpTextBox));
	BIND_DIALOG_FIELD(PageSetupDialog, footer_box, OBJECT_INFO(footer_box, XpTextBox));
	BIND_DIALOG_FIELD(PageSetupDialog, left_box, OBJECT_INFO(left_box, XpTextBox));
	BIND_DIALOG_FIELD(PageSetupDialog, top_box, OBJECT_INFO(top_box, XpTextBox));
	BIND_DIALOG_FIELD(PageSetupDialog, right_box, OBJECT_INFO(right_box, XpTextBox));
	BIND_DIALOG_FIELD(PageSetupDialog, bottom_box, OBJECT_INFO(bottom_box, XpTextBox));
	BIND_DIALOG_FIELD(PageSetupDialog, error_label, OBJECT_INFO(error_label, XpLabel));
	ClassDB::bind_method(D_METHOD("submit"), &PageSetupDialog::submit);
	ClassDB::bind_method(D_METHOD("cancel"), &PageSetupDialog::cancel);
	ClassDB::bind_method(D_METHOD("focus_target"), &PageSetupDialog::focus_target);
}

} // namespace godot
