#include "config/app_dependencies.h"

#include "data/godot_window_service.h"
#include "data/json_file_settings_repository.h"
#include "data/pdf_printing_service.h"

namespace godot {

Ref<AppDependencies> AppDependencies::standard(Window *p_main_window) {
	Ref<AppDependencies> dependencies;
	dependencies.instantiate();
	dependencies->documents.instantiate();
	dependencies->settings = JsonFileSettingsRepository::standard();
	dependencies->file_system.instantiate();
	Ref<PdfPrintingService> printing;
	printing.instantiate();
	dependencies->printing = printing;
	dependencies->window = GodotWindowService::create(p_main_window);
	return dependencies;
}

void AppDependencies::_bind_methods() {
	ClassDB::bind_static_method("AppDependencies", D_METHOD("standard", "main_window"), &AppDependencies::standard);
	ClassDB::bind_method(D_METHOD("get_documents"), &AppDependencies::get_documents);
	ClassDB::bind_method(D_METHOD("set_documents", "documents"), &AppDependencies::set_documents);
	ClassDB::bind_method(D_METHOD("get_settings"), &AppDependencies::get_settings);
	ClassDB::bind_method(D_METHOD("set_settings", "settings"), &AppDependencies::set_settings);
	ClassDB::bind_method(D_METHOD("get_file_system"), &AppDependencies::get_file_system);
	ClassDB::bind_method(D_METHOD("set_file_system", "file_system"), &AppDependencies::set_file_system);
	ClassDB::bind_method(D_METHOD("get_printing"), &AppDependencies::get_printing);
	ClassDB::bind_method(D_METHOD("set_printing", "printing"), &AppDependencies::set_printing);
	ClassDB::bind_method(D_METHOD("get_window"), &AppDependencies::get_window);
	ClassDB::bind_method(D_METHOD("set_window", "window"), &AppDependencies::set_window);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "documents", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "DocumentRepository"), "set_documents", "get_documents");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "settings", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "SettingsRepository"), "set_settings", "get_settings");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "file_system", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "FileSystemService"), "set_file_system", "get_file_system");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "printing", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "PrintingService"), "set_printing", "get_printing");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "window", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "WindowService"), "set_window", "get_window");
}

} // namespace godot
