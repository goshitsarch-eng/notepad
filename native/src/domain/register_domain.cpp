#include <godot_cpp/core/class_db.hpp>

#include "domain/editor_font.h"
#include "domain/file_encoding.h"
#include "domain/file_error.h"
#include "domain/file_filter.h"
#include "domain/font_face_style.h"
#include "domain/header_footer_line.h"
#include "domain/match_range.h"
#include "domain/notepad_settings.h"
#include "domain/page_setup.h"
#include "domain/print_text.h"
#include "domain/replace_all_result.h"
#include "domain/result.h"
#include "domain/search_options.h"
#include "domain/settings_values.h"
#include "domain/text_metrics.h"
#include "domain/text_search.h"
#include "domain/time_date.h"

using namespace godot;

void register_domain_types() {
	GDREGISTER_CLASS(Result);
	GDREGISTER_CLASS(FileEncoding);
	GDREGISTER_CLASS(FileError);
	GDREGISTER_CLASS(SettingsValues);
	GDREGISTER_CLASS(FontFaceStyle);
	GDREGISTER_CLASS(EditorFont);
	GDREGISTER_CLASS(FileTypeFilter);
	GDREGISTER_CLASS(HeaderFooterLine);
	GDREGISTER_CLASS(MatchRange);
	GDREGISTER_CLASS(ReplaceAllResult);
	GDREGISTER_CLASS(SearchOptions);
	GDREGISTER_CLASS(PageSetup);
	GDREGISTER_CLASS(NotepadSettings);
	GDREGISTER_CLASS(TimeDate);
	GDREGISTER_CLASS(PrintText);
	GDREGISTER_CLASS(TextMetrics);
	GDREGISTER_CLASS(TextSearch);
}

// Frees what the classes keep in static storage (the GDScript static vars), before the engine
// checks for leaked objects.
void unregister_domain_types() {
	FileTypeFilter::cleanup();
	TextSearch::cleanup();
}
