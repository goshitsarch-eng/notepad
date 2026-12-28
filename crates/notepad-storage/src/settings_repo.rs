//! Stores settings as JSON. Port of `JsonFileSettingsRepository`.
//! Same place and keys as the Flutter/Godot versions, so settings carry over:
//! `%APPDATA%\xp_notepad\settings.json` on Windows, otherwise
//! `$XDG_CONFIG_HOME/xp_notepad/settings.json` (or `~/.config`). A `portable.txt`
//! beside the executable keeps `settings.json` there instead.

use notepad_core::NotepadSettings;
use std::collections::HashMap;
use std::io::Write;
use std::path::PathBuf;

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
        let Ok(bytes) = std::fs::read(&self.file_path) else {
            return defaults;
        };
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
        let json = serde_json::to_string_pretty(&settings.to_json()).unwrap_or_default();
        if let Some(folder) = self.file_path.parent() {
            std::fs::create_dir_all(folder)?;
        }
        let target = crate::documents::resolve_links(&self.file_path);
        let temporary = PathBuf::from(format!(
            "{}.{}.{}.tmp",
            target.to_string_lossy(),
            std::process::id(),
            crate::clock::now_micros()
        ));
        {
            let mut f = std::fs::File::create(&temporary)?;
            f.write_all(json.as_bytes())?;
            f.flush()?;
        }
        match std::fs::rename(&temporary, &target) {
            Ok(()) => Ok(()),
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
    #[test]
    fn portable_and_xdg_locations() {
        let dir = std::env::temp_dir().join(format!("xpnp-test-{}", std::process::id()));
        std::fs::create_dir_all(&dir).unwrap();
        let env: HashMap<String, String> = HashMap::new();
        let repo = JsonFileSettingsRepository::standard(Some(&env), Some(false), Some(dir.clone()));
        assert!(repo.file_path.as_os_str().is_empty());
        std::fs::write(dir.join("portable.txt"), b"").unwrap();
        let repo = JsonFileSettingsRepository::standard(Some(&env), Some(false), Some(dir.clone()));
        assert_eq!(repo.file_path, dir.join("settings.json"));
        let _ = std::fs::remove_dir_all(&dir);
    }
}
