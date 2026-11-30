#include "domain/print_text.h"

#include <godot_cpp/core/error_macros.hpp>

#include "domain/time_date.h"

namespace godot {

Ref<HeaderFooterLine> PrintText::expand_header_footer(const String &p_template, const String &p_file_name, int64_t p_page, const Dictionary &p_now) {
	// The sections for "l", "c" and "r".
	String sections[3];
	int current = 1;
	int64_t length = p_template.length();
	int64_t index = 0;
	while (index < length) {
		char32_t character = p_template[index];
		if (character != '&' || index + 1 >= length) {
			sections[current] += String::chr(character);
			index += 1;
			continue;
		}
		String code = String::chr(p_template[index + 1]);
		String lower = code.to_lower();
		if (lower == "f") {
			sections[current] += p_file_name;
		} else if (lower == "p") {
			sections[current] += String::num_int64(p_page);
		} else if (lower == "d") {
			sections[current] += TimeDate::format_short_date(p_now);
		} else if (lower == "t") {
			sections[current] += TimeDate::format_short_time(p_now);
		} else if (lower == "&") {
			sections[current] += "&";
		} else if (lower == "l") {
			current = 0;
		} else if (lower == "c") {
			current = 1;
		} else if (lower == "r") {
			current = 2;
		} else {
			sections[current] += "&" + code;
		}
		index += 2;
	}
	return HeaderFooterLine::create(sections[0], sections[1], sections[2]);
}

String PrintText::expand_tabs(const String &p_line, int64_t p_tab_width) {
	if (!p_line.contains("\t")) {
		return p_line;
	}
	// GDScript stopped with a division by zero here.
	ERR_FAIL_COND_V_MSG(p_tab_width == 0, String(), "Division by zero error in operator '%'.");
	String out;
	int64_t column = 0;
	int64_t length = p_line.length();
	for (int64_t index = 0; index < length; index++) {
		char32_t character = p_line[index];
		if (character == '\t') {
			int64_t spaces = p_tab_width - column % p_tab_width;
			out += String(" ").repeat(spaces);
			column += spaces;
		} else {
			out += String::chr(character);
			column += 1;
		}
	}
	return out;
}

void PrintText::_bind_methods() {
	ClassDB::bind_static_method("PrintText", D_METHOD("expand_header_footer", "template", "file_name", "page", "now"), &PrintText::expand_header_footer);
	ClassDB::bind_static_method("PrintText", D_METHOD("expand_tabs", "line", "tab_width"), &PrintText::expand_tabs, DEFVAL(8));
}

} // namespace godot
