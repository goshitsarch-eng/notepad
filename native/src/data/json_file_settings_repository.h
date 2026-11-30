#pragma once

#include "data/settings_repository.h"

namespace godot {

// Stores settings as JSON. XP keeps them in the registry; this clone uses a file, in the
// same place and with the same keys as the Flutter version, so the settings carry over.
class JsonFileSettingsRepository : public SettingsRepository {
	GDCLASS(JsonFileSettingsRepository, SettingsRepository)

public:
	// The settings file, or an empty string when the system gives no place to keep settings.
	// The defaults then apply on every run and nothing is written.
	String file_path;

	// GDScript: JsonFileSettingsRepository.create(path).
	static Ref<JsonFileSettingsRepository> create(const String &p_path = "");

	// %APPDATA%\xp_notepad\settings.json on Windows, otherwise
	// $XDG_CONFIG_HOME/xp_notepad/settings.json (or ~/.config). When a file named portable.txt
	// sits beside the executable, settings.json is kept in that folder instead, so the app can
	// run self-contained from a removable drive. A variable that is empty, or a relative path,
	// is ignored, as the XDG Base Directory specification says. With no usable folder at all,
	// settings are not kept: a relative guess would put the file in whatever folder the app was
	// started from. [p_environment] stands in for the process environment, [p_windows]
	// for the operating system, and [p_executable_dir] for the executable's folder in tests.
	static Ref<JsonFileSettingsRepository> standard(const Variant &p_environment = Variant(), const Variant &p_windows = Variant(), const String &p_executable_dir = "");

	String get_file_path() const { return file_path; }
	void set_file_path(const String &p_v) { file_path = p_v; }

protected:
	static void _bind_methods();

	Ref<NotepadSettings> _native_load_settings() override;
	// Writes a temporary file beside the settings and moves it into place, so a crash during
	// the write leaves the old settings, never half of the new ones. Settings are written one
	// after another, so an older save can never finish after a newer one and bring back a
	// setting the user has since changed.
	int64_t _native_save_settings(const Ref<NotepadSettings> &p_settings) override;

private:
	static String _env(const Variant &p_environment, const String &p_name);
	static String _absolute(const String &p_value);
};

} // namespace godot
