#pragma once

#include <godot_cpp/classes/control.hpp>

#include "ui/core/xp_button.h"
#include "ui/core/xp_dialog_window.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/dialog_util.h"

namespace godot {

// Help > About Notepad. It names this clone and carries no Microsoft branding.
class AboutDialog : public XpDialogWindow {
	GDCLASS(AboutDialog, XpDialogWindow)

public:
	// GDScript: AboutDialog.create(request) (was AboutDialog.new(request)).
	static AboutDialog *create(const Ref<AboutRequest> &p_about_request);

	DIALOG_FIELD(Ref<AboutRequest>, request)
	DIALOG_FIELD(Control *, icon)

	// Escape, Enter and the close button all close the box.
	void cancel();
	Control *focus_target() const;

protected:
	static void _bind_methods();

private:
	Ref<AboutRequest> request;
	Control *icon = nullptr;
	XpButton *_ok = nullptr;

	void _draw_icon();
};

} // namespace godot
