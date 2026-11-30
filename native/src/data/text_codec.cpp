#include "data/text_codec.h"

#include <atomic>

#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/core/math.hpp>

namespace godot {

namespace {

// Windows-1252 characters for bytes 0x80 to 0x9F. Undefined bytes map to themselves.
constexpr char32_t CP1252_HIGH[32] = {
	0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
	0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8D, 0x017D, 0x8F,
	0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
	0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178,
};

// How much of a file is looked at to tell UTF-16 without a byte order mark.
constexpr int64_t UTF16_SAMPLE_BYTES = 4096;

std::atomic<int64_t> scan_chunk_bytes{ 1024 * 1024 };

// The Windows-1252 byte for [code], or -1 when the code page lacks it.
int ansi_byte(char32_t p_code) {
	if (p_code < 0x80 || (p_code >= 0xA0 && p_code <= 0xFF)) {
		return (int)p_code;
	}
	for (int index = 0; index < 32; index++) {
		if (CP1252_HIGH[index] == p_code) {
			return 0x80 + index;
		}
	}
	return -1;
}

// The high byte of a UTF-16 unit in text of an alphabetic script, with punctuation and
// symbols: zero, up to 0x2B, or a surrogate half, which is how characters beyond U+FFFF
// such as emoji are written.
bool is_plausible_high_byte(uint8_t p_byte) {
	return p_byte <= 0x2B || (p_byte >= 0xD8 && p_byte <= 0xDF);
}

// A low surrogate has a high byte of 0xDC to 0xDF, and its low byte can be zero, as in
// U+1F600, which is 0xD83D 0xDE00. That zero does not say the file is not UTF-16.
bool is_low_surrogate_high_byte(uint8_t p_byte) {
	return p_byte >= 0xDC && p_byte <= 0xDF;
}

int unit_at(const uint8_t *p_bytes, int64_t p_position, bool p_big_endian) {
	if (p_big_endian) {
		return (p_bytes[p_position] << 8) | p_bytes[p_position + 1];
	}
	return p_bytes[p_position] | (p_bytes[p_position + 1] << 8);
}

// The length of the well formed UTF-8 sequence that starts at [index], or 0 when there is
// none. Overlong forms, surrogates and values beyond U+10FFFF are not well formed.
int64_t sequence_length(const uint8_t *p_bytes, int64_t p_index, int64_t p_size) {
	uint8_t lead = p_bytes[p_index];
	if (lead < 0x80) {
		return 1;
	}
	if (lead >= 0xC2 && lead <= 0xDF) {
		if (p_index + 1 < p_size && (p_bytes[p_index + 1] & 0xC0) == 0x80) {
			return 2;
		}
		return 0;
	}
	if (lead >= 0xE0 && lead <= 0xEF) {
		if (p_index + 2 >= p_size) {
			return 0;
		}
		uint8_t second = p_bytes[p_index + 1];
		if ((second & 0xC0) != 0x80 || (p_bytes[p_index + 2] & 0xC0) != 0x80) {
			return 0;
		}
		if (lead == 0xE0 && second < 0xA0) {
			return 0;
		}
		if (lead == 0xED && second > 0x9F) {
			return 0;
		}
		return 3;
	}
	if (lead >= 0xF0 && lead <= 0xF4) {
		if (p_index + 3 >= p_size) {
			return 0;
		}
		uint8_t second = p_bytes[p_index + 1];
		if ((second & 0xC0) != 0x80 || (p_bytes[p_index + 2] & 0xC0) != 0x80 || (p_bytes[p_index + 3] & 0xC0) != 0x80) {
			return 0;
		}
		if (lead == 0xF0 && second < 0x90) {
			return 0;
		}
		if (lead == 0xF4 && second > 0x8F) {
			return 0;
		}
		return 4;
	}
	return 0;
}

// The plain walk over [size] bytes with sequence_length: the definition of well formed
// UTF-8 here.
bool walk_is_valid_utf8(const uint8_t *p_bytes, int64_t p_size) {
	int64_t index = 0;
	while (index < p_size) {
		int64_t length = sequence_length(p_bytes, index, p_size);
		if (length == 0) {
			return false;
		}
		index += length;
	}
	return true;
}

} // namespace

String TextCodec::replacement() {
	return String::chr(0xFFFD);
}

int64_t TextCodec::get_scan_chunk_bytes() {
	return scan_chunk_bytes.load();
}

void TextCodec::set_scan_chunk_bytes(int64_t p_value) {
	scan_chunk_bytes.store(p_value);
}

Ref<TextFile> TextCodec::read_text(const PackedByteArray &p_bytes, int64_t p_encoding) {
	int64_t used = _byte_order_mark(p_bytes);
	// Detection calls a file without a mark UTF-8 only once it has checked that it is well
	// formed, so the decoder need not check it again.
	bool checked = false;
	if (used < 0) {
		if (p_encoding >= 0) {
			used = p_encoding;
		} else {
			used = detect_encoding(p_bytes);
			checked = used == FileEncoding::UTF8;
		}
	}
	return TextFile::create(decode_text(p_bytes, used, checked), used);
}

int64_t TextCodec::detect_encoding(const PackedByteArray &p_bytes) {
	int64_t marked = _byte_order_mark(p_bytes);
	if (marked >= 0) {
		return marked;
	}
	int64_t utf16 = _guess_utf16_without_mark(p_bytes);
	if (utf16 >= 0) {
		return utf16;
	}
	if (_has_high_byte(p_bytes) && _is_valid_utf8(p_bytes)) {
		return FileEncoding::UTF8;
	}
	return FileEncoding::ANSI;
}

// The encoding a byte order mark names, or -1 when the bytes start with none.
int64_t TextCodec::_byte_order_mark(const PackedByteArray &p_bytes) {
	int64_t size = p_bytes.size();
	const uint8_t *bytes = p_bytes.ptr();
	if (size >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) {
		return FileEncoding::UNICODE;
	}
	if (size >= 2 && bytes[0] == 0xFE && bytes[1] == 0xFF) {
		return FileEncoding::UNICODE_BIG_ENDIAN;
	}
	if (size >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) {
		return FileEncoding::UTF8;
	}
	return -1;
}

// Recognises UTF-16 that has no byte order mark by its zero bytes. Text in a Latin or
// Cyrillic script has a zero in the high byte of many of its characters, so in the file
// the zero bytes sit at every other place, all odd (little endian) or all even (big
// endian). Other text files have no zero bytes at all, and UTF-32 and binary data have
// them at both kinds of place, so a file that fits is UTF-16 with very little room for
// doubt. The other bytes at those places are the high bytes of the other characters, and
// in text of an alphabetic script they are small: Latin, Greek, Cyrillic, Hebrew, Arabic
// and the Indian scripts all lie below U+2C00, together with punctuation and symbols. A
// file whose bytes there are letters or digits is ASCII with a NUL here and there, such
// as the output of `find -print0`, and is left alone. A file that holds mostly Chinese,
// Japanese or Korean has hardly any zero bytes and cannot be told this way either. The
// user chooses its encoding in the Open dialog.
int64_t TextCodec::_guess_utf16_without_mark(const PackedByteArray &p_bytes) {
	int64_t length = MIN(p_bytes.size(), UTF16_SAMPLE_BYTES) & ~(int64_t)1;
	if (length < 2) {
		return -1;
	}
	const uint8_t *bytes = p_bytes.ptr();
	// For each byte order: zeros where the high bytes are, zeros where they are not, and
	// high bytes that no alphabetic script has.
	int64_t little_high = 0;
	int64_t little_low = 0;
	int64_t little_bad = 0;
	int64_t big_high = 0;
	int64_t big_low = 0;
	int64_t big_bad = 0;
	for (int64_t index = 0; index < length; index += 2) {
		uint8_t first = bytes[index];
		uint8_t second = bytes[index + 1];
		// Little endian: the second byte is the high one.
		if (second == 0) {
			little_high += 1;
		}
		if (first == 0 && !is_low_surrogate_high_byte(second)) {
			little_low += 1;
		}
		if (!is_plausible_high_byte(second)) {
			little_bad += 1;
		}
		// Big endian: the first byte is the high one.
		if (first == 0) {
			big_high += 1;
		}
		if (second == 0 && !is_low_surrogate_high_byte(first)) {
			big_low += 1;
		}
		if (!is_plausible_high_byte(first)) {
			big_bad += 1;
		}
	}
	int64_t pairs = length / 2;
	int64_t stray = pairs / 100;
	bool little = little_high * 10 >= pairs && little_low <= stray && little_bad <= stray;
	bool big = big_high * 10 >= pairs && big_low <= stray && big_bad <= stray;
	if (little == big) {
		return -1;
	}
	bool cut = p_bytes.size() > length;
	if (_looks_like_utf16_text(p_bytes, length, big, cut)) {
		return big ? FileEncoding::UNICODE_BIG_ENDIAN : FileEncoding::UNICODE;
	}
	return -1;
}

// True when the first [p_length] bytes read as UTF-16 text: surrogates come in pairs,
// and the only control characters are the ones a text file has. [p_cut] is set when
// the sample ends before the file does, so a pair may be split at its end.
bool TextCodec::_looks_like_utf16_text(const PackedByteArray &p_bytes, int64_t p_length, bool p_big_endian, bool p_cut) {
	const uint8_t *bytes = p_bytes.ptr();
	int64_t units = p_length / 2;
	int64_t index = 0;
	while (index < units) {
		int unit = unit_at(bytes, index * 2, p_big_endian);
		if (unit >= 0xD800 && unit <= 0xDBFF) {
			if (index + 1 == units) {
				if (p_cut) {
					index += 1;
					continue;
				}
				return false;
			}
			int next = unit_at(bytes, (index + 1) * 2, p_big_endian);
			if (next < 0xDC00 || next > 0xDFFF) {
				return false;
			}
			index += 1;
		} else if (unit >= 0xDC00 && unit <= 0xDFFF) {
			return false;
		} else if (unit < 0x20 && unit != 0x09 && unit != 0x0A && unit != 0x0C && unit != 0x0D) {
			return false;
		}
		index += 1;
	}
	return true;
}

String TextCodec::decode_text(const PackedByteArray &p_bytes, int64_t p_encoding, bool p_well_formed) {
	String text;
	switch (p_encoding) {
		case FileEncoding::ANSI:
			text = _decode_ansi(p_bytes);
			break;
		case FileEncoding::UNICODE:
			text = _decode_utf16(p_bytes, false);
			break;
		case FileEncoding::UNICODE_BIG_ENDIAN:
			text = _decode_utf16(p_bytes, true);
			break;
		default:
			text = _decode_utf8(p_bytes, p_well_formed);
			break;
	}
	return text.replace("\r\n", "\n");
}

bool TextCodec::can_encode_ansi(const String &p_text) {
	if (_is_ascii(p_text)) {
		return true;
	}
	const char32_t *chars = p_text.ptr();
	int64_t length = p_text.length();
	for (int64_t index = 0; index < length; index++) {
		if (ansi_byte(chars[index]) < 0) {
			return false;
		}
	}
	return true;
}

PackedByteArray TextCodec::encode_text(const String &p_text, int64_t p_encoding) {
	String crlf = p_text.replace("\r\n", "\n").replace("\n", "\r\n");
	switch (p_encoding) {
		case FileEncoding::ANSI:
			return _encode_ansi(crlf);
		case FileEncoding::UNICODE:
			return _encode_utf16(crlf, false);
		case FileEncoding::UNICODE_BIG_ENDIAN:
			return _encode_utf16(crlf, true);
		default:
			break;
	}
	PackedByteArray out;
	out.push_back(0xEF);
	out.push_back(0xBB);
	out.push_back(0xBF);
	out.append_array(crlf.to_utf8_buffer());
	return out;
}

// ---- Decoding ----

String TextCodec::_decode_ansi(const PackedByteArray &p_bytes) {
	// Every byte becomes the character with its number, which is Latin-1. Windows-1252
	// differs only in the range 0x80 to 0x9F.
	String text = _without_nul(p_bytes).get_string_from_ascii();
	int64_t length = text.length();
	if (length == 0) {
		return text;
	}
	char32_t *chars = text.ptrw();
	for (int64_t index = 0; index < length; index++) {
		char32_t character = chars[index];
		if (character >= 0x80 && character <= 0x9F) {
			chars[index] = CP1252_HIGH[character - 0x80];
		}
	}
	return text;
}

String TextCodec::_decode_utf8(const PackedByteArray &p_bytes, bool p_well_formed) {
	PackedByteArray body = p_bytes;
	const uint8_t *bytes = p_bytes.ptr();
	if (p_bytes.size() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) {
		body = p_bytes.slice(3);
	}
	if (!p_well_formed && !_is_valid_utf8(body)) {
		body = _repair_utf8(body);
	}
	return _without_nul(body).get_string_from_utf8();
}

// [p_bytes] with each NUL byte made a space, because the native decoders stop at a NUL
// and a Godot string cannot hold one. Windows Notepad shows a NUL as a space too.
PackedByteArray TextCodec::_without_nul(const PackedByteArray &p_bytes) {
	int64_t at = p_bytes.find(0);
	if (at < 0) {
		return p_bytes;
	}
	PackedByteArray copy = p_bytes.duplicate();
	uint8_t *bytes = copy.ptrw();
	int64_t size = copy.size();
	for (int64_t index = at; index < size; index++) {
		if (bytes[index] == 0) {
			bytes[index] = 0x20;
		}
	}
	return copy;
}

String TextCodec::_decode_utf16(const PackedByteArray &p_bytes, bool p_big_endian) {
	bool has_mark = false;
	const uint8_t *bytes = p_bytes.ptr();
	if (p_bytes.size() >= 2) {
		if (p_big_endian) {
			has_mark = bytes[0] == 0xFE && bytes[1] == 0xFF;
		} else {
			has_mark = bytes[0] == 0xFF && bytes[1] == 0xFE;
		}
	}
	int64_t start = has_mark ? 2 : 0;
	int64_t body_length = p_bytes.size() - start;
	int64_t count = body_length / 2;
	bool odd_byte = body_length % 2 == 1;
	PackedByteArray units = p_bytes.slice(start, start + count * 2);
	String text = _decode_utf16_units(units, p_big_endian);
	// A final byte with no partner is shown as U+FFFD, so the file's damage is visible.
	return odd_byte ? text + replacement() : text;
}

// Decodes whole UTF-16 units. A unit of zero is a NUL character, which is shown as a space,
// and a surrogate with no partner cannot be held by a Godot string, so it is shown as
// U+FFFD.
String TextCodec::_decode_utf16_units(const PackedByteArray &p_units, bool p_big_endian) {
	int64_t length = p_units.size();
	PackedByteArray little = p_units;
	if (p_big_endian) {
		little = PackedByteArray();
		little.resize(length);
		const uint8_t *units = p_units.ptr();
		uint8_t *swapped = little.ptrw();
		for (int64_t index = 0; index + 1 < length; index += 2) {
			swapped[index] = units[index + 1];
			swapped[index + 1] = units[index];
		}
	}
	if (length == 0) {
		return little.get_string_from_utf16();
	}
	uint8_t *data = little.ptrw();
	int64_t index = 0;
	while (index + 1 < length) {
		uint8_t high = data[index + 1];
		if (high == 0) {
			if (data[index] == 0) {
				data[index] = 0x20;
			}
		} else if (high >= 0xD8 && high <= 0xDF) {
			if (high <= 0xDB && index + 3 < length && data[index + 3] >= 0xDC && data[index + 3] <= 0xDF) {
				index += 4;
				continue;
			}
			data[index] = 0xFD;
			data[index + 1] = 0xFF;
		}
		index += 2;
	}
	return little.get_string_from_utf16();
}

// ---- Encoding ----

PackedByteArray TextCodec::_encode_ansi(const String &p_text) {
	if (_is_ascii(p_text)) {
		return p_text.to_ascii_buffer();
	}
	int64_t length = p_text.length();
	const char32_t *chars = p_text.ptr();
	PackedByteArray out;
	out.resize(length);
	uint8_t *bytes = out.ptrw();
	for (int64_t index = 0; index < length; index++) {
		int byte = ansi_byte(chars[index]);
		bytes[index] = byte < 0 ? 0x3F : (uint8_t)byte;
	}
	return out;
}

PackedByteArray TextCodec::_encode_utf16(const String &p_text, bool p_big_endian) {
	PackedByteArray body = p_text.to_utf16_buffer();
	PackedByteArray out;
	if (p_big_endian) {
		int64_t size = body.size();
		out.resize(2 + size);
		uint8_t *bytes = out.ptrw();
		const uint8_t *source = body.ptr();
		bytes[0] = 0xFE;
		bytes[1] = 0xFF;
		for (int64_t index = 0; index + 1 < size; index += 2) {
			bytes[2 + index] = source[index + 1];
			bytes[3 + index] = source[index];
		}
		return out;
	}
	out.push_back(0xFF);
	out.push_back(0xFE);
	out.append_array(body);
	return out;
}

// ---- Scanning ----

// True when [p_text] has only ASCII characters, which UTF-8 writes as one byte each.
bool TextCodec::_is_ascii(const String &p_text) {
	const char32_t *chars = p_text.ptr();
	int64_t length = p_text.length();
	for (int64_t index = 0; index < length; index++) {
		if ((uint32_t)chars[index] >= 0x80) {
			return false;
		}
	}
	return true;
}

bool TextCodec::_has_high_byte(const PackedByteArray &p_bytes) {
	const uint8_t *bytes = p_bytes.ptr();
	int64_t size = p_bytes.size();
	for (int64_t index = 0; index < size; index++) {
		if (bytes[index] >= 0x80) {
			return true;
		}
	}
	return false;
}

int64_t TextCodec::_utf8_sequence_length(const PackedByteArray &p_bytes, int64_t p_index, int64_t p_size) {
	ERR_FAIL_INDEX_V(p_index, p_bytes.size(), 0);
	// GDScript failed on an index past the bytes; reading stops at their end here.
	return sequence_length(p_bytes.ptr(), p_index, MIN(p_size, p_bytes.size()));
}

// True when [p_bytes] are well formed UTF-8, as _utf8_sequence_length defines it. The
// GDScript version scanned with a regular expression because a loop there was slow; the
// pieces are kept, so the answer is the same however scan_chunk_bytes is set. The bytes are
// taken a piece at a time, each cut moved back to the start of a sequence: in well formed
// text a byte that is not a continuation byte (0x80 to 0xBF) always starts one, and no
// sequence has more than three continuation bytes. A cut that still lands on a continuation
// byte follows four of them, which is not well formed, and the next piece then starts with
// a stray continuation byte and fails, as the whole would.
bool TextCodec::_is_valid_utf8(const PackedByteArray &p_bytes) {
	const uint8_t *bytes = p_bytes.ptr();
	int64_t size = p_bytes.size();
	int64_t chunk = MAX((int64_t)4, scan_chunk_bytes.load());
	int64_t start = 0;
	while (start < size) {
		int64_t end = MIN(start + chunk, size);
		int64_t back = 0;
		while (end < size && back < 3 && (bytes[end] & 0xC0) == 0x80) {
			end -= 1;
			back += 1;
		}
		if (!walk_is_valid_utf8(bytes + start, end - start)) {
			return false;
		}
		start = end;
	}
	return true;
}

bool TextCodec::_walk_is_valid_utf8(const PackedByteArray &p_bytes) {
	return walk_is_valid_utf8(p_bytes.ptr(), p_bytes.size());
}

// [p_bytes] with each byte that is not part of a well formed sequence replaced by
// U+FFFD, so that a file read as UTF-8 by choice shows where it is not.
PackedByteArray TextCodec::_repair_utf8(const PackedByteArray &p_bytes) {
	const uint8_t *bytes = p_bytes.ptr();
	int64_t size = p_bytes.size();
	PackedByteArray out;
	int64_t run_start = 0;
	int64_t index = 0;
	while (index < size) {
		int64_t length = sequence_length(bytes, index, size);
		if (length == 0) {
			out.append_array(p_bytes.slice(run_start, index));
			out.push_back(0xEF);
			out.push_back(0xBF);
			out.push_back(0xBD);
			index += 1;
			run_start = index;
			continue;
		}
		index += length;
	}
	out.append_array(p_bytes.slice(run_start));
	return out;
}

void TextCodec::_bind_methods() {
	ClassDB::bind_static_method("TextCodec", D_METHOD("replacement"), &TextCodec::replacement);
	ClassDB::bind_static_method("TextCodec", D_METHOD("get_scan_chunk_bytes"), &TextCodec::get_scan_chunk_bytes);
	ClassDB::bind_static_method("TextCodec", D_METHOD("set_scan_chunk_bytes", "value"), &TextCodec::set_scan_chunk_bytes);
	ClassDB::bind_static_method("TextCodec", D_METHOD("read_text", "bytes", "encoding"), &TextCodec::read_text, DEFVAL((int64_t)FileEncoding::DETECT));
	ClassDB::bind_static_method("TextCodec", D_METHOD("detect_encoding", "bytes"), &TextCodec::detect_encoding);
	ClassDB::bind_static_method("TextCodec", D_METHOD("decode_text", "bytes", "encoding", "well_formed"), &TextCodec::decode_text, DEFVAL(false));
	ClassDB::bind_static_method("TextCodec", D_METHOD("can_encode_ansi", "text"), &TextCodec::can_encode_ansi);
	ClassDB::bind_static_method("TextCodec", D_METHOD("encode_text", "text", "encoding"), &TextCodec::encode_text);
	ClassDB::bind_static_method("TextCodec", D_METHOD("encode_ansi", "text"), &TextCodec::encode_ansi);
	ClassDB::bind_static_method("TextCodec", D_METHOD("_has_high_byte", "bytes"), &TextCodec::_has_high_byte);
	ClassDB::bind_static_method("TextCodec", D_METHOD("_utf8_sequence_length", "bytes", "index", "size"), &TextCodec::_utf8_sequence_length);
	ClassDB::bind_static_method("TextCodec", D_METHOD("_is_valid_utf8", "bytes"), &TextCodec::_is_valid_utf8);
	ClassDB::bind_static_method("TextCodec", D_METHOD("_walk_is_valid_utf8", "bytes"), &TextCodec::_walk_is_valid_utf8);
}

} // namespace godot
