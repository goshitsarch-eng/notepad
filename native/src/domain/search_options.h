#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// What Find, Find Next, Replace and Replace All look for.
class SearchOptions : public RefCounted {
	GDCLASS(SearchOptions, RefCounted)

public:
	String query;
	bool match_case = false;
	bool whole_word = false;
	bool forward = true;

	// GDScript: SearchOptions.create(query, match_case, whole_word, forward).
	static Ref<SearchOptions> create(const String &p_query = "", bool p_match_case = false, bool p_whole_word = false, bool p_forward = true);

	Ref<SearchOptions> copy_with(const Dictionary &p_changes) const;

	String get_query() const { return query; }
	void set_query(const String &p_v) { query = p_v; }
	bool get_match_case() const { return match_case; }
	void set_match_case(bool p_v) { match_case = p_v; }
	bool get_whole_word() const { return whole_word; }
	void set_whole_word(bool p_v) { whole_word = p_v; }
	bool get_forward() const { return forward; }
	void set_forward(bool p_v) { forward = p_v; }

protected:
	static void _bind_methods();
};

} // namespace godot
