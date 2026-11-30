#include <godot_cpp/core/class_db.hpp>

#include "config/app_dependencies.h"
#include "config/app_info.h"

using namespace godot;

void register_config_types() {
	GDREGISTER_CLASS(AppInfo);
	GDREGISTER_CLASS(AppDependencies);
}
