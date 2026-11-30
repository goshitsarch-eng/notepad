#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/window.hpp>

#include "data/document_repository.h"
#include "data/file_system_service.h"
#include "data/printing_service.h"
#include "data/settings_repository.h"
#include "data/window_service.h"

namespace godot {

// The repositories and services the app is built from. Tests build the same graph with
// fakes, so nothing in the view layer reaches for a global object.
class AppDependencies : public RefCounted {
	GDCLASS(AppDependencies, RefCounted)

public:
	Ref<DocumentRepository> documents;
	Ref<SettingsRepository> settings;
	Ref<FileSystemService> file_system;
	Ref<PrintingService> printing;
	Ref<WindowService> window;

	static Ref<AppDependencies> standard(Window *p_main_window);

	Ref<DocumentRepository> get_documents() const { return documents; }
	void set_documents(const Ref<DocumentRepository> &p_v) { documents = p_v; }
	Ref<SettingsRepository> get_settings() const { return settings; }
	void set_settings(const Ref<SettingsRepository> &p_v) { settings = p_v; }
	Ref<FileSystemService> get_file_system() const { return file_system; }
	void set_file_system(const Ref<FileSystemService> &p_v) { file_system = p_v; }
	Ref<PrintingService> get_printing() const { return printing; }
	void set_printing(const Ref<PrintingService> &p_v) { printing = p_v; }
	Ref<WindowService> get_window() const { return window; }
	void set_window(const Ref<WindowService> &p_v) { window = p_v; }

protected:
	static void _bind_methods();
};

} // namespace godot
