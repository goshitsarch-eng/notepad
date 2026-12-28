//! Encodings Notepad can save, in Save As list order. Port of `FileEncoding` + `FileTypeFilter`.

use serde::{Deserialize, Serialize};

/// Encodings Notepad can save, in the order the Save As "Encoding" list shows them.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[repr(i32)]
pub enum FileEncoding {
    Ansi = 0,
    Unicode = 1,
    UnicodeBigEndian = 2,
    Utf8 = 3,
}

impl FileEncoding {
    pub fn all() -> [FileEncoding; 4] {
        [
            Self::Ansi,
            Self::Unicode,
            Self::UnicodeBigEndian,
            Self::Utf8,
        ]
    }
    pub fn label(self) -> &'static str {
        match self {
            Self::Ansi => "ANSI",
            Self::Unicode => "Unicode",
            Self::UnicodeBigEndian => "Unicode big endian",
            Self::Utf8 => "UTF-8",
        }
    }
    pub fn from_i32(v: i32) -> Option<Self> {
        match v {
            0 => Some(Self::Ansi),
            1 => Some(Self::Unicode),
            2 => Some(Self::UnicodeBigEndian),
            3 => Some(Self::Utf8),
            _ => None,
        }
    }
}

/// "No encoding chosen": the Open dialog detects it from the file.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncodingChoice {
    Detect,
    Fixed(FileEncoding),
}

impl EncodingChoice {
    pub const DETECT: i32 = -1;
    pub fn from_i32(v: i32) -> Self {
        match FileEncoding::from_i32(v) {
            Some(e) => Self::Fixed(e),
            None => Self::Detect,
        }
    }
}

/// One entry in the "Files of type" list of the Open and Save As dialogs.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct FileTypeFilter {
    pub label: String,
    /// Lower-case extensions including the dot. Empty matches every file.
    pub extensions: Vec<String>,
}

impl FileTypeFilter {
    pub fn new(label: &str, extensions: Vec<String>) -> Self {
        Self {
            label: label.to_string(),
            extensions,
        }
    }
    pub fn text_documents() -> Self {
        Self::new("Text Documents (*.txt)", vec![".txt".to_string()])
    }
    pub fn all_files() -> Self {
        Self::new("All Files (*.*)", vec![])
    }
    pub fn matches(&self, file_name: &str) -> bool {
        if self.extensions.is_empty() {
            return true;
        }
        let lower = file_name.to_lowercase();
        self.extensions.iter().any(|e| lower.ends_with(e.as_str()))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn filter_matching_is_case_insensitive_and_needs_the_dot() {
        let text = FileTypeFilter::text_documents();
        assert!(text.matches("notes.txt"));
        assert!(text.matches("NOTES.TXT"));
        assert!(!text.matches("notes.txt.bak"));
        assert!(!text.matches("txt"));
        let all = FileTypeFilter::all_files();
        assert!(all.matches("anything.bin"));
        assert!(all.matches(""));
    }
    #[test]
    fn integer_codes_map_as_saved() {
        assert_eq!(FileEncoding::all().len(), 4);
        assert_eq!(FileEncoding::from_i32(0), Some(FileEncoding::Ansi));
        assert_eq!(FileEncoding::from_i32(3), Some(FileEncoding::Utf8));
        assert_eq!(FileEncoding::from_i32(4), None);
        assert_eq!(FileEncoding::from_i32(-1), None);
        assert_eq!(EncodingChoice::from_i32(-1), EncodingChoice::Detect);
        assert_eq!(
            EncodingChoice::from_i32(3),
            EncodingChoice::Fixed(FileEncoding::Utf8)
        );
        assert_eq!(EncodingChoice::from_i32(99), EncodingChoice::Detect);
    }
}
