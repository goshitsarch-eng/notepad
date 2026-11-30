#include "data/pdf_printing_service.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "data/document_repository.h"
#include "data/pdf_builder.h"
#include "domain/file_error.h"
#include "domain/result.h"

namespace godot {

namespace {
const char *const FOLDER = "xp_notepad/print";
constexpr int64_t KEEP_SECONDS = 24 * 60 * 60;
} // namespace

PdfPrintingService::PdfPrintingService() {
	open_file = Callable(OS::get_singleton(), "shell_open");
}

Variant PdfPrintingService::_native_print_document(const String &p_text, const String &p_document_name, const Ref<PageSetup> &p_setup) {
	return to_variant(_print_task(p_text, p_document_name, p_setup));
}

Task<Variant> PdfPrintingService::_print_task(String p_text, String p_document_name, Ref<PageSetup> p_setup) {
	Ref<PdfPrintingService> keep(this);
	if (p_setup.is_null()) {
		ERR_PRINT("Printing needs a page setup.");
		co_return Variant();
	}
	// Margins that leave no room would make the layout meaningless, so the defaults are used
	// for the margins. The header and footer still come from the setup.
	Ref<PageSetup> usable = p_setup;
	if (!p_setup->margin_problem().is_empty()) {
		Ref<PageSetup> defaults;
		defaults.instantiate();
		Dictionary changes;
		changes["left_inches"] = defaults->left_inches;
		changes["top_inches"] = defaults->top_inches;
		changes["right_inches"] = defaults->right_inches;
		changes["bottom_inches"] = defaults->bottom_inches;
		usable = p_setup->copy_with(changes);
	}
	Dictionary now = !moment.is_empty() ? moment : Time::get_singleton()->get_datetime_dict_from_system();
	PackedByteArray bytes;
	if (p_text.length() > 256 * 1024) {
		// Laying out a long document takes seconds, so it runs on a worker thread and the
		// window keeps responding.
		bytes = co_await run_in_worker_thread([p_text, p_document_name, usable, now]() -> Variant {
			return PdfBuilder::build(p_text, p_document_name, usable, now);
		});
	} else {
		bytes = PdfBuilder::build(p_text, p_document_name, usable, now);
	}

	String target_folder = !folder.is_empty() ? folder : OS::get_singleton()->get_cache_dir().path_join(FOLDER);
	Error made = DirAccess::make_dir_recursive_absolute(target_folder);
	if (made != OK && !DirAccess::dir_exists_absolute(target_folder)) {
		co_return Result::failure(FileError::from_godot(made, target_folder));
	}
	_remove_old_files(target_folder);
	String path = target_folder.path_join(vformat("%s-%d.pdf", _safe_name(p_document_name), (int64_t)Time::get_singleton()->get_ticks_usec()));
	Ref<FileAccess> file = FileAccess::open(path, FileAccess::WRITE);
	if (file.is_null()) {
		co_return Result::failure(FileError::from_godot(FileAccess::get_open_error(), path));
	}
	file->store_buffer(bytes);
	file->close();
	int64_t opened = open_file.call(path);
	if (opened != OK) {
		co_return Result::failure(FileError::from_godot(opened, path));
	}
	co_return Result::success(path);
}

// A file name made of the document's name, safe on every system.
String PdfPrintingService::_safe_name(const String &p_document_name) const {
	String base = p_document_name.get_basename();
	String safe;
	String allowed = "-. ";
	for (int64_t index = 0; index < base.length(); index++) {
		String character = String::chr(base[index]);
		safe += character.is_valid_identifier() || allowed.contains(character) ? character : String("_");
	}
	return !safe.is_empty() ? safe : String("Untitled");
}

// Removes the PDFs of earlier prints, so the folder does not fill up.
void PdfPrintingService::_remove_old_files(const String &p_target_folder) const {
	double now = Time::get_singleton()->get_unix_time_from_system();
	for (const String &file_name : DirAccess::get_files_at(p_target_folder)) {
		if (!file_name.ends_with(".pdf")) {
			continue;
		}
		String path = p_target_folder.path_join(file_name);
		if (now - (int64_t)FileAccess::get_modified_time(path) > KEEP_SECONDS) {
			DirAccess::remove_absolute(path);
		}
	}
}

void PdfPrintingService::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_open_file"), &PdfPrintingService::get_open_file);
	ClassDB::bind_method(D_METHOD("set_open_file", "open_file"), &PdfPrintingService::set_open_file);
	ClassDB::bind_method(D_METHOD("get_folder"), &PdfPrintingService::get_folder);
	ClassDB::bind_method(D_METHOD("set_folder", "folder"), &PdfPrintingService::set_folder);
	ClassDB::bind_method(D_METHOD("get_moment"), &PdfPrintingService::get_moment);
	ClassDB::bind_method(D_METHOD("set_moment", "moment"), &PdfPrintingService::set_moment);
	ADD_PROPERTY(PropertyInfo(Variant::CALLABLE, "open_file"), "set_open_file", "get_open_file");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "folder"), "set_folder", "get_folder");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "moment"), "set_moment", "get_moment");
}

} // namespace godot
