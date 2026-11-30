#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

#include "domain/page_setup.h"

namespace godot {

// Lays the text out as a PDF on letter paper with the File > Page Setup margins, header and
// footer. Pure code, so the layout can be checked without a printer. The text is set in
// Courier, one of the fonts every PDF viewer has, so nothing is embedded.
class PdfBuilder : public RefCounted {
	GDCLASS(PdfBuilder, RefCounted)

public:
	static constexpr double PAGE_WIDTH = 612.0;
	static constexpr double PAGE_HEIGHT = 792.0;
	static constexpr double POINTS_PER_INCH = 72.0;
	static constexpr double BODY_SIZE = 10.0;
	static constexpr double NOTE_SIZE = 9.0;

	// Were the PAGE_WIDTH, PAGE_HEIGHT, POINTS_PER_INCH, BODY_SIZE and NOTE_SIZE constants.
	static double page_width() { return PAGE_WIDTH; }
	static double page_height() { return PAGE_HEIGHT; }
	static double points_per_inch() { return POINTS_PER_INCH; }
	static double body_size() { return BODY_SIZE; }
	static double note_size() { return NOTE_SIZE; }

	// Builds the PDF bytes. [p_now] is a datetime dictionary that fills the `&d` and `&t`
	// codes; it is a parameter so a test can fix it.
	static PackedByteArray build(const String &p_text, const String &p_document_name, const Ref<PageSetup> &p_setup, const Dictionary &p_now);

protected:
	static void _bind_methods();

private:
	static PackedStringArray _wrap_lines(const String &p_text, int64_t p_columns);
	static String _note(const String &p_template, const String &p_document_name, int64_t p_page, const Dictionary &p_now,
			double p_left, double p_width, double p_baseline);
	static String _text_at(double p_x, double p_y, const String &p_text, double p_size);
	static String _number(double p_value);
	static PackedByteArray _assemble(const PackedStringArray &p_contents, const String &p_document_name);
	static String _utf16_hex(const String &p_text);
};

} // namespace godot
