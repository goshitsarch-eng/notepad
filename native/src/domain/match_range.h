#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// A matched span [start, end) in characters.
class MatchRange : public RefCounted {
	GDCLASS(MatchRange, RefCounted)

public:
	int64_t start = 0;
	int64_t end = 0;

	// GDScript: MatchRange.create(start, end).
	static Ref<MatchRange> create(int64_t p_start = 0, int64_t p_end = 0) {
		Ref<MatchRange> range;
		range.instantiate();
		range->start = p_start;
		range->end = p_end;
		return range;
	}

	int64_t get_start() const { return start; }
	void set_start(int64_t p_v) { start = p_v; }
	int64_t get_end() const { return end; }
	void set_end(int64_t p_v) { end = p_v; }

protected:
	static void _bind_methods() {
		ClassDB::bind_static_method("MatchRange", D_METHOD("create", "range_start", "range_end"), &MatchRange::create, DEFVAL(0), DEFVAL(0));
		ClassDB::bind_method(D_METHOD("get_start"), &MatchRange::get_start);
		ClassDB::bind_method(D_METHOD("set_start", "start"), &MatchRange::set_start);
		ClassDB::bind_method(D_METHOD("get_end"), &MatchRange::get_end);
		ClassDB::bind_method(D_METHOD("set_end", "end"), &MatchRange::set_end);
		ADD_PROPERTY(PropertyInfo(Variant::INT, "start"), "set_start", "get_start");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "end"), "set_end", "get_end");
	}
};

} // namespace godot
