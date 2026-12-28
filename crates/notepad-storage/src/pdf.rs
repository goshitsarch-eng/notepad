//! Lays the text out as a PDF on letter paper. Faithful port of `PdfBuilder`:
//! Courier (built into every PDF viewer), WinAnsi encoding, same layout maths.

use notepad_core::codec::encode_text;
use notepad_core::{expand_header_footer, expand_tabs, DateTimeParts, FileEncoding, PageSetup};

pub const PAGE_WIDTH: f64 = 612.0;
pub const PAGE_HEIGHT: f64 = 792.0;
pub const POINTS_PER_INCH: f64 = 72.0;
pub const BODY_SIZE: f64 = 10.0;
pub const NOTE_SIZE: f64 = 9.0;
const COURIER_ADVANCE: f64 = 0.6;
const LEADING: f64 = 1.15;
const ASCENT: f64 = 0.8;

fn number(v: f64) -> String {
    let s = format!("{v:.2}");
    s.trim_end_matches('0').trim_end_matches('.').to_string()
}

fn text_at(x: f64, y: f64, text: &str, size: f64) -> String {
    if text.is_empty() {
        return String::new();
    }
    // ANSI bytes as hex, exactly as the Godot build emits them.
    let bytes = encode_text(&text.replace('\n', " "), FileEncoding::Ansi);
    let hex: String = bytes.iter().map(|b| format!("{b:02X}")).collect();
    format!(
        "BT /F1 {} Tf {} {} Td <{hex}> Tj ET\n",
        number(size),
        number(x),
        number(y)
    )
}

fn note(
    template: &str,
    doc: &str,
    page: i64,
    now: &DateTimeParts,
    left: f64,
    width: f64,
    baseline: f64,
) -> String {
    let line = expand_header_footer(template, doc, page, now);
    let advance = NOTE_SIZE * COURIER_ADVANCE;
    let chars = |s: &str| s.chars().count() as f64;
    if line.left.is_empty() && line.right.is_empty() {
        let x = left + (width - chars(&line.center) * advance) / 2.0;
        return text_at(x, baseline, &line.center, NOTE_SIZE);
    }
    let third = width / 3.0;
    let mut out = text_at(left, baseline, &line.left, NOTE_SIZE);
    out.push_str(&text_at(
        left + third + (third - chars(&line.center) * advance) / 2.0,
        baseline,
        &line.center,
        NOTE_SIZE,
    ));
    out.push_str(&text_at(
        left + width - chars(&line.right) * advance,
        baseline,
        &line.right,
        NOTE_SIZE,
    ));
    out
}

/// The lines of `text`, each at most `columns` characters, tabs expanded.
fn wrap_lines(text: &str, columns: usize) -> Vec<String> {
    let columns = columns.max(1);
    let mut out = Vec::new();
    for raw in text.split('\n') {
        let mut line = expand_tabs(raw, 8);
        loop {
            let chars: Vec<char> = line.chars().collect();
            if chars.len() <= columns {
                break;
            }
            let upto = (columns + 1).min(chars.len());
            let window: String = chars[..upto].iter().collect();
            match window.rfind(' ') {
                Some(byte_cut) if byte_cut > 0 => {
                    let char_cut = window[..byte_cut].chars().count();
                    out.push(chars[..char_cut].iter().collect());
                    line = chars[char_cut + 1..].iter().collect();
                }
                _ => {
                    // Hard break: emit exactly `columns` chars. The window
                    // holds one lookahead char (so a space just past the
                    // width still breaks at the space above); pushing the
                    // whole window would print that char twice.
                    out.push(chars[..columns].iter().collect());
                    line = chars[columns..].iter().collect();
                }
            }
        }
        out.push(line);
    }
    out
}

fn utf16_hex(text: &str) -> String {
    let mut bytes = vec![0xFEu8, 0xFF];
    for u in text.encode_utf16() {
        bytes.extend_from_slice(&u.to_be_bytes());
    }
    bytes.iter().map(|b| format!("{b:02X}")).collect()
}

fn assemble(contents: &[String], document_name: &str) -> Vec<u8> {
    let count = contents.len();
    let page_refs: Vec<String> = (0..count).map(|i| format!("{} 0 R", 5 + i * 2)).collect();
    let mut objects: Vec<String> = vec![
        "<< /Type /Catalog /Pages 2 0 R >>".to_string(),
        format!(
            "<< /Type /Pages /Kids [{}] /Count {} >>",
            page_refs.join(" "),
            count
        ),
        "<< /Type /Font /Subtype /Type1 /BaseFont /Courier /Encoding /WinAnsiEncoding >>"
            .to_string(),
        format!(
            "<< /Title <{}> /Producer (XP Notepad) >>",
            utf16_hex(document_name)
        ),
    ];
    for (i, content) in contents.iter().enumerate() {
        objects.push(format!(
            "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Resources << /Font << /F1 3 0 R >> >> /Contents {} 0 R >>",
            6 + i * 2
        ));
        objects.push(format!(
            "<< /Length {} >>\nstream\n{content}endstream",
            content.len()
        ));
    }
    let mut out = String::from("%PDF-1.4\n");
    let mut offsets = Vec::new();
    for (i, obj) in objects.iter().enumerate() {
        offsets.push(out.len());
        out.push_str(&format!("{} 0 obj\n{obj}\nendobj\n", i + 1));
    }
    let xref_at = out.len();
    out.push_str(&format!(
        "xref\n0 {}\n0000000000 65535 f \n",
        objects.len() + 1
    ));
    for off in &offsets {
        out.push_str(&format!("{off:010} 00000 n \n"));
    }
    out.push_str(&format!(
        "trailer\n<< /Size {} /Root 1 0 R /Info 4 0 R >>\nstartxref\n{xref_at}\n%%EOF\n",
        objects.len() + 1
    ));
    out.into_bytes()
}

