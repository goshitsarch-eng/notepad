#include "ui/notepad/dialogs/about_dialog.h"

#include <godot_cpp/core/class_db.hpp>

#include "config/app_info.h"
#include "ui/core/ui.h"
#include "ui/core/xp_icons.h"

namespace godot {

AboutDialog *AboutDialog::create(const Ref<AboutRequest> &p_about_request) {
	AboutDialog *dialog = memnew(AboutDialog);
	dialog->init_dialog("About Notepad", 330.0);
	dialog->request = p_about_request;
	dialog->connect("close_requested", callable_mp(dialog, &AboutDialog::cancel));
	Control *icon = memnew(Control);
	dialog->icon = icon;
	icon->set_custom_minimum_size(Vector2(32, 32));
	icon->set_v_size_flags(Control::SIZE_SHRINK_BEGIN);
	icon->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	icon->connect("draw", callable_mp(dialog, &AboutDialog::_draw_icon));
	VBoxContainer *details = Ui::vbox(children({
			Ui::label("Notepad", true),
			Ui::spacer(0, 2),
			Ui::label(vformat("Version %s", AppInfo::version())),
			Ui::spacer(0, 6),
			Ui::wrapped_label("An unofficial Godot recreation of Windows XP Notepad.", 330.0 - 22.0 - 44.0),
			Ui::spacer(0, 4),
			Ui::label("Not affiliated with Microsoft."),
	}));
	dialog->_ok = XpButton::create("OK", true);
	dialog->_ok->connect("pressed", callable_mp(dialog, &AboutDialog::cancel));
	dialog->set_content(Ui::vbox(children({
			Ui::hbox(children({ icon, Ui::spacer(12), details })), Ui::spacer(0, 16), Ui::centered(dialog->_ok) })));
	return dialog;
}

void AboutDialog::_draw_icon() {
	XpIcons::draw_app_icon(icon, Vector2(), 32.0);
}

void AboutDialog::cancel() {
	request->complete(true);
}

Control *AboutDialog::focus_target() const {
	return _ok;
}

void AboutDialog::_bind_methods() {
	ClassDB::bind_static_method("AboutDialog", D_METHOD("create", "about_request"), &AboutDialog::create);
	BIND_DIALOG_FIELD(AboutDialog, request, OBJECT_INFO(request, AboutRequest));
	BIND_DIALOG_FIELD(AboutDialog, icon, OBJECT_INFO(icon, Control));
	ClassDB::bind_method(D_METHOD("cancel"), &AboutDialog::cancel);
	ClassDB::bind_method(D_METHOD("focus_target"), &AboutDialog::focus_target);
}

} // namespace godot
