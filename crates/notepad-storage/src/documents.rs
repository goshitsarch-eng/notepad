//! Source of truth for documents on disk. Port of `DocumentRepository` + `PathLinks`.
//! Reads in chunks and refuses past the limit; saves write a temporary file beside the
//! document and rename it over the target, following symlinks and keeping permissions.

use notepad_core::codec::{encode_text, read_text, TextFile};
use notepad_core::{EncodingChoice, FileEncoding, FileError, FileErrorKind};
use std::io::{Read, Write};
use std::path::{Path, PathBuf};

/// The largest file Notepad opens by default (64 MB).
pub const DEFAULT_MAXIMUM_BYTES: u64 = 64 * 1024 * 1024;
const READ_CHUNK: usize = 1024 * 1024;

#[derive(Debug, Clone)]
pub struct DocumentRepository {
    pub maximum_bytes: u64,
    /// Pauses in ms before retrying a refused replace (Windows scanners/indexers).
    pub replace_retry_delays_ms: Vec<u64>,
}

impl Default for DocumentRepository {
    fn default() -> Self {
        Self {
            maximum_bytes: DEFAULT_MAXIMUM_BYTES,
            replace_retry_delays_ms: if cfg!(windows) {
                vec![50, 150, 300, 500]
            } else {
                Vec::new()
            },
        }
    }
}

/// Follows a chain of symlinks (up to 40 hops), so a save keeps the link itself.
pub fn resolve_links(path: &Path) -> PathBuf {
    let mut current = path.to_path_buf();
    for _ in 0..40 {
        match std::fs::read_link(&current) {
            Ok(target) => {
                current = if target.is_absolute() {
                    target
                } else {
                    current.parent().map(|p| p.join(&target)).unwrap_or(target)
                };
            }
            Err(_) => break,
        }
    }
    current
}

fn describe_size(bytes: u64) -> String {
    const MB: u64 = 1024 * 1024;
    if bytes >= MB {
        format!("{} MB", bytes / MB)
    } else {
        format!("{bytes} bytes")
    }
}

impl DocumentRepository {
    /// Reads `path` in chunks, giving up once it passes `maximum_bytes`. Folders and
    /// non-regular files (pipes/sockets/devices) are refused before reading.
    pub fn read_bytes(&self, path: &Path) -> Result<Vec<u8>, FileError> {
        let shown = path.to_string_lossy().to_string();
        let meta = std::fs::metadata(path).map_err(|e| FileError::from_io(&e, &shown))?;
        if meta.is_dir() {
            return Err(FileError::make(
                "This is a folder, not a file",
                &shown,
                FileErrorKind::Other,
                "",
            ));
        }
        if is_pipe_or_socket(&meta) {
            // Opening a pipe would wait for a writer for ever. Other special
            // files (devices) are read under the size cap, as in the original.
            return Err(FileError::make(
                "This is not a regular file",
                &shown,
                FileErrorKind::Other,
                "",
            ));
        }
        let mut file = std::fs::File::open(path).map_err(|e| FileError::from_io(&e, &shown))?;
        let mut bytes = Vec::new();
        let mut buf = vec![0u8; READ_CHUNK];
        loop {
            let n = file
                .read(&mut buf)
                .map_err(|e| FileError::from_io(&e, &shown))?;
            if n == 0 {
                break;
            }
            bytes.extend_from_slice(&buf[..n]);
            if bytes.len() as u64 > self.maximum_bytes {
                return Err(FileError::make(
                    &format!(
                        "The file is too large. Notepad opens files up to {}",
                        describe_size(self.maximum_bytes)
                    ),
                    &shown,
                    FileErrorKind::Other,
                    "",
                ));
            }
        }
        Ok(bytes)
    }

    pub fn read(&self, path: &Path, encoding: EncodingChoice) -> Result<TextFile, FileError> {
        let bytes = self.read_bytes(path)?;
        Ok(read_text(&bytes, encoding))
    }

    pub fn write(&self, path: &Path, text: &str, encoding: FileEncoding) -> Result<(), FileError> {
        let bytes = encode_text(text, encoding);
        self.save(path, &bytes)
    }

