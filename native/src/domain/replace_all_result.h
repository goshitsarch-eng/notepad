#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// The text after TextSearch.replace_all and how many matches were replaced.
class ReplaceAllResult : public RefCounted {
	GDCLASS(ReplaceAllResult, RefCounted)

public:
	String text;
	int64_t count = 0;

	// GDScript: ReplaceAllResult.create(text, count).
	static Ref<ReplaceAllResult> create(const String &p_text = "", int64_t p_count = 0) {
		Ref<ReplaceAllResult> result;
		result.instantiate();
		result->text = p_text;
		result->count = p_count;
		return result;
	}

	String get_text() const { return text; }
	void set_text(const String &p_v) { text = p_v; }
	int64_t get_count() const { return count; }
	void set_count(int64_t p_v) { count = p_v; }

protected:
	static void _bind_methods() {
		ClassDB::bind_static_method("ReplaceAllResult", D_METHOD("create", "result_text", "result_count"), &ReplaceAllResult::create, DEFVAL(""), DEFVAL(0));
		ClassDB::bind_method(D_METHOD("get_text"), &ReplaceAllResult::get_text);
		ClassDB::bind_method(D_METHOD("set_text", "text"), &ReplaceAllResult::set_text);
		ClassDB::bind_method(D_METHOD("get_count"), &ReplaceAllResult::get_count);
		ClassDB::bind_method(D_METHOD("set_count", "count"), &ReplaceAllResult::set_count);
		ADD_PROPERTY(PropertyInfo(Variant::STRING, "text"), "set_text", "get_text");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "count"), "set_count", "get_count");
	}
};

} // namespace godot
