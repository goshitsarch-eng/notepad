#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "core/async.h"
#include "ui/notepad/edit_history.h"

namespace godot {

class SceneTree;
class XpTextEdit;

// A document too big for the engine's TextEdit to hold whole. TextEdit shapes every line it is
// given, which costs about 2 s and 280 MB for a megabyte of text, so a large document is edited
// through a window of its lines: the control holds the lines around what is on screen, a few
// hundred of them, and the rest wait in two stacks above and below it.
//
// The window moves as the view nears its edges, an undo list of its own survives the window
// moving, and everything else (save, Find, Replace All, Go To, the status bar) works on the whole
// document. The control shows the window, so the document's lines are numbered from the first
// line of the file and the control's lines from the first line of the window.
class LargeDocument : public RefCounted {
	GDCLASS(LargeDocument, RefCounted)

public:
	// The window is built about this big, in characters.
	static constexpr int64_t WINDOW_CHARS = 100000;
	// One step of moving the window.
	static constexpr int64_t CHUNK_CHARS = 40000;
	// Past this the end of the window farthest from the view is dropped.
	static constexpr int64_t MAX_WINDOW_CHARS = 220000;
	// The most lines a window holds, however short they are.
	static constexpr int64_t MAX_WINDOW_LINES = 4000;

	enum Place {
		CARET,
		FIRST_VISIBLE,
		CENTER,
	};

	// GDScript: LargeDocument.create(control) (was LargeDocument.new(control)).
	static Ref<LargeDocument> create(XpTextEdit *p_control);

	// ---- Building ----
	void build(const PackedStringArray &p_lines, int64_t p_start_line = 0, int64_t p_start_column = 0, bool p_keep_history = false);
	int64_t total_lines() const { return before.size() + shadow.size() + after.size(); }
	String line_at(int64_t p_document_line) const;
	String full_text();
	int64_t version_number() const { return version; }

	// ---- Moving the window ----
	void teleport(int64_t p_target_line, int64_t p_place = CARET, const Variant &p_caret = Variant());
	void ensure_window(int64_t p_first, int64_t p_last);
	void scroll_to(int64_t p_line);
	Dictionary scroll_state();
	void on_scrolled();
	void check_edges();

	// ---- Keeping up with edits ----
	void on_edited(int64_t p_from_line, int64_t p_to_line);
	bool can_undo() const { return history->can_undo(); }
	void undo();

	// ---- Caret and selection ----
	Vector2i caret_document();
	void set_caret_document(const Vector2i &p_position);
	void restore_caret();
	void select_range(const Vector2i &p_from, const Vector2i &p_to);
	void go_to(int64_t p_line);
	Vector2i end_position() const;
	void select_all();
	void set_wide(const Vector2i &p_anchor, const Vector2i &p_caret);
	void clear_wide() { wide = Variant(); }
	// Replaces the wide selection, or the whole document, by p_value.
	void replace_range(const Vector2i &p_from, const Vector2i &p_to, const String &p_value);

	XpTextEdit *edit = nullptr;
	// The lines above the window, in order: the last one is next to the window.
	PackedStringArray before;
	// The lines below the window, in reverse order: the last one is next to the window.
	PackedStringArray after;
	// What the window held when it was last looked at, to tell what an edit changed.
	PackedStringArray shadow;
	// The document line number of the window's first line.
	int64_t win_start = 0;
	// Counts the edits, as the control's own version does for a small document.
	int64_t version = 0;
	Ref<EditHistory> history;
	// Where the caret is while it lies outside the window, as a Vector2i of document line and
	// column, or null. A key typed then brings the window back to it first.
	Variant virtual_caret;
	// A selection that may be bigger than the window, such as Select All: {"anchor", "caret"} as
	// Vector2i document positions of line and column, or null.
	Variant wide;

	LargeDocument();

	XpTextEdit *get_edit() const;
	void set_edit(XpTextEdit *p_value);
	PackedStringArray get_before() const { return before; }
	void set_before(const PackedStringArray &p_value) { before = p_value; }
	PackedStringArray get_after() const { return after; }
	void set_after(const PackedStringArray &p_value) { after = p_value; }
	PackedStringArray get_shadow() const { return shadow; }
	void set_shadow(const PackedStringArray &p_value) { shadow = p_value; }
	int64_t get_win_start() const { return win_start; }
	void set_win_start(int64_t p_value) { win_start = p_value; }
	int64_t get_version() const { return version; }
	void set_version(int64_t p_value) { version = p_value; }
	Ref<EditHistory> get_history() const { return history; }
	void set_history(const Ref<EditHistory> &p_value) { history = p_value; }
	Variant get_virtual_caret() const { return virtual_caret; }
	void set_virtual_caret(const Variant &p_value) { virtual_caret = p_value; }
	Variant get_wide() const { return wide; }
	void set_wide_field(const Variant &p_value) { wide = p_value; }

protected:
	static void _bind_methods();

private:
	ObjectID edit_id;
	int _syncing = 0;
	bool _check_pending = false;
	String _cache;
	int64_t _cache_version = -1;
	bool _cache_valid = false;
	// Counts the times the window was rebuilt, so a view position promised for one is not
	// applied to the next.
	int64_t _generation = 0;
	// True from rebuilding the window until the view has been put where it belongs, which waits
	// for the control to lay its new text out.
	bool _placing = false;

	bool _edit_valid() const;
	void _place_after_layout(int64_t p_target, int64_t p_place);
	static Task<void> _wait_for_layout(Ref<LargeDocument> p_self, SceneTree *p_tree, int64_t p_generation, int64_t p_target, int64_t p_place);
	static void _after_layout(const Ref<LargeDocument> &p_self, int64_t p_generation, int64_t p_target, int64_t p_place);
	PackedStringArray _take_back(int64_t p_budget);
	PackedStringArray _take_forward(int64_t p_budget);
	void _set_window_text();
	int64_t _visible_lines();
	int64_t _trigger();
	void _schedule_check();
	void _extend_up();
	void _extend_down();
	void _trim();
	int64_t _lines_to_drop_from_top(int64_t p_room, int64_t p_chars) const;
	int64_t _lines_to_drop_from_bottom(int64_t p_room, int64_t p_chars) const;
	void _drop_top(int64_t p_count);
	void _drop_bottom(int64_t p_count);
	void _apply_wide();
	static bool _after(const Vector2i &p_a, const Vector2i &p_b) { return p_a.x > p_b.x || (p_a.x == p_b.x && p_a.y > p_b.y); }
};

} // namespace godot

VARIANT_ENUM_CAST(LargeDocument::Place);
