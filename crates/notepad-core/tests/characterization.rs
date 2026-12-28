//! Characterization tests ported from the GDScript suite (`test/domain/`,
//! `test/data/test_text_codec*.gd`). Expectations are the original's exact values.

use notepad_core::codec::{can_encode_ansi, decode_text, detect_encoding, encode_text, read_text};
use notepad_core::{
    caret_at, expand_header_footer, expand_tabs, find, format_time_date, line_start, replace_all,
    DateTimeParts, EditorFont, EncodingChoice, FileEncoding, MatchRange, NotepadSettings,
    PageSetup, SearchOptions,
};

fn span(m: Option<MatchRange>) -> Option<(usize, usize)> {
    m.map(|r| (r.start, r.end))
}

#[test]
fn forward_search_starts_at_the_given_offset() {
    let o = SearchOptions::new("bc", false, false, true);
    assert_eq!(span(find("abcabc", &o, 0)), Some((1, 3)));
    assert_eq!(span(find("abcabc", &o, 2)), Some((4, 6)));
    assert_eq!(find("abcabc", &o, 5), None);
}

#[test]
fn match_case_controls_case_folding() {
    assert_eq!(
        span(find(
            "Hello hello",
            &SearchOptions::new("HELLO", false, false, true),
            0
        )),
        Some((0, 5))
    );
    assert_eq!(
        find(
            "Hello hello",
            &SearchOptions::new("HELLO", true, false, true),
            0
        ),
        None
    );
    assert_eq!(
        find(
            "Hello hello",
            &SearchOptions::new("hello", true, false, true),
            0
        )
        .map(|r| r.start),
        Some(6)
    );
}

#[test]
fn whole_word_skips_matches_inside_longer_words() {
    let o = SearchOptions::new("cat", false, true, true);
    assert_eq!(span(find("cat catalog cat", &o, 1)), Some((12, 15)));
}

#[test]
fn backward_search_finds_the_previous_match() {
    let o = SearchOptions::new("bc", false, false, false);
    assert_eq!(span(find("abcabc", &o, 6)), Some((4, 6)));
    assert_eq!(span(find("abcabc", &o, 4)), Some((1, 3)));
    assert_eq!(find("abcabc", &o, 2), None);
}

#[test]
fn literal_query_and_empty_and_clamping() {
    assert_eq!(
        span(find(
            "x (a) y",
            &SearchOptions::new("(a)", false, false, true),
            0
        )),
        Some((2, 5))
    );
    assert_eq!(find("text", &SearchOptions::default(), 0), None);
    assert_eq!(
        find("abc", &SearchOptions::new("a", false, false, true), 99),
        None
    );
}

#[test]
fn replace_all_counts() {
    let r = replace_all("a-a-a", &SearchOptions::new("a", false, false, true), "b");
    assert_eq!((r.text.as_str(), r.count), ("b-b-b", 3));
    let r = replace_all(
        "in inside in",
        &SearchOptions::new("in", false, true, true),
        "out",
    );
    assert_eq!((r.text.as_str(), r.count), ("out inside out", 2));
    let r = replace_all("abc", &SearchOptions::new("z", false, false, true), "y");
    assert_eq!((r.text.as_str(), r.count), ("abc", 0));
}

#[test]
fn codec_boms_crlf_and_ansi_details() {
    // UTF-8 is saved with a BOM and CRLF; ANSI without a BOM.
    let utf8 = encode_text("a\nb", FileEncoding::Utf8);
    assert_eq!(&utf8[..3], &[0xEF, 0xBB, 0xBF]);
    assert!(utf8.windows(2).any(|w| w == b"\r\n"));
    let ansi = encode_text("a\nb", FileEncoding::Ansi);
    assert_eq!(ansi, b"a\r\nb".to_vec());
    // UTF-16 LE/BE BOMs.
    assert_eq!(&encode_text("a", FileEncoding::Unicode)[..2], &[0xFF, 0xFE]);
    assert_eq!(
        &encode_text("a", FileEncoding::UnicodeBigEndian)[..2],
        &[0xFE, 0xFF]
    );
    // CRLF and lone CR handling on read: CRLF becomes LF.
    assert_eq!(decode_text(b"a\r\nb", FileEncoding::Ansi), "a\nb");
    // Windows-1252 high characters (€ is 0x80) and the ANSI '?' fallback.
    assert_eq!(decode_text(&[0x80], FileEncoding::Ansi), "€");
    assert!(can_encode_ansi("€ — “quotes”"));
    assert!(!can_encode_ansi("中文"));
    assert_eq!(encode_text("中", FileEncoding::Ansi), vec![b'?']);
    // A chosen encoding still loses to a BOM, as in XP.
    let bom_utf8 = encode_text("héllo", FileEncoding::Utf8);
    let read = read_text(&bom_utf8, EncodingChoice::Fixed(FileEncoding::Ansi));
    assert_eq!(read.encoding, FileEncoding::Utf8);
    assert_eq!(read.text, "héllo");
    // Pure ASCII without marks is ANSI; damaged UTF-8 read as UTF-8 shows U+FFFD.
    assert_eq!(detect_encoding(b"hello"), FileEncoding::Ansi);
    assert_eq!(
        decode_text(&[b'a', 0xFF, b'b'], FileEncoding::Utf8),
        "a\u{FFFD}b"
    );
}

#[test]
fn settings_defaults_and_clamping() {
    let s = NotepadSettings::from_json(&serde_json::json!({}));
    assert!(s.word_wrap && s.status_bar_visible && !s.dark_mode);
    assert_eq!((s.window_width, s.window_height), (600.0, 404.0));
    assert_eq!(s.font, EditorFont::default());
    let s = NotepadSettings::from_json(
        &serde_json::json!({"windowWidth": 99999.0, "windowHeight": 1.0}),
    );
    assert_eq!(s.window_width, 8192.0);
    assert_eq!(s.window_height, NotepadSettings::MINIMUM_WINDOW_HEIGHT);
    // PageSetup with impossible margins falls back to defaults but keeps header/footer.
    let p = PageSetup::from_json(&serde_json::json!({"header": "H", "left": 8.0, "right": 2.0}));
    assert_eq!(p.header, "H");
    assert_eq!(p.left_inches, 0.75);
    assert_eq!(PageSetup::default().margin_problem(), "");
    assert!(!PageSetup {
        left_inches: 7.0,
        ..PageSetup::default()
    }
    .margin_problem()
    .is_empty());
}

#[test]
fn print_codes_and_tabs_and_metrics() {
    let now = DateTimeParts::new(2026, 10, 7, 15, 31, 0);
    assert_eq!(format_time_date(&now), "3:31 PM 10/7/2026");
    assert_eq!(
        expand_header_footer("&d &t", "x", 1, &now).center,
        "10/7/2026 3:31 PM"
    );
    assert_eq!(expand_tabs("ab\tc", 8), "ab      c");
    assert_eq!(caret_at("one\ntwo", 5), (2, 2));
    assert_eq!(line_start("one\ntwo\nthree", 3), 8);
}
