//! Domain logic for XP Notepad. No UI-framework dependency: everything here is
//! testable headlessly. Ported from `native/src/domain/` and `native/src/data/text_codec.*`.

pub mod codec;
pub mod encoding;
pub mod error;
pub mod history;
pub mod metrics;
pub mod print_text;
pub mod search;
pub mod settings;
pub mod time_date;

pub use codec::{can_encode_ansi, decode_text, detect_encoding, encode_text, read_text, TextFile};
pub use encoding::{EncodingChoice, FileEncoding, FileTypeFilter};
pub use error::{FileError, FileErrorKind};
pub use history::{EditHistory, EditHistoryEntry};
pub use metrics::{caret_at, line_count, line_start, utf16_length};
pub use print_text::{expand_header_footer, expand_tabs, HeaderFooterLine};
pub use search::{find, replace_all, MatchRange, ReplaceAllResult, SearchOptions};
pub use settings::{EditorFont, FontFaceStyle, NotepadSettings, PageSetup};
pub use time_date::{
    format_modified, format_short_date, format_short_time, format_time_date, DateTimeParts,
};

/// Application version, matching `project.godot` `config/version`.
pub const APP_VERSION: &str = "0.2.0";
/// Application display name.
pub const APP_NAME: &str = "Notepad";
