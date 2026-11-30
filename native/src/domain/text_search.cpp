#include "domain/text_search.h"

#include <mutex>

#include <godot_cpp/classes/reg_ex.hpp>
#include <godot_cpp/classes/reg_ex_match.hpp>
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {

namespace {
std::mutex word_character_mutex;
Ref<RegEx> word_character;
} // namespace

Ref<MatchRange> TextSearch::find(const String &p_text, const Ref<SearchOptions> &p_options, int64_t p_from) {
	ERR_FAIL_COND_V(p_options.is_null(), Ref<MatchRange>());
	const SearchOptions &options = **p_options;
	if (options.query.is_empty()) {
		return Ref<MatchRange>();
	}
	int64_t start = MIN(MAX(p_from, (int64_t)0), p_text.length());
	int64_t length = options.query.length();
	if (options.forward) {
		int64_t position = start;
		while (true) {
			int64_t index = _index_of(p_text, options, position);
			if (index < 0) {
				return Ref<MatchRange>();
			}
			if (_is_acceptable(p_text, index, index + length, options)) {
				return MatchRange::create(index, index + length);
			}
			position = index + length;
		}
	}
	Ref<MatchRange> previous;
	int64_t position = 0;
	while (true) {
		int64_t index = _index_of(p_text, options, position);
		if (index < 0 || index + length > start) {
			break;
		}
		if (_is_acceptable(p_text, index, index + length, options)) {
			previous = MatchRange::create(index, index + length);
		}
		position = index + length;
	}
	return previous;
}

Ref<ReplaceAllResult> TextSearch::replace_all(const String &p_text, const Ref<SearchOptions> &p_options, const String &p_replacement) {
	ERR_FAIL_COND_V(p_options.is_null(), Ref<ReplaceAllResult>());
	const SearchOptions &options = **p_options;
	if (options.query.is_empty()) {
		return ReplaceAllResult::create(p_text, 0);
	}
	int64_t length = options.query.length();
	PackedStringArray parts;
	int64_t copied_up_to = 0;
	int64_t count = 0;
	int64_t position = 0;
	while (true) {
		int64_t index = _index_of(p_text, options, position);
		if (index < 0) {
			break;
		}
		position = index + length;
		if (!_is_acceptable(p_text, index, index + length, options)) {
			continue;
		}
		parts.push_back(p_text.substr(copied_up_to, index - copied_up_to));
		parts.push_back(p_replacement);
		copied_up_to = index + length;
		count += 1;
	}
	if (count == 0) {
		return ReplaceAllResult::create(p_text, 0);
	}
	parts.push_back(p_text.substr(copied_up_to));
	return ReplaceAllResult::create(String("").join(parts), count);
}

int64_t TextSearch::_index_of(const String &p_text, const SearchOptions &p_options, int64_t p_from) {
	if (p_options.match_case) {
		return p_text.find(p_options.query, p_from);
	}
	return p_text.findn(p_options.query, p_from);
}

bool TextSearch::_is_acceptable(const String &p_text, int64_t p_start, int64_t p_end, const SearchOptions &p_options) {
	if (!p_options.whole_word) {
		return true;
	}
	bool before = p_start > 0 && _is_word_character(p_text[p_start - 1]);
	bool after = p_end < p_text.length() && _is_word_character(p_text[p_end]);
	return !before && !after;
}

bool TextSearch::_is_word_character(char32_t p_character) {
	Ref<RegEx> regex;
	{
		std::lock_guard<std::mutex> lock(word_character_mutex);
		if (word_character.is_null()) {
			word_character = RegEx::create_from_string("^[\\p{L}\\p{N}_]$");
		}
		regex = word_character;
	}
	return regex->search(String::chr(p_character)).is_valid();
}

void TextSearch::cleanup() {
	std::lock_guard<std::mutex> lock(word_character_mutex);
	word_character.unref();
}

void TextSearch::_bind_methods() {
	ClassDB::bind_static_method("TextSearch", D_METHOD("find", "text", "options", "from"), &TextSearch::find);
	ClassDB::bind_static_method("TextSearch", D_METHOD("replace_all", "text", "options", "replacement"), &TextSearch::replace_all);
}

} // namespace godot
