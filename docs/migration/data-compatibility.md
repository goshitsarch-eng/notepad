# Data and configuration compatibility

No storage format changed. The Rust build reads and writes exactly what the
Godot build did, so no migration step exists and nothing needs a backup or
rollback procedure:

| Data | Compatibility |
|---|---|
| Text files | Byte-identical codec: ANSI (Windows-1252, undefined→`?` on save), UTF-16 LE/BE with BOM, UTF-8 with BOM, CRLF on disk, LF in memory. Detection order preserved (BOM → BOM-less UTF-16 zero-byte heuristic → valid UTF-8 → ANSI). NUL→space, lone surrogate→U+FFFD, odd trailing UTF-16 byte→U+FFFD |
| `settings.json` | Same file, same folders (`%APPDATA%\xp_notepad`, `$XDG_CONFIG_HOME/xp_notepad` or `~/.config/xp_notepad`, `portable.txt` beside the executable), same 12+3 keys, same defaults and clamping, damaged values fall back per-key, writes are temp-file + rename (crash-safe), symlinks followed |
| Print PDFs | Same cache folders (`~/.cache/xp_notepad/print`, `~/Library/Caches/xp_notepad/print`, `%LOCALAPPDATA%\xp_notepad\print`), same file naming, >24 h cleanup on print |
| Credentials | The app stores none; nothing to migrate |

Safety properties carried over from `DocumentRepository`: chunked reads that
stop at 64 MB (also stops `/dev/zero`-style devices), refusal of folders and
non-regular files before reading, atomic saves that leave either the old or
the new file (never a truncated mix), early read-only refusal, Unix permission
preservation set before content is written, and the Windows replace-retry
(50/150/300/500 ms) for scanner/indexer locks.

Upgrade test performed: the Rust binary was started on this machine and wrote
a `settings.json` with the original key set (`wordWrap`, `font.family/size/
style`, `pageSetup`, `lastDirectory`, `windowWidth/Height`, `darkMode`);
existing files keep loading because unknown/wrong-typed values fall back
instead of failing (covered by tests).
