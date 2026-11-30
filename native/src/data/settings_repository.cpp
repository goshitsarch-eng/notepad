#include "data/settings_repository.h"

namespace godot {

Ref<NotepadSettings> SettingsRepository::load_settings() {
	Ref<NotepadSettings> overridden;
	if (GDVIRTUAL_CALL(_load_settings, overridden)) {
		return overridden;
	}
	return _native_load_settings();
}

int64_t SettingsRepository::save_settings(const Ref<NotepadSettings> &p_settings) {
	int64_t overridden = OK;
	if (GDVIRTUAL_CALL(_save_settings, p_settings, overridden)) {
		return overridden;
	}
	return _native_save_settings(p_settings);
}

Ref<NotepadSettings> SettingsRepository::_native_load_settings() {
	Ref<NotepadSettings> settings;
	settings.instantiate();
	return settings;
}

int64_t SettingsRepository::_native_save_settings(const Ref<NotepadSettings> &) {
	return OK;
}

void SettingsRepository::_bind_methods() {
	ClassDB::bind_method(D_METHOD("load_settings"), &SettingsRepository::load_settings);
	ClassDB::bind_method(D_METHOD("save_settings", "settings"), &SettingsRepository::save_settings);
	GDVIRTUAL_BIND(_load_settings);
	GDVIRTUAL_BIND(_save_settings, "settings");
}

} // namespace godot
