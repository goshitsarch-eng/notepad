#pragma once

#include "ui/core/xp_dialog_window.h"
#include "ui/core/xp_label.h"
#include "ui/core/xp_text_box.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/dialog_util.h"

namespace godot {

// File > Page Setup: header and footer text, and margins in inches.
class PageSetupDialog : public XpDialogWindow {
	GDCLASS(PageSetupDialog, XpDialogWindow)

public:
	// GDScript: PageSetupDialog.create(request) (was PageSetupDialog.new(request)).
	static PageSetupDialog *create(const Ref<PageSetupRequest> &p_setup_request);

	DIALOG_FIELD(Ref<PageSetupRequest>, request)
	DIALOG_FIELD(XpTextBox *, header_box)
	DIALOG_FIELD(XpTextBox *, footer_box)
	DIALOG_FIELD(XpTextBox *, left_box)
	DIALOG_FIELD(XpTextBox *, top_box)
	DIALOG_FIELD(XpTextBox *, right_box)
	DIALOG_FIELD(XpTextBox *, bottom_box)
	DIALOG_FIELD(XpLabel *, error_label)

	// Checks the entries. A bad entry keeps the dialog open and says what is wrong, rather
	// than quietly keeping the old value.
	void submit();
	void cancel();
	Control *focus_target() const;

protected:
	static void _bind_methods();

private:
	Ref<PageSetupRequest> request;
	XpTextBox *header_box = nullptr;
	XpTextBox *footer_box = nullptr;
	XpTextBox *left_box = nullptr;
	XpTextBox *top_box = nullptr;
	XpTextBox *right_box = nullptr;
	XpTextBox *bottom_box = nullptr;
	XpLabel *error_label = nullptr;

	XpTextBox *_box(const String &p_initial, const String &p_name);
	XpTextBox *_margin_box(double p_inches, const String &p_name);
	// A margin the way the dialog shows it: a whole number of inches has no decimals.
	static String _inches(double p_value);
	Control *_margin_label(const String &p_label) const;
	Control *_labeled(const String &p_label, Control *p_field) const;
	void _show_error(const String &p_message);
	void _on_text_submitted(const String &p_text);
};

} // namespace godot
