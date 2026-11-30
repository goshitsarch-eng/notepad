#include "ui/notepad/large_document.h"

#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>

#include "core/async.h"
#include "ui/notepad/xp_text_edit.h"

namespace godot {

namespace {

// Reads a line without asking for a writable copy of the array, which would copy a shared one.
inline const String &line_of(const PackedStringArray &p_lines, int64_t p_index) {
	return p_lines[p_index];
}

} // namespace

LargeDocument::LargeDocument() {
	history.instantiate();
}

Ref<LargeDocument> LargeDocument::create(XpTextEdit *p_control) {
	Ref<LargeDocument> document;
	document.instantiate();
	document->set_edit(p_control);
	return document;
}

XpTextEdit *LargeDocument::get_edit() const {
	return _edit_valid() ? edit : nullptr;
}

void LargeDocument::set_edit(XpTextEdit *p_value) {
	edit = p_value;
	edit_id = p_value != nullptr ? ObjectID(p_value->get_instance_id()) : ObjectID();
}

bool LargeDocument::_edit_valid() const {
	return edit != nullptr && ObjectDB::get_instance(edit_id) != nullptr;
}

// ---- Building ----

// Starts over with p_lines as the document, the window at p_start_line. The control is given
// the lines that are in the window.
void LargeDocument::build(const PackedStringArray &p_lines, int64_t p_start_line, int64_t p_start_column, bool p_keep_history) {
	before = PackedStringArray();
	shadow = PackedStringArray();
	win_start = 0;
	after = p_lines.duplicate();
	after.reverse();
	if (!p_keep_history) {
		history->clear();
	}
	wide = Variant();
	virtual_caret = Variant();
	teleport(p_start_line, CARET, Vector2i(p_start_line, p_start_column));
}

String LargeDocument::line_at(int64_t p_document_line) const {
	if (p_document_line < win_start) {
		return line_of(before, p_document_line);
	}
	const int64_t end = win_start + shadow.size();
	if (p_document_line >= end) {
		return line_of(after, after.size() - 1 - (p_document_line - end));
	}
	return line_of(shadow, p_document_line - win_start);
}

// The whole text. It is put together once and kept until the next edit, so Find Next on a big
// document does not do it again for every press.
String LargeDocument::full_text() {
	if (_cache_version == version && _cache_valid) {
		return _cache;
	}
	const String feed = "\n";
	PackedStringArray parts;
	if (!before.is_empty()) {
		parts.append(feed.join(before));
	}
	parts.append(edit->get_text());
	if (!after.is_empty()) {
		PackedStringArray below = after.duplicate();
		below.reverse();
		parts.append(feed.join(below));
	}
	_cache = feed.join(parts);
	_cache_version = version;
	_cache_valid = true;
	return _cache;
}

// ---- Moving the window ----

// Moves the window to hold the lines around p_target_line, and puts the view as p_place says.
// The caret stays where it was in the document, unless p_caret gives another place for it.
void LargeDocument::teleport(int64_t p_target_line, int64_t p_place, const Variant &p_caret) {
	const Vector2i keep = p_caret.get_type() != Variant::NIL ? Vector2i(p_caret) : caret_document();
	const int64_t total = total_lines();
	const int64_t target = Math::clamp(p_target_line, (int64_t)0, Math::max(total - 1, (int64_t)0));
	// Every line above the target goes into `before`, and the target and all below it into `after`.
	before.append_array(shadow);
	shadow = PackedStringArray();
	if (target < before.size()) {
		PackedStringArray moved = before.slice(target);
		moved.reverse();
		after.append_array(moved);
		before.resize(target);
	} else if (target > before.size()) {
		const int64_t count = target - before.size();
		PackedStringArray taken = after.slice(after.size() - count);
		taken.reverse();
		before.append_array(taken);
		after.resize(after.size() - count);
	}
	// The window is some lines back from the target and some forward.
	PackedStringArray window = _take_back(WINDOW_CHARS / 3);
	win_start = before.size();
	window.append_array(_take_forward(WINDOW_CHARS * 2 / 3));
	shadow = window;
	_set_window_text();
	const int64_t local = target - win_start;
	switch (p_place) {
		case FIRST_VISIBLE:
			edit->set_line_as_first_visible(local);
			break;
		case CENTER:
			edit->set_line_as_first_visible(Math::max(local - 10, (int64_t)0));
			break;
		default:
			break;
	}
	set_caret_document(keep);
	_apply_wide();
	edit->emit_signal("document_changed");
	_place_after_layout(target, p_place);
}

// The control works out how far it can scroll only when it has laid its new text out, so a view
// position asked for at once is cut short. It is asked for again after the next frame.
//
// The GDScript version awaited the tree's process_frame. A GDScript coroutine keeps its instance
// alive while it waits, so the coroutine holds a reference to this document until the frame.
void LargeDocument::_place_after_layout(int64_t p_target, int64_t p_place) {
	_generation += 1;
	const int64_t generation = _generation;
	_placing = true;
	if (!edit->is_inside_tree()) {
		_placing = false;
		return;
	}
	_wait_for_layout(Ref<LargeDocument>(this), edit->get_tree(), generation, p_target, p_place);
}

Task<void> LargeDocument::_wait_for_layout(Ref<LargeDocument> p_self, SceneTree *p_tree, int64_t p_generation, int64_t p_target, int64_t p_place) {
	co_await await_signal(p_tree, "process_frame");
	_after_layout(p_self, p_generation, p_target, p_place);
}

void LargeDocument::_after_layout(const Ref<LargeDocument> &p_self, int64_t p_generation, int64_t p_target, int64_t p_place) {
	LargeDocument *self = p_self.ptr();
	if (p_generation != self->_generation || !self->_edit_valid() || !self->edit->is_inside_tree()) {
		return;
	}
	self->_placing = false;
	if (self->shadow.is_empty()) {
		return;
	}
	XpTextEdit *edit = self->edit;
	if (p_place == FIRST_VISIBLE) {
		edit->set_line_as_first_visible(Math::clamp(p_target - self->win_start, (int64_t)0, self->shadow.size() - 1));
	} else if (self->virtual_caret.get_type() == Variant::NIL && p_place == CENTER) {
		edit->center_viewport_to_caret();
	} else if (self->virtual_caret.get_type() == Variant::NIL) {
		edit->adjust_viewport_to_caret();
	}
	edit->emit_signal("document_changed");
	self->_schedule_check();
}

// Takes lines from the end of `before`, about p_budget characters of them, and returns them in
// order.
PackedStringArray LargeDocument::_take_back(int64_t p_budget) {
	int64_t index = before.size();
	int64_t chars = 0;
	int64_t count = 0;
	while (index > 0 && chars < p_budget && count < MAX_WINDOW_LINES / 3) {
		index -= 1;
		count += 1;
		chars += line_of(before, index).length() + 1;
	}
	PackedStringArray lines = before.slice(index);
	before.resize(index);
	return lines;
}

// Takes lines from the end of `after`, which are the lines just below the window, about
// p_budget characters of them (and at least one), and returns them in order.
PackedStringArray LargeDocument::_take_forward(int64_t p_budget) {
	int64_t index = after.size();
	int64_t chars = 0;
	int64_t count = 0;
	while (index > 0 && (chars < p_budget || count < 1) && count < MAX_WINDOW_LINES * 2 / 3) {
		index -= 1;
		count += 1;
		chars += line_of(after, index).length() + 1;
	}
	PackedStringArray lines = after.slice(index);
	lines.reverse();
	after.resize(index);
	return lines;
}

void LargeDocument::_set_window_text() {
	_syncing += 1;
	edit->set_text(String("\n").join(shadow));
	edit->clear_undo_history();
	_syncing -= 1;
}

// Makes sure the window holds the document lines p_first to p_last, moving it if not.
void LargeDocument::ensure_window(int64_t p_first, int64_t p_last) {
	if (p_first >= win_start && p_last < win_start + shadow.size()) {
		return;
	}
	teleport(p_first, CENTER);
}

// Scrolls the view so that p_line is the first one in it.
void LargeDocument::scroll_to(int64_t p_line) {
	const int64_t target = Math::clamp(p_line, (int64_t)0, Math::max(total_lines() - 1, (int64_t)0));
	const int64_t local = target - win_start;
	const int64_t visible = _visible_lines();
	const int64_t low = before.is_empty() ? 0 : _trigger();
	const int64_t high = after.is_empty() ? 0 : _trigger();
	if (local >= low && local + visible < shadow.size() - high) {
		edit->set_line_as_first_visible(local);
		edit->emit_signal("document_changed");
		_schedule_check();
	} else {
		teleport(target, FIRST_VISIBLE);
	}
}

int64_t LargeDocument::_visible_lines() {
	if (!edit->is_inside_tree()) {
		return 20;
	}
	return Math::max((int64_t)edit->get_last_full_visible_line() - (int64_t)edit->get_first_visible_line() + 1, (int64_t)5);
}

int64_t LargeDocument::_trigger() {
	return Math::max((int64_t)60, _visible_lines() * 2);
}

// The scroll bar of the whole document: its position, its size, and what one page is.
Dictionary LargeDocument::scroll_state() {
	const int64_t first = edit->is_inside_tree() ? (int64_t)edit->get_first_visible_line() : 0;
	Dictionary state;
	state["value"] = win_start + first;
	state["max"] = total_lines();
	state["page"] = _visible_lines();
	return state;
}

// The view scrolled. The window is looked at when things are quiet, not in the middle of it.
void LargeDocument::on_scrolled() {
	edit->emit_signal("document_changed");
	_schedule_check();
}

void LargeDocument::_schedule_check() {
	if (_check_pending) {
		return;
	}
	_check_pending = true;
	callable_mp(this, &LargeDocument::check_edges).call_deferred();
}

// Moves the window when the view is close to one of its edges, and drops the far end when it has
// grown too big.
void LargeDocument::check_edges() {
	_check_pending = false;
	if (!_edit_valid()) {
		return;
	}
	if (_syncing > 0 || _placing || shadow.is_empty() || !edit->is_inside_tree()) {
		return;
	}
	edit->clear_undo_history();
	const int64_t first = edit->get_first_visible_line();
	const int64_t last = Math::min((int64_t)edit->get_last_full_visible_line(), shadow.size() - 1);
	const int64_t trigger = _trigger();
	bool moved = false;
	if (first < trigger && !before.is_empty()) {
		_extend_up();
		moved = true;
	} else if (last > shadow.size() - 1 - trigger && !after.is_empty()) {
		_extend_down();
		moved = true;
	}
	if (moved) {
		_trim();
		_apply_wide();
		edit->emit_signal("document_changed");
	}
}

void LargeDocument::_extend_up() {
	PackedStringArray lines = _take_back(CHUNK_CHARS);
	if (lines.is_empty()) {
		return;
	}
	const int64_t added = lines.size();
	const int64_t first = edit->get_first_visible_line();
	_syncing += 1;
	edit->insert_text(String("\n").join(lines) + "\n", 0, 0);
	lines.append_array(shadow);
	shadow = lines;
	win_start = before.size();
	edit->set_line_as_first_visible(first + added);
	_syncing -= 1;
}

void LargeDocument::_extend_down() {
	const PackedStringArray lines = _take_forward(CHUNK_CHARS);
	if (lines.is_empty()) {
		return;
	}
	_syncing += 1;
	const int64_t last = edit->get_line_count() - 1;
	edit->insert_text("\n" + String("\n").join(lines), last, edit->get_line(last).length());
	shadow.append_array(lines);
	_syncing -= 1;
}

// Drops lines from whichever end of the window is farther from the view, while the window is too
// big, and keeping room beyond the view.
void LargeDocument::_trim() {
	int64_t chars = 0;
	const int64_t lines = shadow.size();
	for (int64_t index = 0; index < lines; index++) {
		chars += line_of(shadow, index).length() + 1;
	}
	if (chars <= MAX_WINDOW_CHARS && shadow.size() <= MAX_WINDOW_LINES) {
		return;
	}
	const int64_t first = edit->get_first_visible_line();
	const int64_t last = Math::min((int64_t)edit->get_last_full_visible_line(), shadow.size() - 1);
	const int64_t keep = _trigger() * 3;
	const int64_t room_above = first - keep;
	const int64_t room_below = shadow.size() - 1 - last - keep;
	if (room_above >= room_below && room_above > 0) {
		_drop_top(_lines_to_drop_from_top(room_above, chars));
	} else if (room_below > 0) {
		_drop_bottom(_lines_to_drop_from_bottom(room_below, chars));
	}
}

int64_t LargeDocument::_lines_to_drop_from_top(int64_t p_room, int64_t p_chars) const {
	int64_t dropped = 0;
	int64_t remaining = p_chars;
	while (dropped < p_room && (remaining > WINDOW_CHARS || shadow.size() - dropped > MAX_WINDOW_LINES / 2)) {
		remaining -= line_of(shadow, dropped).length() + 1;
		dropped += 1;
	}
	return dropped;
}

int64_t LargeDocument::_lines_to_drop_from_bottom(int64_t p_room, int64_t p_chars) const {
	int64_t dropped = 0;
	int64_t remaining = p_chars;
	while (dropped < p_room && (remaining > WINDOW_CHARS || shadow.size() - dropped > MAX_WINDOW_LINES / 2)) {
		remaining -= line_of(shadow, shadow.size() - 1 - dropped).length() + 1;
		dropped += 1;
	}
	return dropped;
}

void LargeDocument::_drop_top(int64_t p_count) {
	if (p_count <= 0 || p_count >= shadow.size()) {
		return;
	}
	const Vector2i caret = caret_document();
	const int64_t first = edit->get_first_visible_line();
	before.append_array(shadow.slice(0, p_count));
	_syncing += 1;
	edit->remove_text(0, 0, p_count, 0);
	shadow = shadow.slice(p_count);
	win_start += p_count;
	edit->set_line_as_first_visible(Math::max(first - p_count, (int64_t)0));
	_syncing -= 1;
	set_caret_document(caret);
}

void LargeDocument::_drop_bottom(int64_t p_count) {
	const int64_t n = shadow.size();
	if (p_count <= 0 || p_count >= n) {
		return;
	}
	const Vector2i caret = caret_document();
	PackedStringArray moved = shadow.slice(n - p_count);
	moved.reverse();
	after.append_array(moved);
	_syncing += 1;
	edit->remove_text(n - p_count - 1, edit->get_line(n - p_count - 1).length(), n - 1, edit->get_line(n - 1).length());
	shadow.resize(n - p_count);
	_syncing -= 1;
	set_caret_document(caret);
}

// ---- Keeping up with edits ----

// Called for each edit of the control, with the lines it touched. The edit is written into the
// shadow of the window, and into the undo list.
void LargeDocument::on_edited(int64_t p_from_line, int64_t p_to_line) {
	if (_syncing > 0) {
		return;
	}
	const int64_t count = edit->get_line_count();
	const int64_t delta = count - shadow.size();
	int64_t old_lo;
	int64_t old_hi;
	int64_t new_lo;
	int64_t new_hi;
	if (p_to_line >= p_from_line && p_to_line - p_from_line == delta) {
		old_lo = p_from_line;
		old_hi = p_from_line;
		new_lo = p_from_line;
		new_hi = p_to_line;
	} else if (p_to_line < p_from_line && p_to_line - p_from_line == delta) {
		old_lo = p_to_line;
		old_hi = p_from_line;
		new_lo = p_to_line;
		new_hi = p_to_line;
	} else {
		// What the control did is not what was expected, so the window is read again whole.
		old_lo = 0;
		old_hi = shadow.size() - 1;
		new_lo = 0;
		new_hi = count - 1;
	}
	old_hi = Math::min(old_hi, shadow.size() - 1);
	const PackedStringArray removed = shadow.slice(old_lo, old_hi + 1);
	PackedStringArray inserted;
	for (int64_t index = new_lo; index < new_hi + 1; index++) {
		inserted.append(edit->get_line(index));
	}
	PackedStringArray head = shadow.slice(0, old_lo);
	head.append_array(inserted);
	head.append_array(shadow.slice(old_hi + 1));
	shadow = head;
	version += 1;
	history->record(win_start + old_lo, removed, inserted);
	wide = Variant();
	virtual_caret = Variant();
	_schedule_check();
	edit->emit_signal("document_changed");
}

void LargeDocument::undo() {
	const Ref<EditHistoryEntry> entry = history->take();
	if (entry.is_null()) {
		return;
	}
	restore_caret();
	if (entry->whole) {
		const int64_t caret_line = entry->line;
		build(entry->removed, caret_line, 0, true);
		version += 1;
		return;
	}
	const int64_t count = entry->inserted.size();
	ensure_window(entry->line, entry->line + count - 1);
	const int64_t local = entry->line - win_start;
	_syncing += 1;
	edit->remove_text(local, 0, local + count - 1, edit->get_line(local + count - 1).length());
	edit->insert_text(String("\n").join(entry->removed), local, 0);
	PackedStringArray head = shadow.slice(0, local);
	head.append_array(entry->removed);
	head.append_array(shadow.slice(local + count));
	shadow = head;
	_syncing -= 1;
	version += 1;
	// The caret goes to where the two versions of the line first differ, which is where the
	// change was made.
	int64_t column = 0;
	const String restored = line_of(entry->removed, 0);
	const String undone = line_of(entry->inserted, 0);
	while (column < restored.length() && column < undone.length() && restored[column] == undone[column]) {
		column += 1;
	}
	edit->deselect();
	edit->set_caret_line(local);
	edit->set_caret_column(Math::min(column, (int64_t)edit->get_line(local).length()));
	edit->adjust_viewport_to_caret();
	wide = Variant();
	virtual_caret = Variant();
	_schedule_check();
	edit->emit_signal("document_changed");
}

// ---- Caret and selection ----

// The caret's place in the document, as a Vector2i of line and column.
Vector2i LargeDocument::caret_document() {
	if (virtual_caret.get_type() != Variant::NIL) {
		return virtual_caret;
	}
	if (shadow.is_empty()) {
		return Vector2i();
	}
	return Vector2i(win_start + edit->get_caret_line(), edit->get_caret_column());
}

// Puts the caret at p_position of the document. When that is outside the window, the control's
// caret goes to the nearest end of the window and the real place is remembered.
void LargeDocument::set_caret_document(const Vector2i &p_position) {
	const int64_t local = p_position.x - win_start;
	if (local >= 0 && local < shadow.size()) {
		edit->set_caret_line(local);
		edit->set_caret_column(Math::min((int64_t)p_position.y, (int64_t)edit->get_line(local).length()));
		virtual_caret = Variant();
		return;
	}
	virtual_caret = p_position;
	if (local < 0) {
		edit->set_caret_line(0);
		edit->set_caret_column(0);
	} else {
		const int64_t last = edit->get_line_count() - 1;
		edit->set_caret_line(last);
		edit->set_caret_column(edit->get_line(last).length());
	}
}

// Brings the window back to the caret, when the view has been scrolled away from it.
void LargeDocument::restore_caret() {
	if (virtual_caret.get_type() == Variant::NIL) {
		return;
	}
	const Vector2i position = virtual_caret;
	teleport(position.x, CENTER, position);
}

// Selects from p_from to p_to, two document positions, with the caret at the end, and scrolls
// them into view.
void LargeDocument::select_range(const Vector2i &p_from, const Vector2i &p_to) {
	wide = Variant();
	ensure_window(p_from.x, p_to.x);
	const int64_t first_line = p_from.x - win_start;
	int64_t last_line = p_to.x - win_start;
	last_line = Math::min(last_line, shadow.size() - 1);
	edit->select(first_line, Math::min((int64_t)p_from.y, (int64_t)edit->get_line(first_line).length()),
			last_line, Math::min((int64_t)p_to.y, (int64_t)edit->get_line(last_line).length()));
	virtual_caret = Variant();
	edit->set_caret_line(last_line);
	edit->set_caret_column(Math::min((int64_t)p_to.y, (int64_t)edit->get_line(last_line).length()));
	edit->adjust_viewport_to_caret();
}

// Puts the caret at the start of document line p_line and shows it.
void LargeDocument::go_to(int64_t p_line) {
	wide = Variant();
	const int64_t target = Math::clamp(p_line, (int64_t)0, total_lines() - 1);
	ensure_window(target, target);
	edit->deselect();
	virtual_caret = Variant();
	edit->set_caret_line(target - win_start);
	edit->set_caret_column(0);
	edit->adjust_viewport_to_caret();
}

// The last position of the document.
Vector2i LargeDocument::end_position() const {
	const int64_t last = total_lines() - 1;
	return Vector2i(last, line_at(last).length());
}

// Selects the whole document.
void LargeDocument::select_all() {
	set_wide(Vector2i(), end_position());
}

// A selection from p_anchor to p_caret that may be bigger than the window. The window goes to
// the caret.
void LargeDocument::set_wide(const Vector2i &p_anchor, const Vector2i &p_caret) {
	Dictionary selection;
	selection["anchor"] = p_anchor;
	selection["caret"] = p_caret;
	wide = selection;
	ensure_window(p_caret.x, p_caret.x);
	virtual_caret = Variant();
	_apply_wide();
	edit->emit_signal("document_changed");
}

// Shows as much of the wide selection as the window holds.
void LargeDocument::_apply_wide() {
	if (wide.get_type() == Variant::NIL || shadow.is_empty()) {
		return;
	}
	const Dictionary selection = wide;
	Vector2i from = selection["anchor"];
	Vector2i to = selection["caret"];
	if (_after(from, to)) {
		const Vector2i swapped = from;
		from = to;
		to = swapped;
	}
	const Vector2i window_end(win_start + shadow.size() - 1, line_of(shadow, shadow.size() - 1).length());
	if (_after(Vector2i(win_start, 0), to) || _after(from, window_end)) {
		edit->deselect();
		return;
	}
	if (_after(Vector2i(win_start, 0), from)) {
		from = Vector2i(win_start, 0);
	}
	if (_after(to, window_end)) {
		to = window_end;
	}
	edit->select(from.x - win_start, from.y, to.x - win_start, to.y);
	const Vector2i caret = selection["caret"];
	if (caret.x - win_start >= 0 && caret.x - win_start < shadow.size()) {
		edit->set_caret_line(caret.x - win_start);
		edit->set_caret_column(Math::min((int64_t)caret.y, (int64_t)edit->get_line(caret.x - win_start).length()));
	}
}

// Replaces the wide selection, or the whole document, by p_value, as one entry of the undo list
// when it is not too big. The caret goes after the new text.
void LargeDocument::replace_range(const Vector2i &p_from, const Vector2i &p_to, const String &p_value) {
	const String full = full_text();
	const int64_t start = XpTextEdit::offset_of(full, p_from.x, p_from.y);
	const int64_t end = XpTextEdit::offset_of(full, p_to.x, p_to.y);
	const PackedStringArray old_lines = full.split("\n");
	const String combined = full.substr(0, start) + p_value + full.substr(end);
	const PackedStringArray new_lines = combined.split("\n");
	const int64_t caret_offset = start + p_value.length();
	const Vector2i caret = XpTextEdit::position_of(combined, caret_offset);
	const bool fits = full.length() + combined.length() <= history->max_characters;
	build(new_lines, caret.x, caret.y, true);
	if (fits) {
		history->record(0, old_lines, new_lines, true);
	} else {
		history->clear();
	}
	version += 1;
	edit->center_viewport_to_caret();
	edit->emit_signal("document_changed");
}

void LargeDocument::_bind_methods() {
	BIND_ENUM_CONSTANT(CARET);
	BIND_ENUM_CONSTANT(FIRST_VISIBLE);
	BIND_ENUM_CONSTANT(CENTER);
	ClassDB::bind_integer_constant(get_class_static(), "", "WINDOW_CHARS", WINDOW_CHARS);
	ClassDB::bind_integer_constant(get_class_static(), "", "CHUNK_CHARS", CHUNK_CHARS);
	ClassDB::bind_integer_constant(get_class_static(), "", "MAX_WINDOW_CHARS", MAX_WINDOW_CHARS);
	ClassDB::bind_integer_constant(get_class_static(), "", "MAX_WINDOW_LINES", MAX_WINDOW_LINES);

	ClassDB::bind_static_method("LargeDocument", D_METHOD("create", "control"), &LargeDocument::create);
	ClassDB::bind_method(D_METHOD("build", "lines", "start_line", "start_column", "keep_history"), &LargeDocument::build, DEFVAL(0), DEFVAL(0), DEFVAL(false));
	ClassDB::bind_method(D_METHOD("total_lines"), &LargeDocument::total_lines);
	ClassDB::bind_method(D_METHOD("line_at", "document_line"), &LargeDocument::line_at);
	ClassDB::bind_method(D_METHOD("full_text"), &LargeDocument::full_text);
	ClassDB::bind_method(D_METHOD("version_number"), &LargeDocument::version_number);
	ClassDB::bind_method(D_METHOD("teleport", "target_line", "place", "caret"), &LargeDocument::teleport, DEFVAL(CARET), DEFVAL(Variant()));
	ClassDB::bind_method(D_METHOD("ensure_window", "first", "last"), &LargeDocument::ensure_window);
	ClassDB::bind_method(D_METHOD("scroll_to", "line"), &LargeDocument::scroll_to);
	ClassDB::bind_method(D_METHOD("scroll_state"), &LargeDocument::scroll_state);
	ClassDB::bind_method(D_METHOD("on_scrolled"), &LargeDocument::on_scrolled);
	ClassDB::bind_method(D_METHOD("check_edges"), &LargeDocument::check_edges);
	ClassDB::bind_method(D_METHOD("on_edited", "from_line", "to_line"), &LargeDocument::on_edited);
	ClassDB::bind_method(D_METHOD("can_undo"), &LargeDocument::can_undo);
	ClassDB::bind_method(D_METHOD("undo"), &LargeDocument::undo);
	ClassDB::bind_method(D_METHOD("caret_document"), &LargeDocument::caret_document);
	ClassDB::bind_method(D_METHOD("set_caret_document", "position"), &LargeDocument::set_caret_document);
	ClassDB::bind_method(D_METHOD("restore_caret"), &LargeDocument::restore_caret);
	ClassDB::bind_method(D_METHOD("select_range", "from", "to"), &LargeDocument::select_range);
	ClassDB::bind_method(D_METHOD("go_to", "line"), &LargeDocument::go_to);
	ClassDB::bind_method(D_METHOD("end_position"), &LargeDocument::end_position);
	ClassDB::bind_method(D_METHOD("select_all"), &LargeDocument::select_all);
	ClassDB::bind_method(D_METHOD("set_wide", "anchor", "caret"), &LargeDocument::set_wide);
	ClassDB::bind_method(D_METHOD("clear_wide"), &LargeDocument::clear_wide);
	ClassDB::bind_method(D_METHOD("replace_range", "from", "to", "value"), &LargeDocument::replace_range);

	ClassDB::bind_method(D_METHOD("get_edit"), &LargeDocument::get_edit);
	ClassDB::bind_method(D_METHOD("set_edit", "value"), &LargeDocument::set_edit);
	ClassDB::bind_method(D_METHOD("get_before"), &LargeDocument::get_before);
	ClassDB::bind_method(D_METHOD("set_before", "value"), &LargeDocument::set_before);
	ClassDB::bind_method(D_METHOD("get_after"), &LargeDocument::get_after);
	ClassDB::bind_method(D_METHOD("set_after", "value"), &LargeDocument::set_after);
	ClassDB::bind_method(D_METHOD("get_shadow"), &LargeDocument::get_shadow);
	ClassDB::bind_method(D_METHOD("set_shadow", "value"), &LargeDocument::set_shadow);
	ClassDB::bind_method(D_METHOD("get_win_start"), &LargeDocument::get_win_start);
	ClassDB::bind_method(D_METHOD("set_win_start", "value"), &LargeDocument::set_win_start);
	ClassDB::bind_method(D_METHOD("get_version"), &LargeDocument::get_version);
	ClassDB::bind_method(D_METHOD("set_version", "value"), &LargeDocument::set_version);
	ClassDB::bind_method(D_METHOD("get_history"), &LargeDocument::get_history);
	ClassDB::bind_method(D_METHOD("set_history", "value"), &LargeDocument::set_history);
	ClassDB::bind_method(D_METHOD("get_virtual_caret"), &LargeDocument::get_virtual_caret);
	ClassDB::bind_method(D_METHOD("set_virtual_caret", "value"), &LargeDocument::set_virtual_caret);
	ClassDB::bind_method(D_METHOD("get_wide"), &LargeDocument::get_wide);
	ClassDB::bind_method(D_METHOD("set_wide_field", "value"), &LargeDocument::set_wide_field);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "edit", PROPERTY_HINT_NODE_TYPE, "XpTextEdit"), "set_edit", "get_edit");
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "before"), "set_before", "get_before");
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "after"), "set_after", "get_after");
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "shadow"), "set_shadow", "get_shadow");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "win_start"), "set_win_start", "get_win_start");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "version"), "set_version", "get_version");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "history", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "EditHistory"), "set_history", "get_history");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "virtual_caret", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_virtual_caret", "get_virtual_caret");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "wide", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_wide_field", "get_wide");
}

} // namespace godot
