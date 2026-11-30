#include "data/pdf_builder.h"

#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "data/text_codec.h"
#include "domain/print_text.h"

namespace godot {

namespace {
// Courier's characters are 0.6 em wide.
constexpr double COURIER_ADVANCE = 0.6;
constexpr double LEADING = 1.15;
// The share of the type size above the baseline, for placing a line in its box.
constexpr double ASCENT = 0.8;
} // namespace

PackedByteArray PdfBuilder::build(const String &p_text, const String &p_document_name, const Ref<PageSetup> &p_setup, const Dictionary &p_now) {
	ERR_FAIL_COND_V(p_setup.is_null(), PackedByteArray());
	const PageSetup &setup = **p_setup;
	double left = setup.left_inches * POINTS_PER_INCH;
	double right = setup.right_inches * POINTS_PER_INCH;
	double top = setup.top_inches * POINTS_PER_INCH;
	double bottom = setup.bottom_inches * POINTS_PER_INCH;
	double width = PAGE_WIDTH - left - right;
	double note_height = NOTE_SIZE * LEADING;
	double body_leading = BODY_SIZE * LEADING;
	double body_height = PAGE_HEIGHT - top - bottom - 2.0 * note_height;
	int64_t lines_per_page = MAX((int64_t)1, (int64_t)Math::floor(body_height / body_leading));
	int64_t columns = MAX((int64_t)1, (int64_t)Math::floor(width / (BODY_SIZE * COURIER_ADVANCE)));

	PackedStringArray lines = _wrap_lines(p_text, columns);
	Array pages;
	int64_t index = 0;
	while (index < lines.size() || pages.is_empty()) {
		pages.push_back(lines.slice(index, index + lines_per_page));
		index += lines_per_page;
	}

	PackedStringArray contents;
	for (int64_t page_index = 0; page_index < pages.size(); page_index++) {
		PackedStringArray stream;
		int64_t page_number = page_index + 1;
		stream.push_back(_note(setup.header, p_document_name, page_number, p_now,
				left, width, PAGE_HEIGHT - top - NOTE_SIZE * ASCENT));
		double y = PAGE_HEIGHT - top - note_height - BODY_SIZE * ASCENT;
		PackedStringArray page_lines = pages[page_index];
		for (const String &line : page_lines) {
			if (!line.is_empty()) {
				stream.push_back(_text_at(left, y, line, BODY_SIZE));
			}
			y -= body_leading;
		}
		stream.push_back(_note(setup.footer, p_document_name, page_number, p_now,
				left, width, bottom + note_height - NOTE_SIZE * ASCENT));
		contents.push_back(String("").join(stream));
	}
	return _assemble(contents, p_document_name);
}

// The lines of [p_text], each at most [p_columns] characters, with tabs expanded.
// A line that is too long is broken after its last space that fits, or in the middle of a
// word when it has none.
PackedStringArray PdfBuilder::_wrap_lines(const String &p_text, int64_t p_columns) {
	PackedStringArray out;
	for (const String &raw : p_text.split("\n")) {
		String line = PrintText::expand_tabs(raw);
		while (line.length() > p_columns) {
			int64_t cut = line.rfind(" ", p_columns);
			if (cut <= 0) {
				out.push_back(line.substr(0, p_columns));
				line = line.substr(p_columns);
			} else {
				out.push_back(line.substr(0, cut));
				line = line.substr(cut + 1);
			}
		}
		out.push_back(line);
	}
	return out;
}

// The header or footer [p_template] as drawing commands, with its parts aligned left,
// centre and right. Centred text alone spans the page; left and right parts share the
// width in thirds.
String PdfBuilder::_note(const String &p_template, const String &p_document_name, int64_t p_page, const Dictionary &p_now,
		double p_left, double p_width, double p_baseline) {
	Ref<HeaderFooterLine> line = PrintText::expand_header_footer(p_template, p_document_name, p_page, p_now);
	double advance = NOTE_SIZE * COURIER_ADVANCE;
	PackedStringArray commands;
	if (line->left.is_empty() && line->right.is_empty()) {
		double x = p_left + (p_width - line->center.length() * advance) / 2.0;
		commands.push_back(_text_at(x, p_baseline, line->center, NOTE_SIZE));
		return String("").join(commands);
	}
	double third = p_width / 3.0;
	commands.push_back(_text_at(p_left, p_baseline, line->left, NOTE_SIZE));
	commands.push_back(_text_at(
			p_left + third + (third - line->center.length() * advance) / 2.0,
			p_baseline, line->center, NOTE_SIZE));
	commands.push_back(_text_at(
			p_left + p_width - line->right.length() * advance, p_baseline, line->right, NOTE_SIZE));
	return String("").join(commands);
}

String PdfBuilder::_text_at(double p_x, double p_y, const String &p_text, double p_size) {
	if (p_text.is_empty()) {
		return "";
	}
	return vformat("BT /F1 %s Tf %s %s Td <%s> Tj ET\n",
			_number(p_size), _number(p_x), _number(p_y), TextCodec::encode_ansi(p_text).hex_encode().to_upper());
}

String PdfBuilder::_number(double p_value) {
	return vformat("%.2f", p_value).rstrip("0").rstrip(".");
}

PackedByteArray PdfBuilder::_assemble(const PackedStringArray &p_contents, const String &p_document_name) {
	// Objects: 1 catalog, 2 page tree, 3 font, 4 information, then a page and its content
	// stream for each page.
	int64_t count = p_contents.size();
	PackedStringArray objects;
	PackedStringArray page_refs;
	for (int64_t index = 0; index < count; index++) {
		page_refs.push_back(vformat("%d 0 R", 5 + index * 2));
	}
	objects.push_back("<< /Type /Catalog /Pages 2 0 R >>");
	objects.push_back(vformat("<< /Type /Pages /Kids [%s] /Count %d >>", String(" ").join(page_refs), count));
	objects.push_back("<< /Type /Font /Subtype /Type1 /BaseFont /Courier /Encoding /WinAnsiEncoding >>");
	objects.push_back(vformat("<< /Title <%s> /Producer (XP Notepad) >>", _utf16_hex(p_document_name)));
	for (int64_t index = 0; index < count; index++) {
		objects.push_back(String("<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] ")
				+ vformat("/Resources << /Font << /F1 3 0 R >> >> /Contents %d 0 R >>", 6 + index * 2));
		objects.push_back(vformat("<< /Length %d >>\nstream\n%sendstream", p_contents[index].length(), p_contents[index]));
	}

	String out = "%PDF-1.4\n";
	PackedInt32Array offsets;
	for (int64_t index = 0; index < objects.size(); index++) {
		offsets.push_back(out.length());
		out += vformat("%d 0 obj\n%s\nendobj\n", index + 1, objects[index]);
	}
	int64_t xref_at = out.length();
	out += vformat("xref\n0 %d\n0000000000 65535 f \n", objects.size() + 1);
	for (int32_t offset : offsets) {
		out += vformat("%010d 00000 n \n", offset);
	}
	out += vformat("trailer\n<< /Size %d /Root 1 0 R /Info 4 0 R >>\nstartxref\n%d\n%%%%EOF\n",
			objects.size() + 1, xref_at);
	return out.to_ascii_buffer();
}

String PdfBuilder::_utf16_hex(const String &p_text) {
	PackedByteArray bytes;
	bytes.push_back(0xFE);
	bytes.push_back(0xFF);
	PackedByteArray utf16 = p_text.to_utf16_buffer();
	const uint8_t *source = utf16.ptr();
	int64_t size = utf16.size();
	for (int64_t index = 0; index + 1 < size; index += 2) {
		bytes.push_back(source[index + 1]);
		bytes.push_back(source[index]);
	}
	return bytes.hex_encode().to_upper();
}

void PdfBuilder::_bind_methods() {
	ClassDB::bind_static_method("PdfBuilder", D_METHOD("page_width"), &PdfBuilder::page_width);
	ClassDB::bind_static_method("PdfBuilder", D_METHOD("page_height"), &PdfBuilder::page_height);
	ClassDB::bind_static_method("PdfBuilder", D_METHOD("points_per_inch"), &PdfBuilder::points_per_inch);
	ClassDB::bind_static_method("PdfBuilder", D_METHOD("body_size"), &PdfBuilder::body_size);
	ClassDB::bind_static_method("PdfBuilder", D_METHOD("note_size"), &PdfBuilder::note_size);
	ClassDB::bind_static_method("PdfBuilder", D_METHOD("build", "text", "document_name", "setup", "now"), &PdfBuilder::build);
}

} // namespace godot
