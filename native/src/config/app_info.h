#pragma once

#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

// The version shown in Help > About. It is the project's own version setting, so there is
// a single place to change it. test/test_app_info.gd checks that every file that
// repeats it (the Flatpak metadata, the Windows installer script, the README) agrees.
class AppInfo : public RefCounted {
	GDCLASS(AppInfo, RefCounted)

public:
	static String version() {
		return UtilityFunctions::str(ProjectSettings::get_singleton()->get_setting("application/config/version", "0.0.0"));
	}

protected:
	static void _bind_methods() {
		ClassDB::bind_static_method("AppInfo", D_METHOD("version"), &AppInfo::version);
	}
};

} // namespace godot
