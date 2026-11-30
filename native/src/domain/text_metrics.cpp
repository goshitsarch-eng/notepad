#include "domain/text_metrics.h"

#include <godot_cpp/core/math.hpp>

namespace godot {

int64_t TextMetrics::utf16_length(const String &p_text) {
	int64_t length = p_text.length();
	const char32_t *chars = p_text.ptr();
	int64_t extra = 0;
	for (int64_t index = 0; index < length; index++) {
		if ((uint32_t)chars[index] > 0xFFFF) {
			extra += 1;
		}
	}
	return length + extra;
}

Vector2i TextMetrics::caret_at(const String &p_text, int64_t p_offset) {
	int64_t end = CLAMP(p_offset, (int64_t)0, p_text.length());
	int64_t line = 1;
	int64_t line_start = 0;
	int64_t cursor = 0;
	while (true) {
		int64_t feed = p_text.find("\n", cursor);
		if (feed < 0 || feed >= end) {
			break;
		}
		line += 1;
		line_start = feed + 1;
		cursor = feed + 1;
	}
	return Vector2i(line, utf16_length(p_text.substr(line_start, end - line_start)) + 1);
}

int64_t TextMetrics::line_start(const String &p_text, int64_t p_line) {
	int64_t current = 1;
	int64_t offset = 0;
	while (current < p_line) {
		int64_t next = p_text.find("\n", offset);
		if (next < 0) {
			break;
		}
		offset = next + 1;
		current += 1;
	}
	return offset;
}

void TextMetrics::_bind_methods() {
	ClassDB::bind_static_method("TextMetrics", D_METHOD("utf16_length", "text"), &TextMetrics::utf16_length);
	ClassDB::bind_static_method("TextMetrics", D_METHOD("caret_at", "text", "offset"), &TextMetrics::caret_at);
	ClassDB::bind_static_method("TextMetrics", D_METHOD("line_count", "text"), &TextMetrics::line_count);
	ClassDB::bind_static_method("TextMetrics", D_METHOD("line_start", "text", "line"), &TextMetrics::line_start);
}

} // namespace godot
