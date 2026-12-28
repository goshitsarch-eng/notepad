//! Reads and writes the encodings Notepad knows: ANSI (Windows-1252), UTF-16 in both
//! byte orders and UTF-8, with the byte order marks and line ends XP uses.
//! Faithful port of `native/src/data/text_codec.cpp`.
//!
//! Rust `String` can hold U+0000, but XP Notepad shows a NUL as a space and saves it as
//! one; the port keeps that behaviour so files round-trip identically to the Godot build.
//! A lone UTF-16 surrogate becomes U+FFFD.

use crate::encoding::{EncodingChoice, FileEncoding};

/// A file that has been read: its text (with LF line ends) and the encoding it used.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TextFile {
    pub text: String,
    pub encoding: FileEncoding,
}

const REPLACEMENT: char = '\u{FFFD}';

/// Windows-1252 characters for bytes 0x80..=0x9F. Undefined bytes map to themselves.
const CP1252_HIGH: [u32; 32] = [
    0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039,
    0x0152, 0x8D, 0x017D, 0x8F, 0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
    0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178,
];

const UTF16_SAMPLE_BYTES: usize = 4096;

/// The Windows-1252 byte for `code`, or None when the code page lacks it.
fn ansi_byte(code: char) -> Option<u8> {
    let v = code as u32;
    if v < 0x80 || (0xA0..=0xFF).contains(&v) {
        return Some(v as u8);
    }
    CP1252_HIGH
        .iter()
        .position(|&x| x == v)
        .map(|i| 0x80 + i as u8)
}

fn is_plausible_high_byte(b: u8) -> bool {
    b <= 0x2B || (0xD8..=0xDF).contains(&b)
}
fn is_low_surrogate_high_byte(b: u8) -> bool {
    (0xDC..=0xDF).contains(&b)
}

/// Length of the well formed UTF-8 sequence starting at `index`, or 0 when there is none.
fn sequence_length(bytes: &[u8], index: usize) -> usize {
    let lead = bytes[index];
    let size = bytes.len();
    if lead < 0x80 {
        return 1;
    }
    if (0xC2..=0xDF).contains(&lead) {
        if index + 1 < size && (bytes[index + 1] & 0xC0) == 0x80 {
            return 2;
        }
        return 0;
    }
    if (0xE0..=0xEF).contains(&lead) {
        if index + 2 >= size {
            return 0;
        }
        let second = bytes[index + 1];
        if (second & 0xC0) != 0x80 || (bytes[index + 2] & 0xC0) != 0x80 {
            return 0;
        }
        if lead == 0xE0 && second < 0xA0 {
            return 0;
        }
        if lead == 0xED && second > 0x9F {
            return 0;
        }
        return 3;
    }
    if (0xF0..=0xF4).contains(&lead) {
        if index + 3 >= size {
            return 0;
        }
        let second = bytes[index + 1];
        if (second & 0xC0) != 0x80
            || (bytes[index + 2] & 0xC0) != 0x80
            || (bytes[index + 3] & 0xC0) != 0x80
        {
            return 0;
        }
        if lead == 0xF0 && second < 0x90 {
            return 0;
        }
        if lead == 0xF4 && second > 0x8F {
            return 0;
        }
        return 4;
    }
    0
}

fn is_valid_utf8(bytes: &[u8]) -> bool {
    let mut i = 0;
    while i < bytes.len() {
        let n = sequence_length(bytes, i);
        if n == 0 {
            return false;
        }
        i += n;
    }
    true
}

fn byte_order_mark(bytes: &[u8]) -> Option<FileEncoding> {
    if bytes.len() >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE {
        return Some(FileEncoding::Unicode);
    }
    if bytes.len() >= 2 && bytes[0] == 0xFE && bytes[1] == 0xFF {
        return Some(FileEncoding::UnicodeBigEndian);
    }
    if bytes.len() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF {
        return Some(FileEncoding::Utf8);
    }
    None
}

