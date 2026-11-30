#pragma once

#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "core/async.h"
#include "data/printing_service.h"

namespace godot {

// Lays the text out as a PDF with the File > Page Setup margins, header and footer, then
// hands it to the system's PDF viewer, where the user prints it. Godot has no printing of
// its own, so the viewer's print dialog stands in for the platform's.
class PdfPrintingService : public PrintingService {
	GDCLASS(PdfPrintingService, PrintingService)

public:
	// How the finished file is opened. Tests replace it to avoid opening a viewer.
	Callable open_file;
	// Where the PDF is written. Empty is the user's cache folder.
	String folder;
	// What the date and time codes show. Empty is the moment of printing.
	Dictionary moment;

	PdfPrintingService();

	Callable get_open_file() const { return open_file; }
	void set_open_file(const Callable &p_v) { open_file = p_v; }
	String get_folder() const { return folder; }
	void set_folder(const String &p_v) { folder = p_v; }
	Dictionary get_moment() const { return moment; }
	void set_moment(const Dictionary &p_v) { moment = p_v; }

protected:
	static void _bind_methods();

	Variant _native_print_document(const String &p_text, const String &p_document_name, const Ref<PageSetup> &p_setup) override;

private:
	Task<Variant> _print_task(String p_text, String p_document_name, Ref<PageSetup> p_setup);
	String _safe_name(const String &p_document_name) const;
	void _remove_old_files(const String &p_target_folder) const;
};

} // namespace godot
