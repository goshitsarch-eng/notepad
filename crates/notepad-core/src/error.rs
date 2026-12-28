//! A failed file operation. Port of `FileError`.

use std::fmt;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FileErrorKind {
    Other,
    NotFound,
}

#[derive(Debug, Clone)]
pub struct FileError {
    pub kind: FileErrorKind,
    pub message: String,
    pub os_message: String,
    pub path: String,
    pub code: i32,
}

impl FileError {
    pub fn make(message: &str, path: &str, kind: FileErrorKind, os_message: &str) -> Self {
        Self {
            kind,
            message: message.to_string(),
            os_message: os_message.to_string(),
            path: path.to_string(),
            code: 0,
        }
    }

    pub fn from_io(err: &std::io::Error, path: &str) -> Self {
        let kind = if err.kind() == std::io::ErrorKind::NotFound {
            FileErrorKind::NotFound
        } else {
            FileErrorKind::Other
        };
        let wording = wording(err);
        Self {
            kind,
            message: wording.clone(),
            os_message: wording,
            path: path.to_string(),
            code: err.raw_os_error().unwrap_or(0),
        }
    }

    pub fn not_found(path: &str) -> Self {
        Self::make(
            "No such file or directory",
            path,
            FileErrorKind::NotFound,
            "No such file or directory",
        )
    }

    /// A short reason for the message boxes, without a trailing full stop.
    pub fn describe(&self) -> String {
        let reason = if !self.os_message.trim().is_empty() {
            self.os_message.trim()
        } else {
            self.message.trim()
        };
        if reason.is_empty() {
            return String::new();
        }
        reason.strip_suffix('.').unwrap_or(reason).to_string()
    }
}

impl fmt::Display for FileError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        let d = self.describe();
        if d.is_empty() {
            write!(f, "{}", self.message)
        } else {
            write!(f, "{d}")
        }
    }
}
impl std::error::Error for FileError {}

fn wording(err: &std::io::Error) -> String {
    match err.kind() {
        std::io::ErrorKind::NotFound => "No such file or directory".to_string(),
        std::io::ErrorKind::PermissionDenied => "Permission denied".to_string(),
        std::io::ErrorKind::InvalidInput | std::io::ErrorKind::InvalidFilename => {
            "The path is not valid".to_string()
        }
        std::io::ErrorKind::AlreadyExists => "The file already exists".to_string(),
        std::io::ErrorKind::UnexpectedEof => "Unexpected end of file".to_string(),
        std::io::ErrorKind::OutOfMemory => "Not enough memory".to_string(),
        std::io::ErrorKind::ResourceBusy | std::io::ErrorKind::ExecutableFileBusy => {
            "The file is in use by another program".to_string()
        }
        _ => err.to_string(),
    }
}
