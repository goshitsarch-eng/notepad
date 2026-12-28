//! Access to folders for the file dialogs. Port of `FileSystemService` + `DirectoryEntry`.

use notepad_core::{FileError, FileErrorKind, FileTypeFilter};
use std::path::{Path, PathBuf};

/// One row in the Open or Save As file list.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectoryEntry {
    pub name: String,
    pub path: PathBuf,
    pub is_directory: bool,
    pub size: u64,
    /// Seconds since the epoch.
    pub modified_unix: i64,
}

#[derive(Debug, Clone, Default)]
pub struct FileSystem;

impl FileSystem {
    pub fn home_directory(&self) -> PathBuf {
        for var in ["USERPROFILE", "HOME"] {
            if let Ok(v) = std::env::var(var) {
                if !v.is_empty() {
                    return PathBuf::from(v);
                }
            }
        }
        std::env::current_exe()
            .ok()
            .and_then(|p| p.parent().map(|d| d.to_path_buf()))
            .unwrap_or_else(|| PathBuf::from("."))
    }
    pub fn file_exists(&self, path: &Path) -> bool {
        path.is_file()
    }
    pub fn directory_exists(&self, path: &Path) -> bool {
        path.is_dir()
    }
    pub fn list_directory(
        &self,
        directory: &Path,
        filter: &FileTypeFilter,
    ) -> Result<Vec<DirectoryEntry>, FileError> {
        list_directory(directory, filter)
    }
}

fn open_failure(directory: &Path, err: &std::io::Error) -> FileError {
    let shown = directory.to_string_lossy().to_string();
    if directory.is_dir() {
        return FileError::make(
            "Permission denied",
            &shown,
            FileErrorKind::Other,
            "Permission denied",
        );
    }
    if directory.is_file() {
        return FileError::make("This is not a folder", &shown, FileErrorKind::Other, "");
    }
    FileError::from_io(err, &shown)
}

/// Folders first, then matching files, each sorted case-insensitively by name.
/// Hidden entries (leading dot) are skipped, as is any single unreadable entry;
/// a folder whose entries cannot be examined at all fails with a reason.
pub fn list_directory(
    directory: &Path,
    filter: &FileTypeFilter,
) -> Result<Vec<DirectoryEntry>, FileError> {
    let read_dir = std::fs::read_dir(directory).map_err(|e| open_failure(directory, &e))?;
    let mut folders: Vec<DirectoryEntry> = Vec::new();
    let mut files: Vec<DirectoryEntry> = Vec::new();
    let mut examined = 0usize;
    let mut failures = 0usize;
    for entry in read_dir {
        let Ok(entry) = entry else { continue };
        let name = entry.file_name().to_string_lossy().to_string();
        if name.starts_with('.') {
            continue;
        }
        let path = entry.path();
        let is_folder = path.is_dir();
        if !is_folder && !filter.matches(&name) {
            continue;
        }
        examined += 1;
        match std::fs::metadata(&path) {
            Ok(meta) => {
                let modified_unix = meta
                    .modified()
                    .ok()
                    .and_then(|t| t.duration_since(std::time::UNIX_EPOCH).ok())
                    .map(|d| d.as_secs() as i64)
                    .unwrap_or(0);
                let e = DirectoryEntry {
                    name,
                    path,
                    is_directory: is_folder,
                    size: if is_folder { 0 } else { meta.len() },
                    modified_unix,
                };
                if is_folder {
                    folders.push(e)
                } else {
                    files.push(e)
                }
            }
            Err(_) => {
                // A dangling symlink is left out; anything else counts as a failure.
                if std::fs::symlink_metadata(&path)
                    .map(|m| m.file_type().is_symlink())
                    .unwrap_or(false)
                {
                    continue;
                }
                failures += 1;
            }
        }
    }
    if examined > 0 && failures == examined {
        return Err(FileError::make(
            "Its entries cannot be examined. Check the folder's permissions",
            &directory.to_string_lossy(),
            FileErrorKind::Other,
            "",
        ));
    }
    let by_name =
        |a: &DirectoryEntry, b: &DirectoryEntry| a.name.to_lowercase().cmp(&b.name.to_lowercase());
    folders.sort_by(by_name);
    files.sort_by(by_name);
    folders.extend(files);
    Ok(folders)
}
