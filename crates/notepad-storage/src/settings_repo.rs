//! Stores settings as JSON. Port of `JsonFileSettingsRepository`.
//! Same place and keys as the Flutter/Godot versions, so settings carry over:
//! `%APPDATA%\xp_notepad\settings.json` on Windows, otherwise
//! `$XDG_CONFIG_HOME/xp_notepad/settings.json` (or `~/.config`). A `portable.txt`
//! beside the executable keeps `settings.json` there instead.

use notepad_core::NotepadSettings;
use std::collections::HashMap;
use std::io::{Read, Write};
use std::path::{Path, PathBuf};

/// Settings files are a few hundred bytes; anything past this is not ours.
const MAX_SETTINGS_BYTES: u64 = 1024 * 1024;

#[derive(Debug, Clone)]
pub struct JsonFileSettingsRepository {
    /// The settings file, or empty when the system gives no place to keep settings.
    pub file_path: PathBuf,
}

fn absolute(v: &str) -> Option<PathBuf> {
    if v.is_empty() {
        return None;
    }
    let p = PathBuf::from(v);
    if p.is_absolute() {
        Some(p)
    } else {
        None
    }
}

impl JsonFileSettingsRepository {
    pub fn new(file_path: PathBuf) -> Self {
        Self { file_path }
    }

    pub fn disabled() -> Self {
        Self {
            file_path: PathBuf::new(),
        }
    }

    /// The standard location. `environment`/`windows`/`executable_dir` may be injected
    /// by tests; `None` reads the real process environment.
    pub fn standard(
        environment: Option<&HashMap<String, String>>,
        windows: Option<bool>,
        executable_dir: Option<PathBuf>,
    ) -> Self {
        let env = |name: &str| -> String {
            match environment {
                Some(map) => map.get(name).cloned().unwrap_or_default(),
                None => std::env::var(name).unwrap_or_default(),
            }
        };
        let exe_dir = executable_dir.or_else(|| {
            if environment.is_none() && windows.is_none() {
                std::env::current_exe()
                    .ok()
                    .and_then(|p| p.parent().map(|d| d.to_path_buf()))
            } else {
                None
            }
        });
        if let Some(dir) = &exe_dir {
            if dir.join("portable.txt").exists() {
                return Self::new(dir.join("settings.json"));
            }
        }
        let is_windows = windows.unwrap_or(cfg!(windows));
        let base: Option<PathBuf> = if is_windows {
            absolute(&env("APPDATA")).or_else(|| absolute(&env("USERPROFILE")))
        } else {
            absolute(&env("XDG_CONFIG_HOME"))
                .or_else(|| absolute(&env("HOME")).map(|h| h.join(".config")))
        };
        match base {
            Some(b) => Self::new(b.join("xp_notepad").join("settings.json")),
            None => Self::disabled(),
        }
    }

    pub fn load(&self) -> NotepadSettings {
        let defaults = NotepadSettings::default();
        if self.file_path.as_os_str().is_empty() || !self.file_path.exists() {
            return defaults;
        }
        // Read at most the cap (plus one byte to spot an oversized file)
        // instead of loading an unbounded file into memory.
        let Ok(file) = std::fs::File::open(&self.file_path) else {
            return defaults;
        };
        let mut bytes = Vec::new();
        if file
            .take(MAX_SETTINGS_BYTES + 1)
            .read_to_end(&mut bytes)
            .is_err()
            || bytes.len() as u64 > MAX_SETTINGS_BYTES
        {
            return defaults;
        }
        let Ok(text) = std::str::from_utf8(&bytes) else {
            return defaults;
        };
        match serde_json::from_str::<serde_json::Value>(text) {
            Ok(v) if v.is_object() => NotepadSettings::from_json(&v),
            _ => defaults,
        }
    }

