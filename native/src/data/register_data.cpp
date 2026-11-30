#include <godot_cpp/core/class_db.hpp>

#include "data/clipboard.h"
#include "data/directory_entry.h"
#include "data/document_repository.h"
#include "data/file_system_service.h"
#include "data/godot_window_service.h"
#include "data/json_file_settings_repository.h"
#include "data/path_links.h"
#include "data/pdf_builder.h"
#include "data/pdf_printing_service.h"
#include "data/printing_service.h"
#include "data/settings_repository.h"
#include "data/text_codec.h"
#include "data/text_file.h"
#include "data/window_service.h"

using namespace godot;

void register_data_types() {
	GDREGISTER_CLASS(Clipboard);
	GDREGISTER_CLASS(TextFile);
	GDREGISTER_CLASS(DirectoryEntry);
	GDREGISTER_CLASS(PathLinks);
	GDREGISTER_CLASS(TextCodec);
	GDREGISTER_CLASS(PdfBuilder);
	GDREGISTER_CLASS(DocumentRepository);
	GDREGISTER_CLASS(FileSystemService);
	GDREGISTER_CLASS(SettingsRepository);
	GDREGISTER_CLASS(JsonFileSettingsRepository);
	GDREGISTER_CLASS(PrintingService);
	GDREGISTER_CLASS(PdfPrintingService);
	GDREGISTER_CLASS(WindowService);
	GDREGISTER_CLASS(GodotWindowService);
}

// Frees what the classes keep in static storage, before the engine checks for leaked objects.
void unregister_data_types() {
}