/// Recognises UTF-16 without a BOM by its zero bytes (see the C++ comment: Latin/Cyrillic
/// text has zeros at every other byte; CJK mostly does not and is left to the Open dialog).
fn guess_utf16_without_mark(bytes: &[u8]) -> Option<FileEncoding> {
    let length = bytes.len().min(UTF16_SAMPLE_BYTES) & !1;
    if length < 2 {
        return None;
    }
    let (mut lh, mut ll, mut lb) = (0usize, 0usize, 0usize);
    let (mut bh, mut bl, mut bb) = (0usize, 0usize, 0usize);
    let mut i = 0;
    while i < length {
        let (first, second) = (bytes[i], bytes[i + 1]);
        if second == 0 {
            lh += 1;
        }
        if first == 0 && !is_low_surrogate_high_byte(second) {
            ll += 1;
        }
        if !is_plausible_high_byte(second) {
            lb += 1;
        }
        if first == 0 {
            bh += 1;
        }
        if second == 0 && !is_low_surrogate_high_byte(first) {
            bl += 1;
        }
        if !is_plausible_high_byte(first) {
            bb += 1;
        }
        i += 2;
    }
    let pairs = length / 2;
    let stray = pairs / 100;
    let little = lh * 10 >= pairs && ll <= stray && lb <= stray;
    let big = bh * 10 >= pairs && bl <= stray && bb <= stray;
    if little == big {
        return None;
    }
    let cut = bytes.len() > length;
    if looks_like_utf16_text(&bytes[..length], big, cut) {
        return Some(if big {
            FileEncoding::UnicodeBigEndian
        } else {
            FileEncoding::Unicode
        });
    }
    None
}

fn unit_at(bytes: &[u8], pos: usize, big_endian: bool) -> u16 {
    if big_endian {
        ((bytes[pos] as u16) << 8) | bytes[pos + 1] as u16
    } else {
        bytes[pos] as u16 | ((bytes[pos + 1] as u16) << 8)
    }
}

fn looks_like_utf16_text(bytes: &[u8], big_endian: bool, cut: bool) -> bool {
    let units = bytes.len() / 2;
    let mut index = 0;
    while index < units {
        let unit = unit_at(bytes, index * 2, big_endian);
        if (0xD800..=0xDBFF).contains(&unit) {
            if index + 1 == units {
                if cut {
                    index += 1;
                    continue;
                }
                return false;
            }
            let next = unit_at(bytes, (index + 1) * 2, big_endian);
            if !(0xDC00..=0xDFFF).contains(&next) {
                return false;
            }
            index += 1;
        } else if (0xDC00..=0xDFFF).contains(&unit)
            || (unit < 0x20 && unit != 0x09 && unit != 0x0A && unit != 0x0C && unit != 0x0D)
        {
            return false;
        }
        index += 1;
    }
    true
}

pub fn detect_encoding(bytes: &[u8]) -> FileEncoding {
    if let Some(m) = byte_order_mark(bytes) {
        return m;
    }
    if let Some(u) = guess_utf16_without_mark(bytes) {
        return u;
    }
    if bytes.iter().any(|&b| b >= 0x80) && is_valid_utf8(bytes) {
        return FileEncoding::Utf8;
    }
    FileEncoding::Ansi
}

/// Reads `bytes`. With `Detect` the encoding is detected the way Notepad does; a BOM
/// always wins, as in XP.
pub fn read_text(bytes: &[u8], encoding: EncodingChoice) -> TextFile {
    let used = match byte_order_mark(bytes) {
        Some(m) => m,
        None => match encoding {
            EncodingChoice::Fixed(e) => e,
            EncodingChoice::Detect => detect_encoding(bytes),
        },
    };
    TextFile {
        text: decode_text(bytes, used),
        encoding: used,
    }
}

fn without_nul_char(c: char) -> char {
    if c == '\0' {
        ' '
    } else {
        c
    }
}

fn decode_ansi(bytes: &[u8]) -> String {
    bytes
        .iter()
        .map(|&b| {
            let c = if (0x80..=0x9F).contains(&b) {
                char::from_u32(CP1252_HIGH[(b - 0x80) as usize]).unwrap_or(REPLACEMENT)
            } else {
                b as char
            };
            without_nul_char(c)
        })
        .collect()
}

fn repair_utf8(bytes: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(bytes.len());
    let mut run_start = 0usize;
    let mut index = 0usize;
    while index < bytes.len() {
        let n = sequence_length(bytes, index);
        if n == 0 {
            out.extend_from_slice(&bytes[run_start..index]);
            out.extend_from_slice(&[0xEF, 0xBF, 0xBD]);
            index += 1;
            run_start = index;
        } else {
            index += n;
        }
    }
    out.extend_from_slice(&bytes[run_start..]);
    out
}

fn decode_utf8(bytes: &[u8]) -> String {
    let body: &[u8] =
        if bytes.len() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF {
            &bytes[3..]
        } else {
            bytes
        };
    let text: String = if is_valid_utf8(body) {
        String::from_utf8(body.to_vec()).unwrap_or_default()
    } else {
        String::from_utf8(repair_utf8(body)).unwrap_or_default()
    };
    text.chars().map(without_nul_char).collect()
}

