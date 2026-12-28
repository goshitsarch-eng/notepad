//! Storage characterization tests, ported from `test/data/` in the GDScript suite.

use notepad_core::{EncodingChoice, FileEncoding, FileTypeFilter, NotepadSettings};
use notepad_storage::{list_directory, DocumentRepository, JsonFileSettingsRepository};
use std::path::PathBuf;

fn temp_dir(tag: &str) -> PathBuf {
    // Unique per call, so parallel tests and a rerun after a crashed one
    // never share (or delete) each other's folder.
    use std::sync::atomic::{AtomicU64, Ordering};
    static COUNTER: AtomicU64 = AtomicU64::new(0);
    let nanos = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_nanos())
        .unwrap_or(0);
    let dir = std::env::temp_dir().join(format!(
        "xpnp-{tag}-{}-{}-{nanos}",
        std::process::id(),
        COUNTER.fetch_add(1, Ordering::Relaxed)
    ));
    let _ = std::fs::remove_dir_all(&dir);
    std::fs::create_dir_all(&dir).unwrap();
    dir
}

/// Root ignores the permission bits the refusal tests rely on; those tests
/// assert the (different) root outcome instead of passing silently.
#[cfg(unix)]
fn running_as_root() -> bool {
    std::process::Command::new("id")
        .arg("-u")
        .output()
        .map(|o| String::from_utf8_lossy(&o.stdout).trim() == "0")
        .unwrap_or(false)
}

fn names(dir: &PathBuf) -> Vec<String> {
    let mut v: Vec<String> = std::fs::read_dir(dir)
        .unwrap()
        .flatten()
        .map(|e| e.file_name().to_string_lossy().to_string())
        .collect();
    v.sort();
    v
}

#[test]
fn new_file_gets_its_text_and_no_temporary_file_is_left() {
    let dir = temp_dir("doc-new");
    let repo = DocumentRepository::default();
    let path = dir.join("a.txt");
    repo.write(&path, "Hello\nWorld", FileEncoding::Utf8)
        .unwrap();
    let read = repo.read(&path, EncodingChoice::Detect).unwrap();
    assert_eq!(read.text, "Hello\nWorld");
    assert_eq!(read.encoding, FileEncoding::Utf8);
    assert_eq!(names(&dir), vec!["a.txt".to_string()]);
    let _ = std::fs::remove_dir_all(&dir);
}

#[test]
fn saving_over_replaces_and_follows_symlinks() {
    let dir = temp_dir("doc-over");
    let repo = DocumentRepository::default();
    let target = dir.join("real.txt");
    repo.write(&target, "one", FileEncoding::Ansi).unwrap();
    repo.write(&target, "two", FileEncoding::Ansi).unwrap();
    assert_eq!(
        repo.read(&target, EncodingChoice::Detect).unwrap().text,
        "two"
    );
    #[cfg(unix)]
    {
        let link = dir.join("link.txt");
        std::os::unix::fs::symlink(&target, &link).unwrap();
        repo.write(&link, "three", FileEncoding::Ansi).unwrap();
        assert_eq!(
            repo.read(&target, EncodingChoice::Detect).unwrap().text,
            "three"
        );
        assert!(std::fs::symlink_metadata(&link)
            .unwrap()
            .file_type()
            .is_symlink());
        assert_eq!(
            names(&dir),
            vec!["link.txt".to_string(), "real.txt".to_string()]
        );
    }
    #[cfg(not(unix))]
    assert_eq!(names(&dir), vec!["real.txt".to_string()]);
    let _ = std::fs::remove_dir_all(&dir);
}

#[test]
fn folders_and_oversized_files_are_refused() {
    let dir = temp_dir("doc-refuse");
    let mut repo = DocumentRepository::default();
    assert!(repo.read(&dir, EncodingChoice::Detect).is_err());
    repo.maximum_bytes = 4;
    let path = dir.join("big.txt");
    std::fs::write(&path, b"12345").unwrap();
    let err = repo.read(&path, EncodingChoice::Detect).unwrap_err();
    assert!(err.message.contains("too large"), "{}", err.message);
    // Missing file is NotFound.
    let err = repo
        .read(&dir.join("gone.txt"), EncodingChoice::Detect)
        .unwrap_err();
    assert_eq!(err.kind, notepad_core::FileErrorKind::NotFound);
    let _ = std::fs::remove_dir_all(&dir);
}

