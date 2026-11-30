// Entry point of the XP Notepad GDExtension. Each layer registers its own classes, in
// dependency order: a class must be registered after the class it extends.
#include "register_types.h"

#include "core/async.h"
#include "core/async_probe.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

void register_domain_types();
void register_data_types();
void register_config_types();
void register_theme_types();
void register_ui_core_types();
void register_notepad_types();
void unregister_domain_types();
void unregister_data_types();
void unregister_theme_types();
void unregister_ui_core_types();

void initialize_notepad_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	GDREGISTER_CLASS(AsyncCall);
	GDREGISTER_CLASS(AsyncProbe);
	register_domain_types();
	register_data_types();
	register_config_types();
	register_theme_types();
	register_ui_core_types();
	register_notepad_types();
}

void uninitialize_notepad_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	// Static caches (fonts, themes, textures, regexes) are dropped here, in the reverse order
	// of registration, before the engine reports the resources still in use at exit.
	unregister_ui_core_types();
	unregister_theme_types();
	unregister_data_types();
	unregister_domain_types();
}

extern "C" {
GDExtensionBool GDE_EXPORT notepad_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address,
		const GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
	init_obj.register_initializer(initialize_notepad_module);
	init_obj.register_terminator(uninitialize_notepad_module);
	init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
	return init_obj.init();
}
}