/// Builds the PDF bytes for `text` with the Page Setup margins, header and footer.
pub fn build_pdf(
    text: &str,
    document_name: &str,
    setup: &PageSetup,
    now: &DateTimeParts,
) -> Vec<u8> {
    let left = setup.left_inches * POINTS_PER_INCH;
    let right = setup.right_inches * POINTS_PER_INCH;
    let top = setup.top_inches * POINTS_PER_INCH;
    let bottom = setup.bottom_inches * POINTS_PER_INCH;
    let width = PAGE_WIDTH - left - right;
    let note_height = NOTE_SIZE * LEADING;
    let body_leading = BODY_SIZE * LEADING;
    let body_height = PAGE_HEIGHT - top - bottom - 2.0 * note_height;
    let lines_per_page = ((body_height / body_leading).floor() as usize).max(1);
    let columns = ((width / (BODY_SIZE * COURIER_ADVANCE)).floor() as usize).max(1);

    let lines = wrap_lines(text, columns);
    let mut pages: Vec<&[String]> = Vec::new();
    let mut index = 0;
    while index < lines.len() || pages.is_empty() {
        let end = (index + lines_per_page).min(lines.len());
        pages.push(&lines[index..end]);
        index += lines_per_page;
    }
    let contents: Vec<String> = pages
        .iter()
        .enumerate()
        .map(|(page_index, page_lines)| {
            let page_number = page_index as i64 + 1;
            let mut stream = note(
                &setup.header,
                document_name,
                page_number,
                now,
                left,
                width,
                PAGE_HEIGHT - top - NOTE_SIZE * ASCENT,
            );
            let mut y = PAGE_HEIGHT - top - note_height - BODY_SIZE * ASCENT;
            for line in *page_lines {
                if !line.is_empty() {
                    stream.push_str(&text_at(left, y, line, BODY_SIZE));
                }
                y -= body_leading;
            }
            stream.push_str(&note(
                &setup.footer,
                document_name,
                page_number,
                now,
                left,
                width,
                bottom + note_height - NOTE_SIZE * ASCENT,
            ));
            stream
        })
        .collect();
    assemble(&contents, document_name)
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn makes_a_pdf() {
        let now = DateTimeParts::new(2026, 10, 7, 15, 45, 0);
        let pdf = build_pdf("hello\nworld", "notes.txt", &PageSetup::default(), &now);
        assert!(pdf.starts_with(b"%PDF-1.4"));
        let s = String::from_utf8_lossy(&pdf);
        assert!(s.contains("startxref"));
        assert!(s.contains("/Producer (XP Notepad)"));
        assert!(s.contains("/Count 1"));
        assert_eq!(s.matches("/Type /Page ").count(), 1);
    }
    #[test]
    fn empty_text_and_wrap_edges() {
        let now = DateTimeParts::new(2026, 10, 7, 15, 45, 0);
        // An empty document still prints as one (blank) page.
        let pdf = build_pdf("", "x.txt", &PageSetup::default(), &now);
        let s = String::from_utf8_lossy(&pdf);
        assert!(s.contains("/Count 1"));
        assert_eq!(s.matches("/Type /Page ").count(), 1);
        // Zero columns clamps to one character per line; a trailing line
        // break keeps its empty last line; tabs expand before wrapping.
        assert_eq!(wrap_lines("ab", 0), vec!["a", "b"]);
        assert_eq!(wrap_lines("a\n", 10), vec!["a", ""]);
        assert_eq!(wrap_lines("a\tb", 20), vec!["a       b"]);
        assert_eq!(wrap_lines("", 5), vec![""]);
    }
    #[test]
    fn hard_wrap_neither_duplicates_nor_overflows() {
        // FIND-013: a spaceless token used to print its (columns+1)-th
        // character twice and overflow the column width.
        assert_eq!(wrap_lines("abcdef", 3), vec!["abc", "def"]);
        assert_eq!(wrap_lines(" abcdef", 3), vec![" ab", "cde", "f"]);
        for line in wrap_lines(" abcdef", 3) {
            assert!(line.chars().count() <= 3, "{line:?}");
        }
        // Breaking at spaces is unchanged and drops the breaking space.
        assert_eq!(wrap_lines("ab cd ef", 3), vec!["ab", "cd", "ef"]);
        // Multibyte characters wrap by character, not by byte.
        assert_eq!(wrap_lines("éééé", 3), vec!["ééé", "é"]);
    }
}
