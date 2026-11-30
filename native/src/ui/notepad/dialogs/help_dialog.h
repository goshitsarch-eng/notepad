#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>
#include <godot_cpp/variant/array.hpp>

#include "ui/core/xp_button.h"
#include "ui/core/xp_dialog_window.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/dialog_util.h"

namespace godot {

// The table of shortcuts of Help Topics (was HelpDialog's inner class _ShortcutTable): two
// columns of 18px rows in a bordered box with a scroll bar.
class HelpShortcutTable : public Control {
	GDCLASS(HelpShortcutTable, Control)

public:
	static constexpr int ROW_HEIGHT = 18;
	static constexpr double KEYS_WIDTH = 170.0;

	HelpShortcutTable();

	VScrollBar *_get_scroll() const { return _scroll; }
	void xp_theme_changed();
	bool scroll_by_key(int p_keycode);

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	VScrollBar *_scroll = nullptr;

	int _visible_rows() const;
	// Fits the scroll bar to the rows and to the size of the table, as it is drawn.
	void _sync_scroll();
	void _on_scroll_changed(double p_value);
};

// Help > Help Topics: a scrollable table of shortcuts, then OK.
class HelpDialog : public XpDialogWindow {
	GDCLASS(HelpDialog, XpDialogWindow)

public:
	// Every shortcut listed here is handled by the app. Ctrl+G works only while Word Wrap is
	// off. GDScript: HelpDialog.shortcuts() (was the SHORTCUTS constant).
	static Array shortcuts();

	// GDScript: HelpDialog.create(request) (was HelpDialog.new(request)).
	static HelpDialog *create(const Ref<HelpRequest> &p_help_request);

	DIALOG_FIELD(Ref<HelpRequest>, request)
	DIALOG_FIELD(HelpShortcutTable *, table)

	void cancel();
	Control *focus_target() const;

protected:
	static void _bind_methods();

private:
	Ref<HelpRequest> request;
	HelpShortcutTable *table = nullptr;
	XpButton *_ok = nullptr;
};

} // namespace godot
