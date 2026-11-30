#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

#include "data/text_file.h"
#include "domain/file_encoding.h"

namespace godot {

// Reads and writes the encodings Notepad knows: ANSI (Windows-1252), UTF-16 in both byte
// orders and UTF-8, with the byte order marks and line ends XP uses.
//
// Godot's own decoders stop at a NUL, and a Godot string can hold neither a NUL nor a lone
// surrogate, both of which a file may contain. Each NUL is therefore read as a space, as
// Windows Notepad reads it, and a lone surrogate as U+FFFD.
class TextCodec : public RefCounted {
	GDCLASS(TextCodec, RefCounted)

public:
	// Was the REPLACEMENT constant: U+FFFD.
	static String replacement();

	// How many bytes are scanned at a time when checking UTF-8. Tests make it small to cut
	// sequences in every place; below 4 it is taken as 4, so a cut moved back over three
	// continuation bytes still leaves something to scan. GDScript: TextCodec.get_scan_chunk_bytes()
	// and TextCodec.set_scan_chunk_bytes(n) (was the scan_chunk_bytes static var).
	static int64_t get_scan_chunk_bytes();
	static void set_scan_chunk_bytes(int64_t p_value);

	// Reads [p_bytes]. With no [p_encoding] it is detected the way Notepad does: byte
	// order marks first, then UTF-16 with no mark, then valid UTF-8 that has non-ASCII bytes,
	// and ANSI (Windows-1252) otherwise. With an [p_encoding], which is what the Open
	// dialog's Encoding list gives, the file is read as that, unless it has a byte order mark:
	// as in XP, the mark says what the file is.
	static Ref<TextFile> read_text(const PackedByteArray &p_bytes, int64_t p_encoding = FileEncoding::DETECT);
	static int64_t detect_encoding(const PackedByteArray &p_bytes);
	// Decodes [p_bytes] as [p_encoding], skipping a matching byte order mark, and
	// converts CRLF line ends to LF for the editor. [p_well_formed] says the bytes are
	// already known to be well formed UTF-8.
	static String decode_text(const PackedByteArray &p_bytes, int64_t p_encoding, bool p_well_formed = false);
	// True when every character of [p_text] exists in Windows-1252, so ANSI can hold it
	// unchanged.
	static bool can_encode_ansi(const String &p_text);
	// Encodes [p_text] for [p_encoding] with a byte order mark where XP writes one,
	// and CRLF line ends. Characters ANSI cannot hold are written as '?', as Notepad does.
	static PackedByteArray encode_text(const String &p_text, int64_t p_encoding);
	// [p_text] as Windows-1252 bytes, with '?' for a character the code page lacks.
	static PackedByteArray encode_ansi(const String &p_text) { return _encode_ansi(p_text); }

	// Scanning helpers, bound under their GDScript names for the tests.
	static bool _has_high_byte(const PackedByteArray &p_bytes);
	static int64_t _utf8_sequence_length(const PackedByteArray &p_bytes, int64_t p_index, int64_t p_size);
	static bool _is_valid_utf8(const PackedByteArray &p_bytes);
	static bool _walk_is_valid_utf8(const PackedByteArray &p_bytes);

protected:
	static void _bind_methods();

private:
	static int64_t _byte_order_mark(const PackedByteArray &p_bytes);
	static int64_t _guess_utf16_without_mark(const PackedByteArray &p_bytes);
	static bool _looks_like_utf16_text(const PackedByteArray &p_bytes, int64_t p_length, bool p_big_endian, bool p_cut);
	static String _decode_ansi(const PackedByteArray &p_bytes);
	static String _decode_utf8(const PackedByteArray &p_bytes, bool p_well_formed);
	static PackedByteArray _without_nul(const PackedByteArray &p_bytes);
	static String _decode_utf16(const PackedByteArray &p_bytes, bool p_big_endian);
	static String _decode_utf16_units(const PackedByteArray &p_units, bool p_big_endian);
	static PackedByteArray _encode_ansi(const String &p_text);
	static PackedByteArray _encode_utf16(const String &p_text, bool p_big_endian);
	static bool _is_ascii(const String &p_text);
	static PackedByteArray _repair_utf8(const PackedByteArray &p_bytes);
};

} // namespace godot
