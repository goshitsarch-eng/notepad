#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

#include "domain/match_range.h"
#include "domain/replace_all_result.h"
#include "domain/search_options.h"

namespace godot {

// Plain-text search with XP's Find options.
class TextSearch : public RefCounted {
	GDCLASS(TextSearch, RefCounted)

public:
	// Finds the next match, or the previous one when SearchOptions.forward is false.
	// Forward searches look at or after [p_from]; backward searches end at or before it.
	// Like XP Notepad, the search stops at the ends of the document and does not wrap. Returns
	// null when nothing matches.
	static Ref<MatchRange> find(const String &p_text, const Ref<SearchOptions> &p_options, int64_t p_from);
	// Replaces every acceptable match in [p_text] with [p_replacement].
	static Ref<ReplaceAllResult> replace_all(const String &p_text, const Ref<SearchOptions> &p_options, const String &p_replacement);
	// Drops the shared regular expression when the extension unloads.
	static void cleanup();

protected:
	static void _bind_methods();

private:
	static int64_t _index_of(const String &p_text, const SearchOptions &p_options, int64_t p_from);
	static bool _is_acceptable(const String &p_text, int64_t p_start, int64_t p_end, const SearchOptions &p_options);
	static bool _is_word_character(char32_t p_character);
};

} // namespace godot
