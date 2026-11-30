#pragma once

#include <godot_cpp/classes/control.hpp>

#include "ui/core/xp_combo_box.h"
#include "ui/core/xp_dialog_window.h"
#include "ui/core/xp_label.h"
#include "ui/core/xp_list_box.h"
#include "ui/core/xp_text_box.h"
#include "ui/notepad/dialog_requests.h"
#include "ui/notepad/dialogs/dialog_util.h"

namespace godot {

// Format > Font: family, style and size lists, with a sample line.
class FontDialog : public XpDialogWindow {
	GDCLASS(FontDialog, XpDialogWindow)

public:
	// GDScript: FontDialog.create(request) (was FontDialog.new(request)).
	static FontDialog *create(const Ref<FontRequest> &p_font_request);

	DIALOG_FIELD(Ref<FontRequest>, request)
	DIALOG_FIELD(XpListBox *, family_list)
	DIALOG_FIELD(XpListBox *, style_list)
	DIALOG_FIELD(XpListBox *, size_list)
	DIALOG_FIELD(XpTextBox *, size_box)
	DIALOG_FIELD(XpComboBox *, script_combo)
	DIALOG_FIELD(XpLabel *, error_label)
	DIALOG_FIELD(Control *, sample)

	// OK uses whatever the Size box holds, so a size typed without pressing Enter counts. A
	// size outside the range keeps the dialog open and says why.
	void submit();
	void cancel();
	Control *focus_target() const;

	void _ready() override;

protected:
	static void _bind_methods();

private:
	Ref<FontRequest> request;
	XpListBox *family_list = nullptr;
	XpListBox *style_list = nullptr;
	XpListBox *size_list = nullptr;
	XpTextBox *size_box = nullptr;
	XpComboBox *script_combo = nullptr;
	XpLabel *error_label = nullptr;
	Control *sample = nullptr;

	String _family;
	int _style = 0;
	double _size = 0.0;

	int _size_index(double p_points) const;
	static String _format(double p_points);
	String _range_message() const;
	// The size in the box, or -1 when it is empty or outside the range the dialog accepts.
	double _parse_size(const String &p_text) const;
	// Enter in the Size box applies the typed size to the list and the sample at once.
	void _typed_size(const String &p_text);
	void _pick_size(double p_points);
	void _show_error(const String &p_message);
	void _clear_error();
	void _draw_sample();

	void _on_family_changed(int p_index);
	void _on_style_changed(int p_index);
	void _on_size_changed(int p_index);
	void _on_activated(int p_index);
};

} // namespace godot
