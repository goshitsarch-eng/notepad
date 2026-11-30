#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/xp_button.h"
#include "ui/core/xp_dialog_window.h"
#include "ui/core/xp_icons.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/dialog_util.h"

namespace godot {

// The XP message box: an icon, the message, and a centred row of buttons. The first button
// is the default. Escape and the close button choose the cancelling answer.
class MessageDialog : public XpDialogWindow {
	GDCLASS(MessageDialog, XpDialogWindow)

public:
	// GDScript: MessageDialog.create(request) (was MessageDialog.new(request)).
	static MessageDialog *create(const Ref<MessageRequest> &p_message_request);

	DIALOG_FIELD(Ref<MessageRequest>, request)

	// The answer that Escape and the close button give.
	int cancel_choice() const;
	void cancel();
	Control *focus_target() const;
	TypedArray<XpButton> buttons() const { return _buttons; }

protected:
	static void _bind_methods();

private:
	Ref<MessageRequest> request;
	TypedArray<XpButton> _buttons;
	Control *_icon = nullptr;
	int _kind = XpIcons::MESSAGE_INFORMATION;

	void _draw_icon();
	void _choose(int p_choice);
	static String _label(int p_choice);
};

} // namespace godot
