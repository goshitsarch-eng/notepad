#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>

#include "domain/notepad_settings.h"

namespace godot {

// Source of truth for the settings that survive between runs. This base class keeps
// nothing; tests use it as a fake (overriding _load_settings and _save_settings) and
// JsonFileSettingsRepository is the real one.
class SettingsRepository : public RefCounted {
	GDCLASS(SettingsRepository, RefCounted)

public:
	Ref<NotepadSettings> load_settings();
	// Returns an Error: OK, or why the settings could not be kept.
	int64_t save_settings(const Ref<NotepadSettings> &p_settings);

	GDVIRTUAL0R(Ref<NotepadSettings>, _load_settings)
	GDVIRTUAL1R(int64_t, _save_settings, Ref<NotepadSettings>)

protected:
	static void _bind_methods();

	// What a C++ subclass does; a GDScript subclass overrides the virtual methods instead.
	virtual Ref<NotepadSettings> _native_load_settings();
	virtual int64_t _native_save_settings(const Ref<NotepadSettings> &p_settings);
};

} // namespace godot
