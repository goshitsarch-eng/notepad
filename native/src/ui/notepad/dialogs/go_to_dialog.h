#pragma once

#include "ui/core/xp_dialog_window.h"
#include "ui/core/xp_text_box.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/dialog_util.h"

namespace godot {

// Edit > Go To: a line-number box, pre-filled with the caret's line.
class GoToDialog : public XpDialogWindow {
	GDCLASS(GoToDialog, XpDialogWindow)

public:
	// A line number too long for an integer is simply a line past the end of the text, which
	// goes to the last line, not a number to ignore.
	static constexpr int64_t PAST_THE_END = 0x7FFFFFFF;

	// GDScript: GoToDialog.create(request) (was GoToDialog.new(request)).
	static GoToDialog *create(const Ref<GoToRequest> &p_go_to_request);

	DIALOG_FIELD(Ref<GoToRequest>, request)
	DIALOG_FIELD(XpTextBox *, line_box)

	void submit();
	void cancel();
	Control *focus_target() const;

protected:
	static void _bind_methods();

private:
	Ref<GoToRequest> request;
	XpTextBox *line_box = nullptr;

	void _on_text_submitted(const String &p_text);
};

} // namespace godot