    /// Writes via a temporary file + rename, so a crash leaves the old settings.
    pub fn save(&self, settings: &NotepadSettings) -> std::io::Result<()> {
        if self.file_path.as_os_str().is_empty() {
            return Ok(());
        }
        // A serialization failure must fail the save, never write an empty file.
        let json = serde_json::to_string_pretty(&settings.to_json())
            .map_err(|e| std::io::Error::new(std::io::ErrorKind::InvalidData, e))?;
        if let Some(folder) = self.file_path.parent() {
            std::fs::create_dir_all(folder)?;
        }
        let target = crate::documents::try_resolve_links(&self.file_path)
            .map_err(|e| std::io::Error::other(e.message))?;
        let dir = target.parent().unwrap_or_else(|| Path::new("."));
        let prefix = target
            .file_name()
            .map(|n| n.to_string_lossy().to_string())
            .unwrap_or_else(|| "settings.json".to_string());
        let (temporary, mut f) = crate::documents::create_temp_file(dir, &prefix)?;
        let written = f
            .write_all(json.as_bytes())
            .and_then(|()| f.flush())
            .and_then(|()| f.sync_all());
        if let Err(e) = written {
            drop(f);
            let _ = std::fs::remove_file(&temporary);
            return Err(e);
        }
        // The temp file starts private (0600 on Unix); give it the settings
        // file's final permissions (through the handle) just before the
        // rename, like documents do.
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            let mode = if target.exists() {
                match std::fs::metadata(&target) {
                    Ok(meta) => meta.permissions().mode(),
                    Err(e) => {
                        drop(f);
                        let _ = std::fs::remove_file(&temporary);
                        return Err(e);
                    }
                }
            } else {
                crate::documents::new_file_mode()
            };
            if let Err(e) = f.set_permissions(std::fs::Permissions::from_mode(mode)) {
                drop(f);
                let _ = std::fs::remove_file(&temporary);
                return Err(e);
            }
        }
        drop(f);
        match std::fs::rename(&temporary, &target) {
            Ok(()) => {
                crate::documents::sync_directory(dir);
                Ok(())
            }
            Err(e) => {
                let _ = std::fs::remove_file(&temporary);
                Err(e)
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn scratch(tag: &str) -> PathBuf {
        use std::sync::atomic::{AtomicU64, Ordering};
        static COUNTER: AtomicU64 = AtomicU64::new(0);
        let nanos = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_nanos())
            .unwrap_or(0);
        let dir = std::env::temp_dir().join(format!(
            "xpnp-settings-{tag}-{}-{}-{nanos}",
            std::process::id(),
            COUNTER.fetch_add(1, Ordering::Relaxed)
        ));
        let _ = std::fs::remove_dir_all(&dir);
        std::fs::create_dir_all(&dir).unwrap();
        dir
    }

    #[test]
    fn portable_and_xdg_locations() {
        let dir = scratch("locations");
        let env: HashMap<String, String> = HashMap::new();
        let repo = JsonFileSettingsRepository::standard(Some(&env), Some(false), Some(dir.clone()));
        assert!(repo.file_path.as_os_str().is_empty());
        std::fs::write(dir.join("portable.txt"), b"").unwrap();
        let repo = JsonFileSettingsRepository::standard(Some(&env), Some(false), Some(dir.clone()));
        assert_eq!(repo.file_path, dir.join("settings.json"));
        let _ = std::fs::remove_dir_all(&dir);
    }

    #[test]
    fn unusable_files_load_as_defaults_and_disabled_save_is_a_noop() {
        // No location: saving succeeds doing nothing, loading gives defaults.
        let disabled = JsonFileSettingsRepository::disabled();
        disabled.save(&NotepadSettings::default()).unwrap();
        assert_eq!(disabled.load(), NotepadSettings::default());
        let dir = scratch("unusable");
        let file = dir.join("settings.json");
        let repo = JsonFileSettingsRepository::new(file.clone());
        // Missing file, then valid JSON that is not an object.
        assert_eq!(repo.load(), NotepadSettings::default());
        std::fs::write(&file, b"[1, 2]").unwrap();
        assert_eq!(repo.load(), NotepadSettings::default());
        // A valid object past the size cap is refused before parsing:
        // darkMode would otherwise load as true.
        let mut text = String::from("{\"darkMode\": true}");
        while text.len() <= MAX_SETTINGS_BYTES as usize {
            text.push(' ');
        }
        std::fs::write(&file, &text).unwrap();
        assert!(!repo.load().dark_mode);
        let _ = std::fs::remove_dir_all(&dir);
    }
}