fn decode_utf16(bytes: &[u8], big_endian: bool) -> String {
    let has_mark = bytes.len() >= 2
        && if big_endian {
            bytes[0] == 0xFE && bytes[1] == 0xFF
        } else {
            bytes[0] == 0xFF && bytes[1] == 0xFE
        };
    let start = if has_mark { 2 } else { 0 };
    let body = &bytes[start..];
    let count = body.len() / 2;
    let odd = body.len() % 2 == 1;
    let mut units: Vec<u16> = (0..count)
        .map(|i| unit_at(body, i * 2, big_endian))
        .collect();
    // NUL -> space; unpaired surrogate -> U+FFFD.
    let mut i = 0;
    while i < units.len() {
        let u = units[i];
        if u == 0 {
            units[i] = 0x20;
        } else if (0xD800..=0xDBFF).contains(&u) {
            if i + 1 < units.len() && (0xDC00..=0xDFFF).contains(&units[i + 1]) {
                i += 2;
                continue;
            }
            units[i] = 0xFFFD;
        } else if (0xDC00..=0xDFFF).contains(&u) {
            units[i] = 0xFFFD;
        }
        i += 1;
    }
    let mut text = String::from_utf16_lossy(&units);
    if odd {
        text.push(REPLACEMENT);
    }
    text
}

pub fn decode_text(bytes: &[u8], encoding: FileEncoding) -> String {
    let text = match encoding {
        FileEncoding::Ansi => decode_ansi(bytes),
        FileEncoding::Unicode => decode_utf16(bytes, false),
        FileEncoding::UnicodeBigEndian => decode_utf16(bytes, true),
        FileEncoding::Utf8 => decode_utf8(bytes),
    };
    text.replace("\r\n", "\n")
}

pub fn can_encode_ansi(text: &str) -> bool {
    text.chars().all(|c| ansi_byte(c).is_some())
}

fn encode_ansi(text: &str) -> Vec<u8> {
    text.chars().map(|c| ansi_byte(c).unwrap_or(0x3F)).collect()
}

fn encode_utf16(text: &str, big_endian: bool) -> Vec<u8> {
    let mut out = if big_endian {
        vec![0xFE, 0xFF]
    } else {
        vec![0xFF, 0xFE]
    };
    for u in text.encode_utf16() {
        if big_endian {
            out.extend_from_slice(&u.to_be_bytes());
        } else {
            out.extend_from_slice(&u.to_le_bytes());
        }
    }
    out
}

