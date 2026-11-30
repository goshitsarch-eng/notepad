#include "domain/search_options.h"

namespace godot {

Ref<SearchOptions> SearchOptions::create(const String &p_query, bool p_match_case, bool p_whole_word, bool p_forward) {
	Ref<SearchOptions> options;
	options.instantiate();
	options->query = p_query;
	options->match_case = p_match_case;
	options->whole_word = p_whole_word;
	options->forward = p_forward;
	return options;
}

Ref<SearchOptions> SearchOptions::copy_with(const Dictionary &p_changes) const {
	return create(
			p_changes.get("query", query),
			p_changes.get("match_case", match_case),
			p_changes.get("whole_word", whole_word),
			p_changes.get("forward", forward));
}

void SearchOptions::_bind_methods() {
	ClassDB::bind_static_method("SearchOptions", D_METHOD("create", "search_query", "search_match_case", "search_whole_word", "search_forward"), &SearchOptions::create, DEFVAL(""), DEFVAL(false), DEFVAL(false), DEFVAL(true));
	ClassDB::bind_method(D_METHOD("copy_with", "changes"), &SearchOptions::copy_with);
	ClassDB::bind_method(D_METHOD("get_query"), &SearchOptions::get_query);
	ClassDB::bind_method(D_METHOD("set_query", "query"), &SearchOptions::set_query);
	ClassDB::bind_method(D_METHOD("get_match_case"), &SearchOptions::get_match_case);
	ClassDB::bind_method(D_METHOD("set_match_case", "match_case"), &SearchOptions::set_match_case);
	ClassDB::bind_method(D_METHOD("get_whole_word"), &SearchOptions::get_whole_word);
	ClassDB::bind_method(D_METHOD("set_whole_word", "whole_word"), &SearchOptions::set_whole_word);
	ClassDB::bind_method(D_METHOD("get_forward"), &SearchOptions::get_forward);
	ClassDB::bind_method(D_METHOD("set_forward", "forward"), &SearchOptions::set_forward);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "query"), "set_query", "get_query");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "match_case"), "set_match_case", "get_match_case");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "whole_word"), "set_whole_word", "get_whole_word");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "forward"), "set_forward", "get_forward");
}

} // namespace godot