#[test]
fn read_only_file_is_refused_and_old_text_kept() {
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let dir = temp_dir("doc-ro");
        let repo = DocumentRepository::default();
        let path = dir.join("a.txt");
        repo.write(&path, "original", FileEncoding::Ansi).unwrap();
        std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o444)).unwrap();
        let result = repo.write(&path, "changed", FileEncoding::Ansi);
        let _ = std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o644));
        if running_as_root() {
            // Root ignores mode 0444, so the save goes through instead.
            assert!(result.is_ok());
            assert_eq!(
                repo.read(&path, EncodingChoice::Detect).unwrap().text,
                "changed"
            );
        } else {
            assert!(result.is_err());
            assert_eq!(
                repo.read(&path, EncodingChoice::Detect).unwrap().text,
                "original"
            );
        }
        assert_eq!(names(&dir), vec!["a.txt".to_string()]);
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn settings_round_trip_and_damaged_file_falls_back() {
    let dir = temp_dir("settings");
    let file = dir.join("settings.json");
    let repo = JsonFileSettingsRepository::new(file.clone());
    let settings = NotepadSettings {
        dark_mode: true,
        word_wrap: false,
        window_x: Some(40),
        window_y: Some(50),
        ui_scale: 1.5,
        ..Default::default()
    };
    repo.save(&settings).unwrap();
    assert_eq!(repo.load(), settings);
    // Damaged JSON -> defaults, and the file is replaced on the next save.
    std::fs::write(&file, b"{not json").unwrap();
    assert_eq!(repo.load(), NotepadSettings::default());
    // Wrong-typed values -> per-key defaults.
    std::fs::write(&file, br#"{"wordWrap": "yes", "darkMode": true}"#).unwrap();
    let loaded = repo.load();
    assert!(loaded.word_wrap && loaded.dark_mode);
    let _ = std::fs::remove_dir_all(&dir);
}

#[test]
fn listing_is_folders_first_sorted_and_skips_hidden() {
    let dir = temp_dir("listing");
    std::fs::create_dir(dir.join("Zeta")).unwrap();
    std::fs::create_dir(dir.join("alpha")).unwrap();
    std::fs::write(dir.join("B.txt"), b"x").unwrap();
    std::fs::write(dir.join("a.txt"), b"x").unwrap();
    std::fs::write(dir.join("photo.png"), b"x").unwrap();
    std::fs::write(dir.join(".hidden.txt"), b"x").unwrap();
    let entries = list_directory(&dir, &FileTypeFilter::text_documents()).unwrap();
    let names: Vec<&str> = entries.iter().map(|e| e.name.as_str()).collect();
    assert_eq!(names, vec!["alpha", "Zeta", "a.txt", "B.txt"]);
    let all = list_directory(&dir, &FileTypeFilter::all_files()).unwrap();
    assert_eq!(all.len(), 5);
    assert!(list_directory(&dir.join("a.txt"), &FileTypeFilter::all_files()).is_err());
    let _ = std::fs::remove_dir_all(&dir);
}

#[test]
fn pdf_is_well_formed_and_multipage() {
    let now = notepad_core::DateTimeParts::new(2026, 10, 7, 15, 45, 0);
    let text = (0..200)
        .map(|i| format!("line {i}"))
        .collect::<Vec<_>>()
        .join("\n");
    let pdf =
        notepad_storage::build_pdf(&text, "big.txt", &notepad_core::PageSetup::default(), &now);
    let s = String::from_utf8_lossy(&pdf);
    assert!(s.starts_with("%PDF-1.4"));
    // The default setup fits 54 body lines per page, so 200 short lines
    // take exactly 4 pages (54 + 54 + 54 + 38).
    assert!(s.contains("/Count 4"), "page count wrong");
    assert_eq!(s.matches("/Type /Page ").count(), 4);
    assert!(s.trim_end().ends_with("%%EOF"));
    // The startxref offset must point at the xref table.
    let marker = "startxref\n";
    let start = s.rfind(marker).unwrap() + marker.len();
    let at: usize = s[start..]
        .split_whitespace()
        .next()
        .unwrap()
        .parse()
        .unwrap();
    assert!(s[at..].starts_with("xref"), "startxref {at} is not at xref");
}

#[test]
fn empty_and_exactly_maximum_files_read_back() {
    let dir = temp_dir("doc-bounds");
    let mut repo = DocumentRepository::default();
    // An empty ANSI document is a zero-byte file that reads back empty.
    let empty = dir.join("empty.txt");
    repo.write(&empty, "", FileEncoding::Ansi).unwrap();
    assert_eq!(std::fs::metadata(&empty).unwrap().len(), 0);
    let read = repo.read(&empty, EncodingChoice::Detect).unwrap();
    assert_eq!(read.text, "");
    assert_eq!(read.encoding, FileEncoding::Ansi);
    // Exactly at the size limit reads; one byte over is refused.
    repo.maximum_bytes = 5;
    let exact = dir.join("exact.txt");
    std::fs::write(&exact, b"12345").unwrap();
    assert_eq!(repo.read_bytes(&exact).unwrap(), b"12345".to_vec());
    std::fs::write(&exact, b"123456").unwrap();
    assert!(repo.read_bytes(&exact).is_err());
    // Saving into a missing folder fails and creates nothing.
    let missing = dir.join("nope").join("a.txt");
    assert!(repo.write(&missing, "x", FileEncoding::Ansi).is_err());
    assert!(!dir.join("nope").exists());
    let _ = std::fs::remove_dir_all(&dir);
}

#[test]
fn failed_save_leaves_old_file_and_no_temp_file() {
    // Regression: a failure while *writing* the temp file must not fall back
    // to truncating the document in place.
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let dir = temp_dir("doc-failsave");
        let repo = DocumentRepository::default();
        let path = dir.join("a.txt");
        repo.write(&path, "original", FileEncoding::Ansi).unwrap();
        // Read-only directory and file: temp creation fails and there is no
        // in-place fallback, so nothing may be left behind or truncated.
        std::fs::set_permissions(&dir, std::fs::Permissions::from_mode(0o555)).unwrap();
        std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o444)).unwrap();
        let result = repo.write(&path, "changed", FileEncoding::Ansi);
        std::fs::set_permissions(&dir, std::fs::Permissions::from_mode(0o755)).unwrap();
        std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o644)).unwrap();
        if running_as_root() {
            assert!(result.is_ok());
            assert_eq!(
                repo.read(&path, EncodingChoice::Detect).unwrap().text,
                "changed"
            );
        } else {
            assert!(result.is_err());
            assert_eq!(
                repo.read(&path, EncodingChoice::Detect).unwrap().text,
                "original"
            );
        }
        assert_eq!(names(&dir), vec!["a.txt".to_string()]);
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn temp_create_failure_fails_without_touching_the_document() {
    // FIND-004: when the temp file cannot be created, the save must fail
    // outright. It used to fall back to truncating the document in place,
    // which *succeeds* here (the file itself stays writable in a read-only
    // directory) and puts the only copy at risk mid-write.
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let dir = temp_dir("doc-notemp");
        let repo = DocumentRepository::default();
        let path = dir.join("a.txt");
        repo.write(&path, "original", FileEncoding::Ansi).unwrap();
        std::fs::set_permissions(&dir, std::fs::Permissions::from_mode(0o555)).unwrap();
        let result = repo.write(&path, "changed", FileEncoding::Ansi);
        std::fs::set_permissions(&dir, std::fs::Permissions::from_mode(0o755)).unwrap();
        if running_as_root() {
            assert!(result.is_ok());
            assert_eq!(
                repo.read(&path, EncodingChoice::Detect).unwrap().text,
                "changed"
            );
        } else {
            assert!(result.is_err());
            assert_eq!(
                repo.read(&path, EncodingChoice::Detect).unwrap().text,
                "original"
            );
        }
        assert_eq!(names(&dir), vec!["a.txt".to_string()]);
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn symlink_cycle_is_refused_and_links_are_kept() {
    // FIND-011: a -> b -> a must error, never replace a link with a file.
    #[cfg(unix)]
    {
        let dir = temp_dir("doc-cycle");
        let repo = DocumentRepository::default();
        let a = dir.join("a.txt");
        let b = dir.join("b.txt");
        std::os::unix::fs::symlink("b.txt", &a).unwrap();
        std::os::unix::fs::symlink("a.txt", &b).unwrap();
        assert!(repo.write(&a, "nope", FileEncoding::Ansi).is_err());
        for link in [&a, &b] {
            assert!(std::fs::symlink_metadata(link)
                .unwrap()
                .file_type()
                .is_symlink());
        }
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn fifos_and_devices_are_refused_by_the_open_handle() {
    // FIND-010: non-regular files are refused promptly from the handle,
    // without blocking on a FIFO writer or reading a device to the cap.
    #[cfg(unix)]
    {
        let dir = temp_dir("doc-fifo");
        let fifo = dir.join("pipe");
        let c_path = std::ffi::CString::new(fifo.to_string_lossy().into_owned()).unwrap();
        // SAFETY: c_path outlives the mkfifo call.
        let made = unsafe { libc::mkfifo(c_path.as_ptr(), 0o644) };
        assert_eq!(made, 0);
        let repo = DocumentRepository::default();
        let err = repo.read(&fifo, EncodingChoice::Detect).unwrap_err();
        assert!(
            err.message.contains("not a regular file"),
            "{}",
            err.message
        );
        let err = repo
            .read(std::path::Path::new("/dev/null"), EncodingChoice::Detect)
            .unwrap_err();
        assert!(
            err.message.contains("not a regular file"),
            "{}",
            err.message
        );
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn saving_keeps_permissions_and_new_files_use_the_umask_default() {
    // FIND-006: the temp file starts private, but the saved file must end
    // up with the old file's mode (or the usual create default when new).
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let dir = temp_dir("doc-perms");
        let repo = DocumentRepository::default();
        let path = dir.join("a.txt");
        repo.write(&path, "one", FileEncoding::Ansi).unwrap();
        let mode = std::fs::metadata(&path).unwrap().permissions().mode() & 0o777;
        assert_ne!(mode & 0o400, 0, "new file must be owner-readable: {mode:o}");
        assert_eq!(
            mode & 0o002,
            0,
            "new file must not be world-writable: {mode:o}"
        );
        std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o640)).unwrap();
        repo.write(&path, "two", FileEncoding::Ansi).unwrap();
        assert_eq!(
            std::fs::metadata(&path).unwrap().permissions().mode() & 0o777,
            0o640
        );
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn non_utf8_file_names_keep_their_exact_bytes_in_the_listing() {
    // FIND-008: the dialog confirms from `DirectoryEntry.path`, so the
    // listing must carry the original bytes even when the display name
    // (lossy) cannot represent them. Linux-only: macOS rejects invalid
    // UTF-8 file names outright (EILSEQ on create, seen in CI), so the
    // premise cannot exist there; Windows names are UTF-16 by design.
    #[cfg(target_os = "linux")]
    {
        use std::os::unix::ffi::OsStrExt;
        let dir = temp_dir("doc-nonutf8");
        let raw: &[u8] = b"bad-\xff.txt";
        let path = dir.join(std::ffi::OsStr::from_bytes(raw));
        std::fs::write(&path, b"x").unwrap();
        let entries = list_directory(&dir, &FileTypeFilter::all_files()).unwrap();
        assert_eq!(entries.len(), 1);
        assert_eq!(entries[0].path, path);
        assert_eq!(
            entries[0].path.file_name().map(|n| n.as_bytes().to_vec()),
            Some(raw.to_vec())
        );
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn local_time_honours_the_system_timezone() {
    #[cfg(unix)]
    {
        // TZ is process-global while tests run in parallel: hold a lock for
        // the whole mutation and restore whatever value was there before,
        // so no other test can observe (or lose) a timezone mid-flight.
        use std::sync::Mutex;
        static TZ_LOCK: Mutex<()> = Mutex::new(());
        let _guard = TZ_LOCK.lock().unwrap_or_else(|e| e.into_inner());
        let previous = std::env::var_os("TZ");
        // 2026-10-07 19:31:00 UTC is 15:31 in America/New_York (EDT).
        // SAFETY: test-only env mutation under TZ_LOCK, restored below;
        // tzset/localtime_r use no pointers that outlive the calls.
        unsafe {
            std::env::set_var("TZ", "America/New_York");
            libc::tzset();
        }
        let t = notepad_storage::local_from_unix(1791401460);
        unsafe {
            match &previous {
                Some(v) => std::env::set_var("TZ", v),
                None => std::env::remove_var("TZ"),
            }
            libc::tzset();
        }
        assert_eq!(
            (t.hour, t.minute),
            (15, 31),
            "expected EDT conversion, got {t:?}"
        );
    }
}

#[test]
fn concurrent_writes_to_one_path_never_tear() {
    // MF-1 companion at the storage layer: saves now run on background
    // threads, so overlapping writes to one path must each stay atomic.
    // Whichever rename lands last, the file must hold one writer's whole
    // payload, never a mix, and every write must report success (unique
    // temp names, no clobbered sibling temp).
    let dir = temp_dir("doc-concurrent");
    let path = dir.join("shared.txt");
    let payloads: Vec<String> = (0..8)
        .map(|i| format!("writer-{i}-").repeat(4_000))
        .collect();
    std::thread::scope(|scope| {
        for payload in &payloads {
            let path = &path;
            scope.spawn(move || {
                DocumentRepository::default()
                    .write(path, payload, FileEncoding::Ansi)
                    .unwrap();
            });
        }
    });
    let saved = DocumentRepository::default()
        .read(&path, EncodingChoice::Detect)
        .unwrap()
        .text;
    assert!(
        payloads.iter().any(|p| p == &saved),
        "file must equal one whole payload, got {} bytes starting {:?}",
        saved.len(),
        &saved[..saved.len().min(24)]
    );
    let _ = std::fs::remove_dir_all(&dir);
}
