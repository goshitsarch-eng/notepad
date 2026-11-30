#pragma once

#include <vector>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {

// One entry of an EditHistory (was the inner class EditHistory.Entry). It says: the lines
// [line, line + removed.size()) of the document were replaced by inserted, and are put back by
// undoing it.
class EditHistoryEntry : public RefCounted {
	GDCLASS(EditHistoryEntry, RefCounted)

public:
	int64_t line = 0;
	PackedStringArray removed;
	PackedStringArray inserted;
	// True for a change of the whole document: removed and inserted are all its lines, and line
	// is 0.
	bool whole = false;
	int64_t time_ms = 0;

	int64_t characters() const;

	int64_t get_line() const { return line; }
	void set_line(int64_t p_value) { line = p_value; }
	PackedStringArray get_removed() const { return removed; }
	void set_removed(const PackedStringArray &p_value) { removed = p_value; }
	PackedStringArray get_inserted() const { return inserted; }
	void set_inserted(const PackedStringArray &p_value) { inserted = p_value; }
	bool get_whole() const { return whole; }
	void set_whole(bool p_value) { whole = p_value; }
	int64_t get_time_ms() const { return time_ms; }
	void set_time_ms(int64_t p_value) { time_ms = p_value; }

protected:
	static void _bind_methods();
};

// The undo list of a document that is edited through a window of its lines. The window can
// move between two edits, so the list keeps each change as lines of the whole document, not as
// a step of the text control, which forgets when the window moves.
//
// Typing and deleting one character at a time join into one entry when they follow each other
// closely, as the editor's own undo does.
class EditHistory : public RefCounted {
	GDCLASS(EditHistory, RefCounted)

public:
	// A change that is joined to the one before it adds or takes at most this many characters.
	static constexpr int64_t JOINABLE_CHARACTERS = 64;

	int64_t max_entries = 200;
	// Cap on the text the list holds. The oldest entries go first.
	int64_t max_characters = 16 * 1024 * 1024;
	// How soon after the last change the next one may be joined to it, in milliseconds.
	int64_t join_within_ms = 600;
	// Returns the time in milliseconds. Tests replace it.
	Callable clock;

	EditHistory();

	bool can_undo() const { return !_entries.empty(); }
	int64_t size() const { return (int64_t)_entries.size(); }
	// Records that removed lines at line were replaced by inserted.
	void record(int64_t p_line, const PackedStringArray &p_removed, const PackedStringArray &p_inserted, bool p_whole = false);
	// Takes the newest entry off the list and returns it, or null when there is none.
	Ref<EditHistoryEntry> take();
	void clear();

	int64_t get_max_entries() const { return max_entries; }
	void set_max_entries(int64_t p_value) { max_entries = p_value; }
	int64_t get_max_characters() const { return max_characters; }
	void set_max_characters(int64_t p_value) { max_characters = p_value; }
	int64_t get_join_within_ms() const { return join_within_ms; }
	void set_join_within_ms(int64_t p_value) { join_within_ms = p_value; }
	Callable get_clock() const { return clock; }
	void set_clock(const Callable &p_value) { clock = p_value; }

protected:
	static void _bind_methods();

private:
	std::vector<Ref<EditHistoryEntry>> _entries;
	int64_t _characters = 0;

	bool _try_join(int64_t p_line, const PackedStringArray &p_removed, const PackedStringArray &p_inserted, int64_t p_now);
	void _trim();
};

} // namespace godot
