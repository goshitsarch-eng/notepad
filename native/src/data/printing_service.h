#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>

#include "domain/page_setup.h"

namespace godot {

// Sends a document to the platform's printing. Tests replace it with a fake that overrides
// _print_document.
class PrintingService : public RefCounted {
	GDCLASS(PrintingService, RefCounted)

public:
	// Gives a Result, or a Signal to await for one.
	Variant print_document(const String &p_text, const String &p_document_name, const Ref<PageSetup> &p_setup);

	GDVIRTUAL3R(Variant, _print_document, String, String, Ref<PageSetup>)

protected:
	static void _bind_methods();

	// What a C++ subclass does; a GDScript subclass overrides _print_document instead.
	virtual Variant _native_print_document(const String &p_text, const String &p_document_name, const Ref<PageSetup> &p_setup);
};

} // namespace godot
