#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "domain/header_footer_line.h"

namespace godot {

// What the printed page needs from the text: header and footer codes, and tab stops.
class PrintText : public RefCounted {
	GDCLASS(PrintText, RefCounted)

public:
	// Fills in the codes Notepad's Page Setup accepts in a header or footer:
	// `&f` the file name, `&p` the page number, `&d` the date, `&t` the time, `&&` an
	// ampersand, and `&l`, `&c` and `&r`, which align the text after them left, centre or
	// right. Text is centred until a code says otherwise. Codes may be upper or lower case.
	// An `&` followed by anything else is kept as typed. [p_now] is a datetime dictionary.
	static Ref<HeaderFooterLine> expand_header_footer(const String &p_template, const String &p_file_name, int64_t p_page, const Dictionary &p_now);
	// Replaces each tab in [p_line] with spaces up to the next tab stop, [p_tab_width]
	// columns apart, so tab-separated columns line up in the monospaced printout as they do on
	// screen.
	static String expand_tabs(const String &p_line, int64_t p_tab_width = 8);

protected:
	static void _bind_methods();
};

} // namespace godot
