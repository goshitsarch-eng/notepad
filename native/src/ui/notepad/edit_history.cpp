#include "ui/notepad/edit_history.h"

#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

namespace godot {

int64_t EditHistoryEntry::characters() const {
	int64_t total = 0;
	for (int64_t index = 0; index < removed.size(); index++) {
		total += removed[index].length() + 1;
	}
	for (int64_t index = 0; index < inserted.size(); index++) {
		total += inserted[index].length() + 1;
	}
	return total;
}

void EditHistoryEntry::_bind_methods() {
	ClassDB::bind_method(D_METHOD("characters"), &EditHistoryEntry::characters);
	ClassDB::bind_method(D_METHOD("get_line"), &EditHistoryEntry::get_line);
	ClassDB::bind_method(D_METHOD("set_line", "value"), &EditHistoryEntry::set_line);
	ClassDB::bind_method(D_METHOD("get_removed"), &EditHistoryEntry::get_removed);
	ClassDB::bind_method(D_METHOD("set_removed", "value"), &EditHistoryEntry::set_removed);
	ClassDB::bind_method(D_METHOD("get_inserted"), &EditHistoryEntry::get_inserted);
	ClassDB::bind_method(D_METHOD("set_inserted", "value"), &EditHistoryEntry::set_inserted);
	ClassDB::bind_method(D_METHOD("get_whole"), &EditHistoryEntry::get_whole);
	ClassDB::bind_method(D_METHOD("set_whole", "value"), &EditHistoryEntry::set_whole);
	ClassDB::bind_method(D_METHOD("get_time_ms"), &EditHistoryEntry::get_time_ms);
	ClassDB::bind_method(D_METHOD("set_time_ms", "value"), &EditHistoryEntry::set_time_ms);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "line"), "set_line", "get_line");
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "removed"), "set_removed", "get_removed");
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "inserted"), "set_inserted", "get_inserted");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "whole"), "set_whole", "get_whole");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "time_ms"), "set_time_ms", "get_time_ms");
}

EditHistory::EditHistory() {
	clock = Callable(Time::get_singleton(), "get_ticks_msec");
}

void EditHistory::record(int64_t p_line, const PackedStringArray &p_removed, const PackedStringArray &p_inserted, bool p_whole) {
	if (p_removed == p_inserted) {
		return;
	}
	const int64_t now = clock.call();
	if (!p_whole && !_entries.empty() && _try_join(p_line, p_removed, p_inserted, now)) {
		return;
	}
	Ref<EditHistoryEntry> entry;
	entry.instantiate();
	entry->line = p_line;
	entry->removed = p_removed;
	entry->inserted = p_inserted;
	entry->whole = p_whole;
	entry->time_ms = now;
	_entries.push_back(entry);
	_characters += entry->characters();
	_trim();
}

bool EditHistory::_try_join(int64_t p_line, const PackedStringArray &p_removed, const PackedStringArray &p_inserted, int64_t p_now) {
	const Ref<EditHistoryEntry> last = _entries.back();
	if (last->whole || p_now - last->time_ms > join_within_ms) {
		return false;
	}
	// Only changes inside one line join, and only when this one starts from what the last one made.
	if (last->removed.size() != 1 || last->inserted.size() != 1 || p_removed.size() != 1 || p_inserted.size() != 1) {
		return false;
	}
	if (p_line != last->line || p_removed[0] != last->inserted[0]) {
		return false;
	}
	const int64_t last_growth = last->inserted[0].length() - last->removed[0].length();
	const int64_t growth = p_inserted[0].length() - p_removed[0].length();
	// A run of typing, or a run of deleting, but not one then the other.
	if (last_growth * growth <= 0 || Math::abs(last_growth + growth) > JOINABLE_CHARACTERS) {
		return false;
	}
	_characters -= last->characters();
	last->inserted = p_inserted;
	last->time_ms = p_now;
	_characters += last->characters();
	return true;
}

Ref<EditHistoryEntry> EditHistory::take() {
	if (_entries.empty()) {
		return Ref<EditHistoryEntry>();
	}
	Ref<EditHistoryEntry> entry = _entries.back();
	_entries.pop_back();
	_characters -= entry->characters();
	return entry;
}

void EditHistory::clear() {
	_entries.clear();
	_characters = 0;
}

void EditHistory::_trim() {
	while (_entries.size() > 1 && ((int64_t)_entries.size() > max_entries || _characters > max_characters)) {
		_characters -= _entries[0]->characters();
		_entries.erase(_entries.begin());
	}
}

void EditHistory::_bind_methods() {
	ClassDB::bind_integer_constant(get_class_static(), "", "JOINABLE_CHARACTERS", JOINABLE_CHARACTERS);
	ClassDB::bind_method(D_METHOD("can_undo"), &EditHistory::can_undo);
	ClassDB::bind_method(D_METHOD("size"), &EditHistory::size);
	ClassDB::bind_method(D_METHOD("record", "line", "removed", "inserted", "whole"), &EditHistory::record, DEFVAL(false));
	ClassDB::bind_method(D_METHOD("take"), &EditHistory::take);
	ClassDB::bind_method(D_METHOD("clear"), &EditHistory::clear);
	ClassDB::bind_method(D_METHOD("get_max_entries"), &EditHistory::get_max_entries);
	ClassDB::bind_method(D_METHOD("set_max_entries", "value"), &EditHistory::set_max_entries);
	ClassDB::bind_method(D_METHOD("get_max_characters"), &EditHistory::get_max_characters);
	ClassDB::bind_method(D_METHOD("set_max_characters", "value"), &EditHistory::set_max_characters);
	ClassDB::bind_method(D_METHOD("get_join_within_ms"), &EditHistory::get_join_within_ms);
	ClassDB::bind_method(D_METHOD("set_join_within_ms", "value"), &EditHistory::set_join_within_ms);
	ClassDB::bind_method(D_METHOD("get_clock"), &EditHistory::get_clock);
	ClassDB::bind_method(D_METHOD("set_clock", "value"), &EditHistory::set_clock);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "max_entries"), "set_max_entries", "get_max_entries");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "max_characters"), "set_max_characters", "get_max_characters");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "join_within_ms"), "set_join_within_ms", "get_join_within_ms");
	ADD_PROPERTY(PropertyInfo(Variant::CALLABLE, "clock"), "set_clock", "get_clock");
}

} // namespace godot
