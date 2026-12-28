//! Source of truth for documents on disk. Port of `DocumentRepository` + `PathLinks`.
//! Reads in chunks and refuses past the limit; saves write a temporary file beside the
//! document and rename it over the target, following symlinks and keeping permissions.

use notepad_core::codec::{encode_text, read_text, TextFile};
use notepad_core::{EncodingChoice, FileEncoding, FileError, FileErrorKind};
use std::io::{Read, Write};
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicU64, Ordering};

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
/// A cycle (or a chain longer than the cap) is an error: returning a path that
/// is still a symlink would make the rename replace the link itself. A link
/// repointed between this resolution and the later rename is not detected;
/// that residual race needs directory-level locking to close fully.
pub fn try_resolve_links(path: &Path) -> Result<PathBuf, FileError> {
    let shown = path.to_string_lossy().to_string();
    let too_many = || {
        FileError::make(
            "Too many levels of symbolic links",
            &shown,
            FileErrorKind::Other,
            "Too many levels of symbolic links",
        )
    };
    let mut visited = std::collections::HashSet::new();
    let mut current = path.to_path_buf();
    visited.insert(current.clone());
    for _ in 0..40 {
        match std::fs::read_link(&current) {
            Ok(target) => {
                let next = if target.is_absolute() {
                    target
                } else {
                    current.parent().map(|p| p.join(&target)).unwrap_or(target)
                };
                if !visited.insert(next.clone()) {
                    return Err(too_many());
                }
                current = next;
            }
            Err(_) => return Ok(current),
        }
    }
    // Still a symlink after the hop cap: refuse rather than guess.
    if std::fs::read_link(&current).is_ok() {
        return Err(too_many());
    }
    Ok(current)
}

