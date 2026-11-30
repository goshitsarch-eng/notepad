#include "ui/notepad/dialogs/help_dialog.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

#include "ui/core/ui.h"
#include "ui/core/xp_draw.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_metrics.h"
#include "ui/theme/xp_theme.h"

namespace godot {

namespace {

Array shortcut(const String &p_keys, const String &p_action) {
	Array row;
	row.push_back(p_keys);
	row.push_back(p_action);
	return row;
}

} // namespace

Array HelpDialog::shortcuts() {
	Array list;
	list.push_back(shortcut("Ctrl+N", "New document"));
	list.push_back(shortcut("Ctrl+O", "Open a file"));
	list.push_back(shortcut("Ctrl+S", "Save"));
	list.push_back(shortcut("Ctrl+P", "Print"));
	list.push_back(shortcut("Ctrl+Z  or  Alt+Backspace", "Undo"));
	list.push_back(shortcut("Ctrl+X", "Cut"));
	list.push_back(shortcut("Ctrl+C  or  Ctrl+Insert", "Copy"));
	list.push_back(shortcut("Ctrl+V  or  Shift+Insert", "Paste"));
	list.push_back(shortcut("Del", "Delete the selection"));
	list.push_back(shortcut("Ctrl+A", "Select all"));
	list.push_back(shortcut("Ctrl+F", "Find"));
	list.push_back(shortcut("F3", "Find next"));
	list.push_back(shortcut("Ctrl+H", "Replace"));
	list.push_back(shortcut("Ctrl+G", "Go To line (Word Wrap off)"));
	list.push_back(shortcut("F5", "Insert time and date"));
	list.push_back(shortcut("F1", "Help topics"));
	list.push_back(shortcut("F10", "Toggle menu bar keyboard cues"));
	list.push_back(shortcut("Shift+F10", "Open the editor shortcut menu"));
	list.push_back(shortcut("Alt + letter", "Open a menu, e.g. Alt+F for File"));
	list.push_back(shortcut("Alt+Space", "Open the window menu: minimize, maximize, close"));
	list.push_back(shortcut("Alt+F4", "Exit Notepad"));
	list.push_back(shortcut("Ctrl+Home  or  Ctrl+End", "Move to the start or end of the document"));
	list.push_back(shortcut("Esc", "Close a menu or dialog"));
	list.push_back(shortcut("Tab", "Insert a tab character"));
	list.push_back(shortcut("Enter", "Press the highlighted button in a dialog"));
	return list;
}

// ---- HelpShortcutTable ----

HelpShortcutTable::HelpShortcutTable() {
	_scroll = memnew(VScrollBar);
	set_custom_minimum_size(Vector2(0, 240));
	set_focus_mode(Control::FOCUS_ALL);
	set_clip_contents(true);
	_scroll->set_theme(XpTheme::shared());
	_scroll->set_step(1.0);
	_scroll->connect("value_changed", callable_mp(this, &HelpShortcutTable::_on_scroll_changed));
	Ui::anchor(_scroll, Vector4(1, 0, 1, 1), Vector4(-1.0 - XpMetrics::SCROLLBAR, 1, -1, -1));
	add_child(_scroll);
}

void HelpShortcutTable::_on_scroll_changed(double p_value) {
	queue_redraw();
}

void HelpShortcutTable::_notification(int p_what) {
	if (p_what == NOTIFICATION_FOCUS_ENTER || p_what == NOTIFICATION_FOCUS_EXIT) {
		queue_redraw();
	}
}

void HelpShortcutTable::xp_theme_changed() {
	queue_redraw();
}

int HelpShortcutTable::_visible_rows() const {
	return Math::max(1, (int)Math::floor(((double)get_size().y - 2.0) / ROW_HEIGHT));
}

void HelpShortcutTable::_sync_scroll() {
	const int64_t count = HelpDialog::shortcuts().size();
	_scroll->set_visible((double)(count * ROW_HEIGHT) > (double)get_size().y - 4.0);
	_scroll->set_max(count);
	_scroll->set_page(_visible_rows());
}

bool HelpShortcutTable::scroll_by_key(int p_keycode) {
	_sync_scroll();
	switch (p_keycode) {
		case KEY_UP:
			_scroll->set_value(_scroll->get_value() - 1);
			return true;
		case KEY_DOWN:
			_scroll->set_value(_scroll->get_value() + 1);
			return true;
		case KEY_PAGEUP:
			_scroll->set_value(_scroll->get_value() - _visible_rows());
			return true;
		case KEY_PAGEDOWN:
			_scroll->set_value(_scroll->get_value() + _visible_rows());
			return true;
		case KEY_HOME:
			_scroll->set_value(0);
			return true;
		case KEY_END:
			_scroll->set_value(_scroll->get_max());
			return true;
		default:
			return false;
	}
}

void HelpShortcutTable::_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventKey> key = p_event;
	if (mouse.is_valid() && mouse->is_pressed()) {
		if (mouse->get_button_index() == MOUSE_BUTTON_LEFT) {
			grab_focus();
			accept_event();
		} else if (mouse->get_button_index() == MOUSE_BUTTON_WHEEL_UP) {
			_scroll->set_value(_scroll->get_value() - 3);
			accept_event();
		} else if (mouse->get_button_index() == MOUSE_BUTTON_WHEEL_DOWN) {
			_scroll->set_value(_scroll->get_value() + 3);
			accept_event();
		}
	} else if (key.is_valid() && key->is_pressed()) {
		if (scroll_by_key(key->get_keycode())) {
			accept_event();
		}
	}
}

