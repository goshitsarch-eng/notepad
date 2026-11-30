#pragma once

#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/text_edit.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "domain/editor_font.h"
#include "ui/notepad/large_document.h"

namespace godot {

// The XP edit control, on Godot's TextEdit, which does the editing, undo, caret, selection,
// scrolling and wrapping. This adds what is particular to Notepad: Tab types a tab, Insert does
// not switch to overtype, text is pasted with LF line ends, and selected text is drawn in white
// over the blue highlight.
//
// A document of 128 thousand characters or more is edited through a window of its lines (see
// LargeDocument), because TextEdit shapes every line it holds. Everything outside this class
// asks the document methods below, which answer for the whole document either way.
class XpTextEdit : public TextEdit {
	GDCLASS(XpTextEdit, TextEdit)

public:
	// A document of at least this many characters is edited through a window.
	static constexpr int64_t LARGE_DOCUMENT_CHARACTERS = 128 * 1024;

	XpTextEdit();

	// Sets the font and the wrapping, and the colours of the current palette.
	void configure(const Ref<EditorFont> &p_font, bool p_word_wrap);
	// Puts the colours of the current palette on the text, which Dark Mode changes.
	void apply_palette();
	void xp_theme_changed();

	// ---- The document: the same answers for a small one and for one shown through a window ----
	bool is_windowed() const { return _large.is_valid(); }
	// The window of a large document, or null while the control holds all the text.
	Ref<LargeDocument> large_document() const { return _large; }
	// The number of edits so far. It moves on with every edit, and the view model compares it
	// with what it was when the document was opened or saved.
	int64_t document_version() const;
	// The whole text of the document, with LF line ends.
	String document_text();
	int64_t document_line_count() const;
	// Whether the document has any text at all, without copying it.
	bool has_text() const;
	// The caret's line in the document, counted from 0.
	int64_t caret_document_line();
	// The text of the caret's line that lies before the caret.
	String caret_prefix();
	bool has_document_selection() const;
	String selected_document_text();
	bool can_undo_edit() const;
	void undo_edit();
	void select_all_document();
	// Moves the caret to the very end of the document without selecting text, as XP Notepad
	// does before appending a .LOG timestamp.
	void move_caret_to_end();
	// Puts the caret at the start of line p_line (counted from 1, and kept within the document).
	void go_to_document_line(int64_t p_line);
	// Replaces the whole document by p_value, as Replace All does, with the caret at its start.
	void replace_document(const String &p_value);
	// Replaces the selection, or inserts at the caret, as one step of the undo list.
	void replace_selection(const String &p_value);
	void copy_selection();
	void cut_selection();
	void paste_clipboard();
	// Replaces the whole document without touching the undo list, for a document that is opened
	// or started: the list starts empty, and nothing counts as an edit. A big document is shown
	// through a window.
	void load_document(const String &p_content);

	// ---- Offsets ----
	// The document's characters are numbered from zero through all its lines, with one for each
	// line feed. These conversions work on the document's text, which the caller has fetched.

	// The offset of the caret within p_full_text.
	int64_t caret_offset(const String &p_full_text);
	// The start and end of the selection as offsets, or the caret twice when nothing is
	// selected, as a Vector2i.
	Vector2i selection_offsets(const String &p_full_text);
	// Selects the characters from p_start to p_end, with the caret at the end, and scrolls them
	// into view.
	void select_offsets(const String &p_full_text, int64_t p_start, int64_t p_end);
	static int64_t offset_of(const String &p_full_text, int64_t p_line, int64_t p_column);
	// The line and column, as a Vector2i, of the character at p_offset.
	static Vector2i position_of(const String &p_full_text, int64_t p_offset);

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	static constexpr double _PAD_LEFT = 2.0;
	static constexpr double _PAD_TOP = 1.0;
	static constexpr double _PAD_RIGHT = 2.0;

	Ref<LargeDocument> _large;

	void _initialize();

	void _intercept(const Ref<InputEvent> &p_event);
	bool _intercept_windowed(const Ref<InputEvent> &p_event);
	bool _acts_at_caret(const Ref<InputEventKey> &p_key, bool p_command) const;
	bool _act_on_wide_selection(const Ref<InputEventKey> &p_key);
	void _go_to_edge(bool p_end, bool p_extend);
	void _on_lines_edited(int64_t p_from_line, int64_t p_to_line);
	void _on_scrolled(double p_value);
	void _go_to_document_edge(bool p_end, bool p_extend);
	void _enter_windowed();
	void _start_windowed(const PackedStringArray &p_lines, const Vector2i &p_caret = Vector2i());
	void _stop_windowed();
};

} // namespace godot