/// Follows a chain of symlinks, so a save keeps the link itself. Kept for
/// callers that cannot report an error; on a symlink cycle it returns `path`
/// unchanged. New code should use [`try_resolve_links`].
pub fn resolve_links(path: &Path) -> PathBuf {
    try_resolve_links(path).unwrap_or_else(|_| path.to_path_buf())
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
    /// non-regular files (pipes/sockets/devices) are refused. The file is opened
    /// first and examined through its handle, so nothing can be swapped in
    /// between the check and the read; on Unix the open is non-blocking so a
    /// FIFO is refused by the handle check instead of waiting for a writer.
    pub fn read_bytes(&self, path: &Path) -> Result<Vec<u8>, FileError> {
        let shown = path.to_string_lossy().to_string();
        let mut file = open_for_read(path).map_err(|e| FileError::from_io(&e, &shown))?;
        let meta = file
            .metadata()
            .map_err(|e| FileError::from_io(&e, &shown))?;
        if meta.is_dir() {
            return Err(FileError::make(
                "This is a folder, not a file",
                &shown,
                FileErrorKind::Other,
                "",
            ));
        }
        if !meta.is_file() {
            return Err(FileError::make(
                "This is not a regular file",
                &shown,
                FileErrorKind::Other,
                "",
            ));
        }
        if meta.len() > self.maximum_bytes {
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
        let reserve = usize::try_from(meta.len())
            .unwrap_or(usize::MAX)
            .min(8 * 1024 * 1024);
        let mut bytes = Vec::with_capacity(reserve);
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
        let target = try_resolve_links(path)?;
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
        // Any failure to create or fill the temporary file fails the save and
        // leaves the old file untouched; there is no truncating fallback.
        let (temporary, mut handle) =
            create_temp_file(&dir, &fname).map_err(|e| FileError::from_io(&e, &shown))?;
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
            Ok(()) => {
                sync_directory(&dir);
                Ok(())
            }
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

/// Opens `path` for reading. On Unix the open is non-blocking, so opening a
/// FIFO returns at once and the caller can refuse it by handle instead of
/// waiting for a writer; the flag has no effect on regular files.
fn open_for_read(path: &Path) -> std::io::Result<std::fs::File> {
    #[cfg(unix)]
    {
        use std::os::unix::fs::OpenOptionsExt;
        std::fs::OpenOptions::new()
            .read(true)
            .custom_flags(libc::O_NONBLOCK)
            .open(path)
    }
    #[cfg(not(unix))]
    {
        std::fs::File::open(path)
    }
}

static TEMP_COUNTER: AtomicU64 = AtomicU64::new(0);

/// Creates a fresh temporary file in `dir` named `.{prefix}.{unique}.tmp`.
/// The file is created exclusively (`create_new`), so a pre-planted symlink
/// or file at a guessed name is never followed or truncated; collisions are
/// retried with a new suffix. On Unix it starts with mode 0600 so content
/// is never written into a world-readable file; callers set the final
/// permissions before renaming it into place.
pub(crate) fn create_temp_file(
    dir: &Path,
    prefix: &str,
) -> std::io::Result<(PathBuf, std::fs::File)> {
    let mut last_err = None;
    for _ in 0..16 {
        let unique = format!(
            "{}-{}-{}",
            std::process::id(),
            crate::clock::now_micros(),
            TEMP_COUNTER.fetch_add(1, Ordering::Relaxed)
        );
        let candidate = dir.join(format!(".{prefix}.{unique}.tmp"));
        let mut options = std::fs::OpenOptions::new();
        options.write(true).create_new(true);
        #[cfg(unix)]
        {
            use std::os::unix::fs::OpenOptionsExt;
            options.mode(0o600);
        }
        match options.open(&candidate) {
            Ok(file) => return Ok((candidate, file)),
            Err(e) if e.kind() == std::io::ErrorKind::AlreadyExists => {
                last_err = Some(e);
            }
            Err(e) => return Err(e),
        }
    }
    Err(last_err.unwrap_or_else(|| {
        std::io::Error::new(std::io::ErrorKind::AlreadyExists, "temporary file exists")
    }))
}

/// Best-effort flush of a directory entry to disk after a rename, so the
/// rename itself survives power loss. Failures are ignored: the rename has
/// already happened, and the file data was synced before it.
pub(crate) fn sync_directory(dir: &Path) {
    #[cfg(unix)]
    {
        let dir = if dir.as_os_str().is_empty() {
            Path::new(".")
        } else {
            dir
        };
        if let Ok(d) = std::fs::File::open(dir) {
            let _ = d.sync_all();
        }
    }
    #[cfg(not(unix))]
    let _ = dir;
}

/// The mode a newly created document should end up with: what a plain
/// create would have produced under the process umask. Where the mask
/// cannot be read without touching process-global state, new files stay
/// private (0600) instead of guessing a permissive mask: under a 077
/// umask a guessed 022 would publish the document to other users.
#[cfg(unix)]
pub(crate) fn new_file_mode() -> u32 {
    match current_umask() {
        Some(umask) => 0o666 & !umask & 0o777,
        None => 0o600,
    }
}

#[cfg(target_os = "linux")]
fn current_umask() -> Option<u32> {
    std::fs::read_to_string("/proc/self/status")
        .ok()
        .and_then(|status| {
            status.lines().find_map(|line| {
                line.strip_prefix("Umask:")
                    .and_then(|rest| u32::from_str_radix(rest.trim(), 8).ok())
            })
        })
}

#[cfg(all(unix, not(target_os = "linux")))]
fn current_umask() -> Option<u32> {
    None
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
    f.write_all(bytes)
        .map_err(|e| FileError::from_io(&e, &shown))?;
    f.flush().map_err(|e| FileError::from_io(&e, &shown))?;
    // The bytes must reach disk before the rename, or power loss could
    // rename an empty or partly written file over the document.
    f.sync_all().map_err(|e| FileError::from_io(&e, &shown))?;
    // Final permissions are set only now, just before the rename: until
    // here the temporary file is private (0600 on Unix), so a document
    // never sits in a file other users can read while it is written.
    // Failing to keep the old file's permissions aborts the save.
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let mode = match keep_perms_of {
            Some(old) => {
                let meta = std::fs::metadata(old).map_err(|e| FileError::from_io(&e, &shown))?;
                meta.permissions().mode()
            }
            None => new_file_mode(),
        };
        // Through the open handle, so nothing swapped at `temporary`'s path
        // can redirect the chmod onto another file.
        f.set_permissions(std::fs::Permissions::from_mode(mode))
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
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn scratch_dir(tag: &str) -> PathBuf {
        // Unique per call, so parallel tests and a rerun after a crashed
        // one never share (or delete) each other's folder.
        static COUNTER: AtomicU64 = AtomicU64::new(0);
        let nanos = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_nanos())
            .unwrap_or(0);
        let dir = std::env::temp_dir().join(format!(
            "xpnp-unit-{tag}-{}-{}-{nanos}",
            std::process::id(),
            COUNTER.fetch_add(1, Ordering::Relaxed)
        ));
        let _ = std::fs::remove_dir_all(&dir);
        std::fs::create_dir_all(&dir).unwrap();
        dir
    }

    #[test]
    fn temp_files_are_fresh_regular_and_distinct() {
        // FIND-006: exclusive creation, never a pre-existing file/symlink.
        let dir = scratch_dir("temp");
        let (first, f1) = create_temp_file(&dir, "a.txt").unwrap();
        let (second, f2) = create_temp_file(&dir, "a.txt").unwrap();
        assert_ne!(first, second);
        for path in [&first, &second] {
            let meta = std::fs::symlink_metadata(path).unwrap();
            assert!(meta.is_file() && !meta.file_type().is_symlink());
        }
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            let mode = std::fs::metadata(&first).unwrap().permissions().mode() & 0o777;
            assert_eq!(mode & 0o077, 0, "temp must start private, got {mode:o}");
        }
        drop(f1);
        drop(f2);
        let _ = std::fs::remove_dir_all(&dir);
    }

    #[test]
    fn resolve_links_follows_chains_and_rejects_cycles() {
        // FIND-011.
        #[cfg(unix)]
        {
            let dir = scratch_dir("links");
            let real = dir.join("real.txt");
            std::fs::write(&real, b"x").unwrap();
            let link = dir.join("link.txt");
            std::os::unix::fs::symlink("real.txt", &link).unwrap();
            assert_eq!(try_resolve_links(&link).unwrap(), real);
            assert_eq!(try_resolve_links(&real).unwrap(), real);
            let a = dir.join("a.txt");
            let b = dir.join("b.txt");
            std::os::unix::fs::symlink("b.txt", &a).unwrap();
            std::os::unix::fs::symlink("a.txt", &b).unwrap();
            assert!(try_resolve_links(&a).is_err());
            // A not-yet-existing file resolves to itself (Save As to new name).
            let fresh = dir.join("fresh.txt");
            assert_eq!(try_resolve_links(&fresh).unwrap(), fresh);
            let _ = std::fs::remove_dir_all(&dir);
        }
    }

    #[cfg(unix)]
    #[test]
    fn new_file_mode_is_owner_usable_and_never_broad() {
        // MF-3: the mode for a new document stays within the plain-create
        // result (a subset of 0666, owner read/write, no execute bits);
        // where the umask cannot be read (non-Linux Unix) it is exactly
        // private 0600 rather than a guessed mask.
        let mode = new_file_mode();
        assert_eq!(mode & 0o600, 0o600, "owner needs read+write: {mode:o}");
        assert_eq!(mode & !0o666, 0, "nothing beyond 0666: {mode:o}");
        #[cfg(not(target_os = "linux"))]
        assert_eq!(mode, 0o600, "unreadable umask stays private: {mode:o}");
    }
}