void HelpShortcutTable::_draw() {
	_sync_scroll();
	const Vector2 size = get_size();
	draw_rect(Rect2(Vector2(), size), XpColors::paper());
	XpDraw::border(this, Rect2(Vector2(), size), has_focus() ? XpColors::text() : XpColors::edit_border());
	const Array rows = HelpDialog::shortcuts();
	const int top = (int)_scroll->get_value();
	const int visible = _visible_rows() + 1;
	for (int offset = 0; offset < visible; offset++) {
		const int index = top + offset;
		if (index >= rows.size()) {
			break;
		}
		const double y = 1.0 + (double)(offset * ROW_HEIGHT);
		const Array row = rows[index];
		XpDraw::text_in(this, Rect2(5, y, KEYS_WIDTH, ROW_HEIGHT), row[0], XpColors::text());
		XpDraw::text_in(this, Rect2(5 + KEYS_WIDTH, y, (double)size.x - KEYS_WIDTH - 24, ROW_HEIGHT),
				row[1], XpColors::text());
	}
}

void HelpShortcutTable::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_get_scroll"), &HelpShortcutTable::_get_scroll);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &HelpShortcutTable::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("scroll_by_key", "keycode"), &HelpShortcutTable::scroll_by_key);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "_scroll", PROPERTY_HINT_NODE_TYPE, "VScrollBar", PROPERTY_USAGE_NONE), "", "_get_scroll");
}

// ---- HelpDialog ----

HelpDialog *HelpDialog::create(const Ref<HelpRequest> &p_help_request) {
	HelpDialog *dialog = memnew(HelpDialog);
	dialog->init_dialog("Notepad Help", 400.0);
	dialog->request = p_help_request;
	dialog->connect("close_requested", callable_mp(dialog, &HelpDialog::cancel));
	dialog->table = memnew(HelpShortcutTable);
	dialog->_ok = XpButton::create("OK", true);
	dialog->_ok->connect("pressed", callable_mp(dialog, &HelpDialog::cancel));
	dialog->set_content(Ui::vbox(children({
			Ui::label("Keyboard shortcuts", true), Ui::spacer(0, 6), dialog->table, Ui::spacer(0, 12),
			Ui::centered(dialog->_ok) })));
	return dialog;
}

void HelpDialog::cancel() {
	request->complete(true);
}

Control *HelpDialog::focus_target() const {
	return _ok;
}

void HelpDialog::_bind_methods() {
	ClassDB::bind_static_method("HelpDialog", D_METHOD("shortcuts"), &HelpDialog::shortcuts);
	ClassDB::bind_static_method("HelpDialog", D_METHOD("create", "help_request"), &HelpDialog::create);
	BIND_DIALOG_FIELD(HelpDialog, request, OBJECT_INFO(request, HelpRequest));
	BIND_DIALOG_FIELD(HelpDialog, table, OBJECT_INFO(table, HelpShortcutTable));
	ClassDB::bind_method(D_METHOD("cancel"), &HelpDialog::cancel);
	ClassDB::bind_method(D_METHOD("focus_target"), &HelpDialog::focus_target);
}

} // namespace godot
