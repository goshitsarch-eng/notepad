//! Storage characterization tests, ported from `test/data/` in the GDScript suite.

use notepad_core::{EncodingChoice, FileEncoding, FileTypeFilter, NotepadSettings};
use notepad_storage::{list_directory, DocumentRepository, JsonFileSettingsRepository};
use std::path::PathBuf;

fn temp_dir(tag: &str) -> PathBuf {
    let dir = std::env::temp_dir().join(format!("xpnp-{tag}-{}", std::process::id()));
    let _ = std::fs::remove_dir_all(&dir);
    std::fs::create_dir_all(&dir).unwrap();
    dir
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
    let link = dir.join("link.txt");
    repo.write(&target, "one", FileEncoding::Ansi).unwrap();
    #[cfg(unix)]
    std::os::unix::fs::symlink(&target, &link).unwrap();
    #[cfg(unix)]
    {
        repo.write(&link, "two", FileEncoding::Ansi).unwrap();
        assert_eq!(
            repo.read(&target, EncodingChoice::Detect).unwrap().text,
            "two"
        );
        assert!(std::fs::symlink_metadata(&link)
            .unwrap()
            .file_type()
            .is_symlink());
    }
    assert_eq!(
        names(&dir),
        vec!["link.txt".to_string(), "real.txt".to_string()]
    );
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
        // Root can still write; skip the refusal assertion there.
        let is_root = std::process::Command::new("id")
            .arg("-u")
            .output()
            .map(|o| String::from_utf8_lossy(&o.stdout).trim() == "0")
            .unwrap_or(false);
        if !is_root {
            assert!(repo.write(&path, "changed", FileEncoding::Ansi).is_err());
            assert_eq!(
                repo.read(&path, EncodingChoice::Detect).unwrap().text,
                "original"
            );
        }
        let _ = std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o644));
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn settings_round_trip_and_damaged_file_falls_back() {
    let dir = temp_dir("settings");
    let file = dir.join("settings.json");
    let repo = JsonFileSettingsRepository::new(file.clone());
    let mut settings = NotepadSettings::default();
    settings.dark_mode = true;
    settings.word_wrap = false;
    settings.window_x = Some(40);
    settings.window_y = Some(50);
    settings.ui_scale = 1.5;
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
    assert!(
        s.contains("/Count 4") || s.contains("/Count 5"),
        "expected several pages"
    );
    assert!(s.trim_end().ends_with("%%EOF"));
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
        // Read-only directory: temp creation fails, in-place fallback fails too
        // (non-root), and nothing may be left behind or truncated.
        std::fs::set_permissions(&dir, std::fs::Permissions::from_mode(0o555)).unwrap();
        let is_root = std::process::Command::new("id")
            .arg("-u")
            .output()
            .map(|o| String::from_utf8_lossy(&o.stdout).trim() == "0")
            .unwrap_or(false);
        if !is_root {
            std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o444)).unwrap();
            assert!(repo.write(&path, "changed", FileEncoding::Ansi).is_err());
            std::fs::set_permissions(&dir, std::fs::Permissions::from_mode(0o755)).unwrap();
            std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o644)).unwrap();
            assert_eq!(
                repo.read(&path, EncodingChoice::Detect).unwrap().text,
                "original"
            );
            assert_eq!(names(&dir), vec!["a.txt".to_string()]);
        } else {
            std::fs::set_permissions(&dir, std::fs::Permissions::from_mode(0o755)).unwrap();
        }
        let _ = std::fs::remove_dir_all(&dir);
    }
}

#[test]
fn local_time_honours_the_system_timezone() {
    #[cfg(unix)]
    {
        // 2026-10-07 19:31:00 UTC is 15:31 in America/New_York (EDT).
        // SAFETY: test-only env mutation, restored below.
        unsafe {
            std::env::set_var("TZ", "America/New_York");
            libc::tzset();
        }
        let t = notepad_storage::local_from_unix(1791401460);
        unsafe {
            std::env::remove_var("TZ");
            libc::tzset();
        }
        assert_eq!(
            (t.hour, t.minute),
            (15, 31),
            "expected EDT conversion, got {t:?}"
        );
    }
}
