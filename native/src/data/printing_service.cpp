#include "data/printing_service.h"

#include "domain/result.h"

namespace godot {

Variant PrintingService::print_document(const String &p_text, const String &p_document_name, const Ref<PageSetup> &p_setup) {
	Variant overridden;
	if (GDVIRTUAL_CALL(_print_document, p_text, p_document_name, p_setup, overridden)) {
		return overridden;
	}
	return _native_print_document(p_text, p_document_name, p_setup);
}

Variant PrintingService::_native_print_document(const String &, const String &, const Ref<PageSetup> &) {
	return Result::success();
}

void PrintingService::_bind_methods() {
	ClassDB::bind_method(D_METHOD("print_document", "text", "document_name", "setup"), &PrintingService::print_document);
	GDVIRTUAL_BIND(_print_document, "text", "document_name", "setup");
}

} // namespace godot