    fn save(&self, path: &Path, bytes: &[u8]) -> Result<(), FileError> {
        let target = resolve_links(path);
        let shown = target.to_string_lossy().to_string();
        let exists = target.exists();
        if exists {
            // Fail early on a read-only file, as the Godot build does.
            match std::fs::OpenOptions::new()
                .read(true)
                .write(true)
                .open(&target)
            {
                Ok(_) => {}
                Err(e) => return Err(FileError::from_io(&e, &shown)),
            }
        }
        let dir = target
            .parent()
            .map(|p| p.to_path_buf())
            .unwrap_or_else(|| PathBuf::from("."));
        let fname = target
            .file_name()
            .map(|n| n.to_string_lossy().to_string())
            .unwrap_or_default();
        let temporary = dir.join(format!(
            ".{}.{}.{}.tmp",
            fname,
            std::process::id(),
            crate::clock::now_micros()
        ));
        // Only a failure to *create* the temporary file falls back to writing in
        // place. A failure while writing it (disk full, permissions) must fail
        // the save and leave the old file untouched, as in the original.
        let mut handle = match std::fs::File::create(&temporary) {
            Ok(f) => f,
            Err(_) => return write_in_place(&target, bytes),
        };
        if let Err(e) = fill_temp(
            &mut handle,
            &temporary,
            bytes,
            if exists { Some(&target) } else { None },
        ) {
            drop(handle);
            let _ = std::fs::remove_file(&temporary);
            return Err(e);
        }
        drop(handle);
        match self.replace(&temporary, &target) {
            Ok(()) => Ok(()),
            Err(e) => {
                let _ = std::fs::remove_file(&temporary);
                Err(e)
            }
        }
    }

    fn replace(&self, temporary: &Path, target: &Path) -> Result<(), FileError> {
        let shown = target.to_string_lossy().to_string();
        let mut attempt = 0usize;
        loop {
            match std::fs::rename(temporary, target) {
                Ok(()) => return Ok(()),
                Err(e) => {
                    if attempt >= self.replace_retry_delays_ms.len() || !is_busy(&e) {
                        return Err(FileError::from_io(&e, &shown));
                    }
                    std::thread::sleep(std::time::Duration::from_millis(
                        self.replace_retry_delays_ms[attempt],
                    ));
                    attempt += 1;
                }
            }
        }
    }
}

#[cfg(unix)]
fn is_pipe_or_socket(meta: &std::fs::Metadata) -> bool {
    use std::os::unix::fs::FileTypeExt;
    let kind = meta.file_type();
    kind.is_fifo() || kind.is_socket()
}

#[cfg(not(unix))]
fn is_pipe_or_socket(_meta: &std::fs::Metadata) -> bool {
    false
}

fn is_busy(e: &std::io::Error) -> bool {
    matches!(
        e.kind(),
        std::io::ErrorKind::PermissionDenied
            | std::io::ErrorKind::ResourceBusy
            | std::io::ErrorKind::ExecutableFileBusy
            | std::io::ErrorKind::WouldBlock
    )
}

fn fill_temp(
    f: &mut std::fs::File,
    temporary: &Path,
    bytes: &[u8],
    keep_perms_of: Option<&Path>,
) -> Result<(), FileError> {
    let shown = keep_perms_of
        .map(|p| p.to_string_lossy().to_string())
        .unwrap_or_else(|| temporary.to_string_lossy().to_string());
    // Permissions are set while the file is still empty, so a private document
    // never sits in a file other users can read. Failing to keep them aborts.
    #[cfg(unix)]
    if let Some(old) = keep_perms_of {
        use std::os::unix::fs::PermissionsExt;
        let meta = std::fs::metadata(old).map_err(|e| FileError::from_io(&e, &shown))?;
        std::fs::set_permissions(
            temporary,
            std::fs::Permissions::from_mode(meta.permissions().mode()),
        )
        .map_err(|_| {
            FileError::make(
                "Cannot keep the file permissions",
                &shown,
                FileErrorKind::Other,
                "",
            )
        })?;
    }
    #[cfg(not(unix))]
    let _ = keep_perms_of;
    f.write_all(bytes)
        .map_err(|e| FileError::from_io(&e, &shown))?;
    f.flush().map_err(|e| FileError::from_io(&e, &shown))?;
    Ok(())
}

fn write_in_place(target: &Path, bytes: &[u8]) -> Result<(), FileError> {
    let shown = target.to_string_lossy().to_string();
    let mut f = std::fs::File::create(target).map_err(|e| FileError::from_io(&e, &shown))?;
    f.write_all(bytes)
        .map_err(|e| FileError::from_io(&e, &shown))?;
    f.flush().map_err(|e| FileError::from_io(&e, &shown))?;
    Ok(())
}
