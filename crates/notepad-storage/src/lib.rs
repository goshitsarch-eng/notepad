//! Document, settings, filesystem and printing storage. Port of `native/src/data/`.
//! Settings keep the same file, folder and JSON keys as the Flutter/Godot versions.

pub mod clock;
pub mod documents;
pub mod files;
pub mod pdf;
pub mod printing;
pub mod settings_repo;

pub use clock::{local_from_unix, now_local, now_millis};
pub use documents::{DocumentRepository, DEFAULT_MAXIMUM_BYTES};
pub use files::{list_directory, DirectoryEntry, FileSystem};
pub use pdf::build_pdf;
pub use printing::{open_path, print_cache_dir, print_document};
pub use settings_repo::JsonFileSettingsRepository;
