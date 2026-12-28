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
