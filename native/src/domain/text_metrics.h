#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/vector2i.hpp>

namespace godot {

// Line and offset arithmetic over plain text. Offsets count characters (Unicode code
// points), but the column a caret reports counts UTF-16 units, as the status bar of XP
// Notepad does, so a character beyond U+FFFF takes two columns.
class TextMetrics : public RefCounted {
	GDCLASS(TextMetrics, RefCounted)

public:
	// The length of [p_text] in UTF-16 units.
	static int64_t utf16_length(const String &p_text);
	// 1-based line and column of [p_offset], as the status bar shows them. The result is
	// a Vector2i of (line, column).
	static Vector2i caret_at(const String &p_text, int64_t p_offset);
	static int64_t line_count(const String &p_text) { return p_text.count("\n") + 1; }
	// Offset where [p_line] (1-based) starts. Lines past the end resolve to the last line.
	static int64_t line_start(const String &p_text, int64_t p_line);

protected:
	static void _bind_methods();
};

} // namespace godot