/// Encodes with CRLF line ends and the BOM XP writes (UTF-16 and UTF-8; ANSI has none).
pub fn encode_text(text: &str, encoding: FileEncoding) -> Vec<u8> {
    let crlf = text.replace("\r\n", "\n").replace('\n', "\r\n");
    match encoding {
        FileEncoding::Ansi => encode_ansi(&crlf),
        FileEncoding::Unicode => encode_utf16(&crlf, false),
        FileEncoding::UnicodeBigEndian => encode_utf16(&crlf, true),
        FileEncoding::Utf8 => {
            let mut out = vec![0xEF, 0xBB, 0xBF];
            out.extend_from_slice(crlf.as_bytes());
            out
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn detects_boms_and_plain_kinds() {
        assert_eq!(
            detect_encoding(&[0xFF, 0xFE, b'a', 0]),
            FileEncoding::Unicode
        );
        assert_eq!(
            detect_encoding(&[0xFE, 0xFF, 0, b'a']),
            FileEncoding::UnicodeBigEndian
        );
        assert_eq!(
            detect_encoding(&[0xEF, 0xBB, 0xBF, b'a']),
            FileEncoding::Utf8
        );
        assert_eq!(detect_encoding(b"plain ascii"), FileEncoding::Ansi);
        assert_eq!(detect_encoding("café".as_bytes()), FileEncoding::Utf8);
        assert_eq!(
            detect_encoding(&[b'c', b'a', b'f', 0xE9]),
            FileEncoding::Ansi
        );
    }

    #[test]
    fn round_trips_all_encodings() {
        let sample = "Héllo — wörld\nsecond € line";
        for enc in FileEncoding::all() {
            let bytes = encode_text(sample, enc);
            let back = read_text(&bytes, EncodingChoice::Detect);
            assert_eq!(back.encoding, enc, "{enc:?}");
            assert_eq!(back.text.replace("\r\n", "\n"), sample, "{enc:?}");
            assert!(std::str::from_utf8(&bytes).is_err() || enc == FileEncoding::Utf8);
        }
        // CRLF on disk.
        assert!(encode_text("a\nb", FileEncoding::Ansi)
            .windows(2)
            .any(|w| w == b"\r\n"));
    }

    #[test]
    fn ansi_question_marks_and_nul_spaces() {
        assert!(!can_encode_ansi("snowman ☃"));
        assert_eq!(encode_text("☃", FileEncoding::Ansi), vec![b'?']);
        assert_eq!(
            read_text(&[b'a', 0, b'b'], EncodingChoice::Fixed(FileEncoding::Ansi)).text,
            "a b"
        );
    }

    #[test]
    fn utf16_without_bom_is_guessed() {
        let mut bytes = Vec::new();
        for u in "Hello world, this is a longer line of text.\n".encode_utf16() {
            bytes.extend_from_slice(&u.to_le_bytes());
        }
        assert_eq!(detect_encoding(&bytes), FileEncoding::Unicode);
        assert_eq!(
            read_text(&bytes, EncodingChoice::Detect).text,
            "Hello world, this is a longer line of text.\n"
        );
    }

    #[test]
    fn odd_utf16_byte_and_lone_surrogate_become_replacement() {
        let t = decode_text(&[0xFF, 0xFE, b'a', 0, b'x'], FileEncoding::Unicode);
        assert_eq!(t, "a\u{FFFD}");
        // Lone high surrogate D800 then 'a'.
        let t = decode_text(&[0xFF, 0xFE, 0x00, 0xD8, b'a', 0], FileEncoding::Unicode);
        assert_eq!(t, "\u{FFFD}a");
    }

    #[test]
    fn invalid_utf8_edges_fall_back_without_panicking() {
        // Empty input and a lone non-ASCII byte detect as ANSI.
        assert_eq!(read_text(&[], EncodingChoice::Detect).text, "");
        assert_eq!(
            read_text(&[], EncodingChoice::Detect).encoding,
            FileEncoding::Ansi
        );
        assert_eq!(detect_encoding(&[0xFF]), FileEncoding::Ansi);
        // Overlong, surrogate and out-of-range sequences are not UTF-8.
        assert_eq!(detect_encoding(&[0xC0, 0x80]), FileEncoding::Ansi);
        assert_eq!(detect_encoding(&[0xED, 0xA0, 0x80]), FileEncoding::Ansi);
        assert_eq!(
            detect_encoding(&[0xF4, 0x90, 0x80, 0x80]),
            FileEncoding::Ansi
        );
        // Read as UTF-8 anyway, each bad byte becomes one U+FFFD.
        assert_eq!(
            decode_text(&[0xC0, 0x80], FileEncoding::Utf8),
            "\u{FFFD}\u{FFFD}"
        );
        assert_eq!(
            decode_text(&[0xED, 0xA0, 0x80], FileEncoding::Utf8),
            "\u{FFFD}\u{FFFD}\u{FFFD}"
        );
        assert_eq!(decode_text(&[0xC3], FileEncoding::Utf8), "\u{FFFD}");
        // The boundary values just inside UTF-8 are accepted as UTF-8.
        for sample in ["\u{0800}", "\u{10FFFF}", "\u{FFFF}"] {
            let bytes = sample.as_bytes();
            assert_eq!(detect_encoding(bytes), FileEncoding::Utf8, "{sample:?}");
            assert_eq!(read_text(bytes, EncodingChoice::Detect).text, sample);
        }
        // Only CRLF folds to LF; a lone CR survives both ways, and writing
        // CRLF text never doubles the CR.
        assert_eq!(decode_text(b"a\rb", FileEncoding::Ansi), "a\rb");
        assert_eq!(encode_text("a\rb", FileEncoding::Ansi), b"a\rb".to_vec());
        assert_eq!(
            encode_text("a\r\nb", FileEncoding::Ansi),
            b"a\r\nb".to_vec()
        );
        // A bare BOM is an empty document in that encoding.
        assert_eq!(encode_text("", FileEncoding::Utf8), vec![0xEF, 0xBB, 0xBF]);
        let back = read_text(&[0xEF, 0xBB, 0xBF], EncodingChoice::Detect);
        assert_eq!(
            (back.text.as_str(), back.encoding),
            ("", FileEncoding::Utf8)
        );
    }

    #[test]
    fn every_ansi_byte_round_trips() {
        // Windows-1252 is a bijection here except for NUL (shown as a space)
        // and the line ends (written as CRLF).
        for byte in 0u8..=255 {
            if matches!(byte, 0x00 | 0x0A | 0x0D) {
                continue;
            }
            let text = decode_text(&[byte], FileEncoding::Ansi);
            assert!(can_encode_ansi(&text), "byte {byte:#04X} -> {text:?}");
            assert_eq!(
                encode_text(&text, FileEncoding::Ansi),
                vec![byte],
                "byte {byte:#04X}"
            );
        }
        assert_eq!(decode_text(&[0x00], FileEncoding::Ansi), " ");
        assert_eq!(encode_text("\n", FileEncoding::Ansi), b"\r\n".to_vec());
    }
}
