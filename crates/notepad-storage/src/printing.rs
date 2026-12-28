//! Lays the text out as a PDF, then hands it to the system's PDF viewer, where the
//! user prints it. Port of `PdfPrintingService` (Godot has no printing of its own;
//! neither does this app — the viewer's print dialog stands in, as before).

use notepad_core::{FileError, PageSetup};
use std::path::{Path, PathBuf};

const KEEP_SECONDS: i64 = 24 * 60 * 60;

/// Opens `path` with the system handler (`xdg-open` / `open` / `start`).
pub fn open_path(path: &Path) -> std::io::Result<()> {
    #[cfg(target_os = "macos")]
    let mut cmd = {
        let mut c = std::process::Command::new("open");
        c.arg(path);
        c
    };
    #[cfg(target_os = "windows")]
    let mut cmd = {
        let mut c = std::process::Command::new("cmd");
        c.args(["/C", "start", "", &path.to_string_lossy()]);
        c
    };
    #[cfg(all(not(target_os = "macos"), not(target_os = "windows")))]
    let mut cmd = {
        let mut c = std::process::Command::new("xdg-open");
        c.arg(path);
        c
    };
    cmd.spawn().map(|_| ())
}

/// Where print PDFs are written: the user's cache folder + `xp_notepad/print`.
pub fn print_cache_dir() -> PathBuf {
    let base = cache_base();
    base.join("xp_notepad").join("print")
}

fn cache_base() -> PathBuf {
    if cfg!(target_os = "macos") {
        if let Ok(home) = std::env::var("HOME") {
            return PathBuf::from(home).join("Library").join("Caches");
        }
    }
    if cfg!(windows) {
        if let Ok(local) = std::env::var("LOCALAPPDATA") {
            return PathBuf::from(local);
        }
        if let Ok(tmp) = std::env::var("TEMP") {
            return PathBuf::from(tmp);
        }
    }
    if let Ok(xdg) = std::env::var("XDG_CACHE_HOME") {
        let p = PathBuf::from(&xdg);
        if p.is_absolute() && !xdg.is_empty() {
            return p;
        }
    }
    if let Ok(home) = std::env::var("HOME") {
        return PathBuf::from(home).join(".cache");
    }
    PathBuf::from(".cache")
}

/// A file name made of the document's name, safe on every system.
fn safe_name(document_name: &str) -> String {
    let base = Path::new(document_name)
        .file_stem()
        .map(|s| s.to_string_lossy().to_string())
        .unwrap_or_else(|| document_name.to_string());
    let safe: String = base
        .chars()
        .map(|c| {
            if c.is_alphanumeric() || c == '_' || "-. ".contains(c) {
                c
            } else {
                '_'
            }
        })
        .collect();
    if safe.is_empty() {
        "Untitled".to_string()
    } else {
        safe
    }
}

fn remove_old_files(folder: &Path) {
    let now = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs() as i64)
        .unwrap_or(0);
    let Ok(entries) = std::fs::read_dir(folder) else {
        return;
    };
    for entry in entries.flatten() {
        let path = entry.path();
        if path.extension().map(|e| e != "pdf").unwrap_or(true) {
            continue;
        }
        let modified = std::fs::metadata(&path)
            .and_then(|m| m.modified())
            .ok()
            .and_then(|t| t.duration_since(std::time::UNIX_EPOCH).ok())
            .map(|d| d.as_secs() as i64)
            .unwrap_or(now);
        if now - modified > KEEP_SECONDS {
            let _ = std::fs::remove_file(&path);
        }
    }
}

/// Builds the PDF, writes it to the print cache and opens it. Returns its path.
pub fn print_document(
    text: &str,
    document_name: &str,
    setup: &PageSetup,
) -> Result<PathBuf, FileError> {
    let usable = if setup.margin_problem().is_empty() {
        setup.clone()
    } else {
        PageSetup {
            header: setup.header.clone(),
            footer: setup.footer.clone(),
            ..PageSetup::default()
        }
    };
    let now = crate::clock::now_local();
    let bytes = crate::pdf::build_pdf(text, document_name, &usable, &now);
    let folder = print_cache_dir();
    std::fs::create_dir_all(&folder)
        .map_err(|e| FileError::from_io(&e, &folder.to_string_lossy()))?;
    remove_old_files(&folder);
    let path = folder.join(format!(
        "{}-{}.pdf",
        safe_name(document_name),
        crate::clock::now_micros()
    ));
    std::fs::write(&path, &bytes).map_err(|e| FileError::from_io(&e, &path.to_string_lossy()))?;
    open_path(&path).map_err(|e| FileError::from_io(&e, &path.to_string_lossy()))?;
    Ok(path)
}
