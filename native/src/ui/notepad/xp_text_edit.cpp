#include "ui/notepad/xp_text_edit.h"

#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/style_box_empty.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>

#include "data/clipboard.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_theme.h"

namespace godot {

XpTextEdit::XpTextEdit() {
}

// What the GDScript _init did. It runs once the engine has set the control up (the theme cache
// that TextEdit reads is filled at NOTIFICATION_POSTINITIALIZE, after the C++ constructor), as a
// script's _init did.
void XpTextEdit::_initialize() {
	set_accessibility_name("Text editor");
	set_context_menu_enabled(false);
	set_empty_selection_clipboard_enabled(false);
	set_middle_mouse_paste_enabled(false);
	set_drag_and_drop_selection_enabled(false);
	set_multiple_carets_enabled(false);
	set_caret_blink_enabled(true);
	set_deselect_on_focus_loss_enabled(false);
	set_smooth_scroll_enabled(false);
	set_scroll_past_end_of_file_enabled(false);
	set_highlight_current_line(false);
	set_virtual_keyboard_enabled(false);
	set_draw_minimap(false);
	set_tab_size(8);
	set_theme(XpTheme::shared());
	configure(EditorFont::create(), true);
	// The engine runs its own handling of a key after this signal and skips it when the event
	// is marked as handled here, which is how the keys below are taken over.
	connect("gui_input", callable_mp(this, &XpTextEdit::_intercept));
	connect("lines_edited_from", callable_mp(this, &XpTextEdit::_on_lines_edited));
	get_v_scroll_bar()->connect("value_changed", callable_mp(this, &XpTextEdit::_on_scrolled));
}

void XpTextEdit::_notification(int p_what) {
	if (p_what == NOTIFICATION_POSTINITIALIZE) {
		_initialize();
	}
}

void XpTextEdit::configure(const Ref<EditorFont> &p_font, bool p_word_wrap) {
	const Ref<Font> face = XpFonts::editor(p_font);
	const int size = XpFonts::editor_size(p_font);
	add_theme_font_override("font", face);
	add_theme_font_size_override("font_size", size);
	add_theme_constant_override("line_spacing", XpFonts::editor_line_height(p_font) - (int)Math::ceil(face->get_height(size)));
	add_theme_constant_override("caret_width", 1);
	apply_palette();
	Ref<StyleBoxEmpty> margins;
	margins.instantiate();
	margins->set_content_margin(SIDE_LEFT, _PAD_LEFT);
	margins->set_content_margin(SIDE_TOP, _PAD_TOP);
	margins->set_content_margin(SIDE_RIGHT, _PAD_RIGHT);
	margins->set_content_margin(SIDE_BOTTOM, 0.0);
	for (const char *name : { "normal", "focus", "read_only" }) {
		add_theme_stylebox_override(name, margins);
	}
	set_line_wrapping_mode(p_word_wrap ? TextEdit::LINE_WRAPPING_BOUNDARY : TextEdit::LINE_WRAPPING_NONE);
	set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
}

void XpTextEdit::apply_palette() {
	add_theme_color_override("font_color", XpColors::text());
	add_theme_color_override("font_readonly_color", XpColors::text());
	// Selected text is white over the highlight, as in XP's edit control.
	add_theme_color_override("font_selected_color", XpColors::highlight_text());
	add_theme_color_override("selection_color", XpColors::highlight());
	add_theme_color_override("caret_color", XpColors::text());
	add_theme_color_override("caret_background_color", XpColors::paper());
	add_theme_color_override("current_line_color", Color(0, 0, 0, 0));
	add_theme_color_override("background_color", XpColors::paper());
}

void XpTextEdit::xp_theme_changed() {
	apply_palette();
	queue_redraw();
}

// ---- Keys that are not the engine's own ----

void XpTextEdit::_intercept(const Ref<InputEvent> &p_event) {
	if (_large.is_valid() && _intercept_windowed(p_event)) {
		accept_event();
		return;
	}
	const Ref<InputEventKey> key = p_event;
	if (key.is_null() || !key->is_pressed()) {
		return;
	}
	const bool command = key->is_ctrl_pressed() || key->is_meta_pressed();
	switch (key->get_keycode()) {
		case KEY_A:
			if (command && !key->is_alt_pressed() && !key->is_shift_pressed()) {
				select_all_document();
				accept_event();
				return;
			}
			break;
		case KEY_Z:
			if (command && !key->is_alt_pressed() && !key->is_shift_pressed()) {
				undo_edit();
				accept_event();
				return;
			}
			break;
		case KEY_HOME:
		case KEY_END:
			if (command && !key->is_alt_pressed()) {
				_go_to_document_edge(key->get_keycode() == KEY_END, key->is_shift_pressed());
				accept_event();
				return;
			}
			break;
		case KEY_TAB:
			// Tab types a tab character, replacing the selection, as in Notepad.
			if (!command && !key->is_alt_pressed() && !key->is_shift_pressed()) {
				replace_selection("\t");
				accept_event();
				return;
			}
			break;
		case KEY_BACKSPACE:
			if (key->is_alt_pressed() && !command && !key->is_shift_pressed()) {
				undo_edit();
				accept_event();
				return;
			}
			break;
		case KEY_INSERT:
			// Insert does not switch to overtype. With Ctrl it copies, and with Shift it pastes.
			if (command) {
				copy_selection();
			} else if (key->is_shift_pressed()) {
				paste_clipboard();
			}
			accept_event();
			return;
		case KEY_V:
			if (command && !key->is_alt_pressed()) {
				paste_clipboard();
				accept_event();
				return;
			}
			break;
		case KEY_X:
			if (command && !key->is_alt_pressed()) {
				cut_selection();
				accept_event();
				return;
			}
			break;
		case KEY_C:
			if (command && !key->is_alt_pressed()) {
				copy_selection();
				accept_event();
				return;
			}
			break;
		case KEY_DELETE:
			if (key->is_shift_pressed() && !command) {
				cut_selection();
				accept_event();
				return;
			}
			break;
		default:
			break;
	}
}

// The keys and clicks that a window of the document must see before the control does. Returns
// true when it took the event.
bool XpTextEdit::_intercept_windowed(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	if (mouse.is_valid()) {
		if (mouse->is_pressed()) {
			// A click puts the caret where it is, and ends any selection bigger than the window.
			_large->virtual_caret = Variant();
			_large->clear_wide();
		}
		return false;
	}
	const Ref<InputEventKey> key = p_event;
	if (key.is_null() || !key->is_pressed()) {
		return false;
	}
	const bool command = key->is_ctrl_pressed() || key->is_meta_pressed();
	if (command && !key->is_alt_pressed()) {
		switch (key->get_keycode()) {
			case KEY_A:
				_large->select_all();
				return true;
			case KEY_Z:
				undo_edit();
				return true;
			case KEY_HOME:
			case KEY_END:
				// The control moves only within its window, so the ends of the document are
				// reached here.
				_go_to_edge(key->get_keycode() == KEY_END, key->is_shift_pressed());
				return true;
			case KEY_C:
			case KEY_INSERT:
			case KEY_X:
				return false;
			default:
				break;
		}
	}
	switch (key->get_keycode()) {
		case KEY_CTRL:
		case KEY_SHIFT:
		case KEY_ALT:
		case KEY_META:
		case KEY_CAPSLOCK:
		case KEY_NUMLOCK:
		case KEY_SCROLLLOCK:
			return false;
		default:
			break;
	}
	// A key that edits or moves the caret acts at the caret, so the window first goes back to it
	// if the view was scrolled away.
	if (_large->virtual_caret.get_type() != Variant::NIL && _acts_at_caret(key, command)) {
		_large->restore_caret();
	}
	if (_large->wide.get_type() != Variant::NIL && !command) {
		return _act_on_wide_selection(key);
	}
	return false;
}

// True for a key that types, deletes or moves the caret.
bool XpTextEdit::_acts_at_caret(const Ref<InputEventKey> &p_key, bool p_command) const {
	switch (p_key->get_keycode()) {
		case KEY_LEFT:
		case KEY_RIGHT:
		case KEY_UP:
		case KEY_DOWN:
		case KEY_HOME:
		case KEY_END:
		case KEY_PAGEUP:
		case KEY_PAGEDOWN:
		case KEY_BACKSPACE:
		case KEY_DELETE:
		case KEY_ENTER:
		case KEY_KP_ENTER:
		case KEY_TAB:
			return true;
		default:
			break;
	}
	return p_key->get_unicode() >= 32 && !p_command && !p_key->is_alt_pressed();
}

// What a key does while a selection bigger than the window is active: typing or deleting
// replaces the whole of it, and moving the caret ends it.
bool XpTextEdit::_act_on_wide_selection(const Ref<InputEventKey> &p_key) {
	switch (p_key->get_keycode()) {
		case KEY_BACKSPACE:
		case KEY_DELETE:
			replace_selection("");
			return true;
		case KEY_ENTER:
		case KEY_KP_ENTER:
			replace_selection("\n");
			return true;
		case KEY_TAB:
			return false;
		case KEY_LEFT:
		case KEY_RIGHT:
		case KEY_UP:
		case KEY_DOWN:
		case KEY_HOME:
		case KEY_END:
		case KEY_PAGEUP:
		case KEY_PAGEDOWN: {
			const Vector2i caret = _large->caret_document();
			_large->clear_wide();
			deselect();
			_large->set_caret_document(caret);
			return false;
		}
		default:
			break;
	}
	if (p_key->get_unicode() >= 32 && !p_key->is_alt_pressed()) {
		replace_selection(String::chr(p_key->get_unicode()));
		return true;
	}
	return false;
}

void XpTextEdit::_go_to_edge(bool p_end, bool p_extend) {
	const Vector2i target = p_end ? _large->end_position() : Vector2i();
	if (p_extend) {
		const Vector2i anchor = _large->wide.get_type() != Variant::NIL
				? Vector2i(Dictionary(_large->wide)["anchor"])
				: _large->caret_document();
		_large->set_wide(anchor, target);
		adjust_viewport_to_caret();
		return;
	}
	_large->clear_wide();
	_large->go_to(target.x);
	if (p_end) {
		set_caret_line(get_line_count() - 1);
		set_caret_column(get_line(get_line_count() - 1).length());
		adjust_viewport_to_caret();
	}
}

void XpTextEdit::_on_lines_edited(int64_t p_from_line, int64_t p_to_line) {
	if (_large.is_valid()) {
		_large->on_edited(p_from_line, p_to_line);
	}
}

void XpTextEdit::_on_scrolled(double p_value) {
	if (_large.is_valid()) {
		_large->on_scrolled();
	}
}

// ---- The document ----

int64_t XpTextEdit::document_version() const {
	return _large.is_valid() ? _large->version : (int64_t)get_version();
}

String XpTextEdit::document_text() {
	return _large.is_valid() ? _large->full_text() : get_text();
}

int64_t XpTextEdit::document_line_count() const {
	return _large.is_valid() ? _large->total_lines() : (int64_t)get_line_count();
}

bool XpTextEdit::has_text() const {
	if (_large.is_valid()) {
		return true;
	}
	return get_line_count() > 1 || get_line(0).length() > 0;
}

int64_t XpTextEdit::caret_document_line() {
	return _large.is_valid() ? (int64_t)_large->caret_document().x : (int64_t)get_caret_line();
}

String XpTextEdit::caret_prefix() {
	if (_large.is_valid()) {
		const Vector2i position = _large->caret_document();
		return _large->line_at(position.x).substr(0, position.y);
	}
	// While the text is being replaced the caret can briefly name a line that is gone.
	const int64_t line = Math::clamp((int64_t)get_caret_line(), (int64_t)0, (int64_t)get_line_count() - 1);
	return get_line(line).substr(0, get_caret_column());
}

bool XpTextEdit::has_document_selection() const {
	return has_selection() || (_large.is_valid() && _large->wide.get_type() != Variant::NIL);
}

String XpTextEdit::selected_document_text() {
	if (_large.is_valid() && _large->wide.get_type() != Variant::NIL) {
		const String full = _large->full_text();
		const Vector2i offsets = selection_offsets(full);
		return full.substr(offsets.x, offsets.y - offsets.x);
	}
	return get_selected_text();
}

bool XpTextEdit::can_undo_edit() const {
	return _large.is_valid() ? _large->can_undo() : has_undo();
}

void XpTextEdit::undo_edit() {
	if (_large.is_valid()) {
		_large->undo();
	} else if (has_undo()) {
		undo();
	}
}

void XpTextEdit::select_all_document() {
	if (_large.is_valid()) {
		_large->select_all();
	} else {
		select_all();
	}
}

void XpTextEdit::move_caret_to_end() {
	_go_to_document_edge(true, false);
}

void XpTextEdit::_go_to_document_edge(bool p_end, bool p_extend) {
	if (_large.is_valid()) {
		_go_to_edge(p_end, p_extend);
		return;
	}
	const int64_t target_line = p_end ? get_line_count() - 1 : 0;
	const int64_t target_col = p_end ? get_line(target_line).length() : 0;
	if (p_extend) {
		const int64_t origin_line = has_selection() ? get_selection_origin_line() : get_caret_line();
		const int64_t origin_col = has_selection() ? get_selection_origin_column() : get_caret_column();
		select(origin_line, origin_col, target_line, target_col);
	} else {
		deselect();
	}
	set_caret_line(target_line);
	set_caret_column(target_col);
	adjust_viewport_to_caret();
}

void XpTextEdit::go_to_document_line(int64_t p_line) {
	if (_large.is_valid()) {
		_large->go_to(p_line - 1);
		return;
	}
	const int64_t target = Math::clamp(p_line, (int64_t)1, (int64_t)get_line_count());
	deselect();
	set_caret_line(target - 1);
	set_caret_column(0);
	adjust_viewport_to_caret();
}

void XpTextEdit::replace_document(const String &p_value) {
	if (_large.is_null() && p_value.length() >= LARGE_DOCUMENT_CHARACTERS) {
		_enter_windowed();
	}
	if (_large.is_valid()) {
		_large->restore_caret();
		_large->replace_range(Vector2i(), _large->end_position(), p_value);
		_large->go_to(0);
		return;
	}
	begin_complex_operation();
	select_all();
	replace_selection(p_value);
	set_caret_line(0);
	set_caret_column(0);
	deselect();
	end_complex_operation();
	adjust_viewport_to_caret();
}

void XpTextEdit::replace_selection(const String &p_value) {
	if (_large.is_null() && p_value.length() >= LARGE_DOCUMENT_CHARACTERS) {
		_enter_windowed();
	}
	if (_large.is_valid()) {
		_large->restore_caret();
		if (_large->wide.get_type() != Variant::NIL || p_value.length() > LargeDocument::WINDOW_CHARS) {
			const String full = _large->full_text();
			const Vector2i offsets = selection_offsets(full);
			_large->replace_range(position_of(full, offsets.x), position_of(full, offsets.y), p_value);
			return;
		}
	}
	begin_complex_operation();
	if (has_selection()) {
		delete_selection();
	}
	if (!p_value.is_empty()) {
		insert_text_at_caret(p_value);
	}
	end_complex_operation();
}

void XpTextEdit::copy_selection() {
	if (has_document_selection()) {
		Clipboard::set_text(selected_document_text());
	}
}

void XpTextEdit::cut_selection() {
	if (!has_document_selection()) {
		return;
	}
	Clipboard::set_text(selected_document_text());
	replace_selection("");
}

void XpTextEdit::paste_clipboard() {
	const String pasted = Clipboard::get_text();
	if (pasted.is_empty()) {
		return;
	}
	replace_selection(pasted.replace("\r\n", "\n"));
}

void XpTextEdit::load_document(const String &p_content) {
	if (p_content.length() >= LARGE_DOCUMENT_CHARACTERS) {
		_start_windowed(p_content.split("\n"));
		return;
	}
	if (_large.is_valid()) {
		_stop_windowed();
	}
	set_text(p_content);
	clear_undo_history();
	set_caret_line(0);
	set_caret_column(0);
	deselect();
	set_v_scroll(0);
	set_h_scroll(0);
}

// Moves what the control holds into a window of a large document, as when a big paste has made
// a small document large.
void XpTextEdit::_enter_windowed() {
	if (_large.is_valid()) {
		return;
	}
	const String full = get_text();
	const Vector2i offsets = selection_offsets(full);
	const Vector2i start = position_of(full, offsets.x);
	_start_windowed(full.split("\n"), start);
	if (offsets.y > offsets.x) {
		_large->select_range(start, position_of(full, offsets.y));
	}
}

void XpTextEdit::_start_windowed(const PackedStringArray &p_lines, const Vector2i &p_caret) {
	const bool first = _large.is_null();
	const int64_t base_version = document_version();
	if (first) {
		_large = LargeDocument::create(this);
	}
	_large->build(p_lines, p_caret.x, p_caret.y);
	// The count of edits goes on from where it was, so a document that was changed is still
	// changed, and an earlier count is never reached again.
	_large->version = base_version + 1;
	if (first) {
		emit_signal("windowed_changed", true);
	}
}

void XpTextEdit::_stop_windowed() {
	_large.unref();
	emit_signal("windowed_changed", false);
}

// ---- Offsets ----

int64_t XpTextEdit::caret_offset(const String &p_full_text) {
	if (_large.is_valid()) {
		const Vector2i position = _large->caret_document();
		return offset_of(p_full_text, position.x, position.y);
	}
	return offset_of(p_full_text, get_caret_line(), get_caret_column());
}

Vector2i XpTextEdit::selection_offsets(const String &p_full_text) {
	if (_large.is_valid() && _large->wide.get_type() != Variant::NIL) {
		const Dictionary wide = _large->wide;
		const Vector2i anchor = wide["anchor"];
		const Vector2i caret = wide["caret"];
		const int64_t first = offset_of(p_full_text, anchor.x, anchor.y);
		const int64_t second = offset_of(p_full_text, caret.x, caret.y);
		return Vector2i(Math::min(first, second), Math::max(first, second));
	}
	const int64_t shift = _large.is_valid() ? _large->win_start : 0;
	if (!has_selection()) {
		const int64_t caret_at = caret_offset(p_full_text);
		return Vector2i(caret_at, caret_at);
	}
	const int64_t start = offset_of(p_full_text, get_selection_from_line() + shift, get_selection_from_column());
	const int64_t end = offset_of(p_full_text, get_selection_to_line() + shift, get_selection_to_column());
	return Vector2i(Math::min(start, end), Math::max(start, end));
}

void XpTextEdit::select_offsets(const String &p_full_text, int64_t p_start, int64_t p_end) {
	const Vector2i from = position_of(p_full_text, p_start);
	const Vector2i to = position_of(p_full_text, p_end);
	if (_large.is_valid()) {
		_large->select_range(from, to);
		return;
	}
	select(from.x, from.y, to.x, to.y);
	set_caret_line(to.x);
	set_caret_column(to.y);
	adjust_viewport_to_caret();
}

int64_t XpTextEdit::offset_of(const String &p_full_text, int64_t p_line, int64_t p_column) {
	int64_t cursor = 0;
	for (int64_t index = 0; index < p_line; index++) {
		const int64_t feed = p_full_text.find("\n", cursor);
		if (feed < 0) {
			return p_full_text.length();
		}
		cursor = feed + 1;
	}
	return Math::min(cursor + p_column, p_full_text.length());
}

Vector2i XpTextEdit::position_of(const String &p_full_text, int64_t p_offset) {
	const int64_t clamped = Math::clamp(p_offset, (int64_t)0, p_full_text.length());
	// String.count treats an end of 0 as "to the end of the string", so offset 0 is its own case.
	int64_t line = 0;
	int64_t line_start = 0;
	if (clamped > 0) {
		line = p_full_text.count("\n", 0, clamped);
		line_start = p_full_text.rfind("\n", clamped - 1) + 1;
	}
	return Vector2i(line, clamped - line_start);
}

void XpTextEdit::_bind_methods() {
	ClassDB::bind_integer_constant(get_class_static(), "", "LARGE_DOCUMENT_CHARACTERS", LARGE_DOCUMENT_CHARACTERS);
	ClassDB::bind_method(D_METHOD("configure", "font", "word_wrap"), &XpTextEdit::configure);
	ClassDB::bind_method(D_METHOD("apply_palette"), &XpTextEdit::apply_palette);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpTextEdit::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("is_windowed"), &XpTextEdit::is_windowed);
	ClassDB::bind_method(D_METHOD("large_document"), &XpTextEdit::large_document);
	ClassDB::bind_method(D_METHOD("document_version"), &XpTextEdit::document_version);
	ClassDB::bind_method(D_METHOD("document_text"), &XpTextEdit::document_text);
	ClassDB::bind_method(D_METHOD("document_line_count"), &XpTextEdit::document_line_count);
	ClassDB::bind_method(D_METHOD("has_text"), &XpTextEdit::has_text);
	ClassDB::bind_method(D_METHOD("caret_document_line"), &XpTextEdit::caret_document_line);
	ClassDB::bind_method(D_METHOD("caret_prefix"), &XpTextEdit::caret_prefix);
	ClassDB::bind_method(D_METHOD("has_document_selection"), &XpTextEdit::has_document_selection);
	ClassDB::bind_method(D_METHOD("selected_document_text"), &XpTextEdit::selected_document_text);
	ClassDB::bind_method(D_METHOD("can_undo_edit"), &XpTextEdit::can_undo_edit);
	ClassDB::bind_method(D_METHOD("undo_edit"), &XpTextEdit::undo_edit);
	ClassDB::bind_method(D_METHOD("select_all_document"), &XpTextEdit::select_all_document);
	ClassDB::bind_method(D_METHOD("move_caret_to_end"), &XpTextEdit::move_caret_to_end);
	ClassDB::bind_method(D_METHOD("go_to_document_line", "line"), &XpTextEdit::go_to_document_line);
	ClassDB::bind_method(D_METHOD("replace_document", "value"), &XpTextEdit::replace_document);
	ClassDB::bind_method(D_METHOD("replace_selection", "value"), &XpTextEdit::replace_selection);
	ClassDB::bind_method(D_METHOD("copy_selection"), &XpTextEdit::copy_selection);
	ClassDB::bind_method(D_METHOD("cut_selection"), &XpTextEdit::cut_selection);
	ClassDB::bind_method(D_METHOD("paste_clipboard"), &XpTextEdit::paste_clipboard);
	ClassDB::bind_method(D_METHOD("load_document", "content"), &XpTextEdit::load_document);
	ClassDB::bind_method(D_METHOD("caret_offset", "full_text"), &XpTextEdit::caret_offset);
	ClassDB::bind_method(D_METHOD("selection_offsets", "full_text"), &XpTextEdit::selection_offsets);
	ClassDB::bind_method(D_METHOD("select_offsets", "full_text", "start", "end"), &XpTextEdit::select_offsets);
	ClassDB::bind_static_method("XpTextEdit", D_METHOD("offset_of", "full_text", "line", "column"), &XpTextEdit::offset_of);
	ClassDB::bind_static_method("XpTextEdit", D_METHOD("position_of", "full_text", "offset"), &XpTextEdit::position_of);
	// F5 was pressed in the text.
	ADD_SIGNAL(MethodInfo("time_date_requested"));
	// The document is shown through a window now, or no longer is.
	ADD_SIGNAL(MethodInfo("windowed_changed", PropertyInfo(Variant::BOOL, "active")));
	// The window moved, the scroll position changed or the document changed size, so a scroll
	// bar of the whole document should be read again.
	ADD_SIGNAL(MethodInfo("document_changed"));
}

} // namespace godot
